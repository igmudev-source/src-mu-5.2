#include "StdAfx.h"
#include "IGMU_CustomItemBank.h"
#include "user.h"
#include "Message.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "ItemManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Util.h"
#include "ItemLevel.h"
#include "Log.h"
#include "ItemStack.h"
#include "IGMU_CustomChoTroi.h"
#include "MapManager.h"
#include "Viewport.h"
#include "MapManager.h"
#include "Map.h"
#include "ServerInfo.h"
#include "TransactionSafeSystem.h"
#include "InventoryLock.h"
#include "IGMU_DropNotice.h"

#if (JEWELBANKVER2)
BCustomItemBank gBCustomItemBank;

BCustomItemBank::BCustomItemBank()
{
	this->Enable = 0;
	InitializeCriticalSection(&m_cs); // NEW
}

BCustomItemBank::~BCustomItemBank()
{
	DeleteCriticalSection(&m_cs); // NEW
}


void BCustomItemBank::ReloadInfoChar()
{
	if (!this->Enable)
	{
		return;
	}
	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		if (gObj[n].Type != OBJECT_USER)
		{
			continue;
		}

		if (gObjIsConnected(n) == false)
		{
			continue;
		}
		if (gObj[n].IsBot >= 1 || gObj[n].m_OfflineMode != 0 /*|| gObj[n].IsFakeOnline != 0*/)
		{
			continue;
		}
		this->GSSendDSSaveDataUser(n);
		this->GSSendDSGetData(n);
	}
}

void BCustomItemBank::Load(char* FilePath)
{
	this->Enable = 0;
	this->mListItemBank.clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oCustomItemBank = file.child("CustomItemBank");
	this->Enable = oCustomItemBank.attribute("Enable").as_int();
	this->WithdrawAll = oCustomItemBank.attribute("WithdrawAll").as_int();
	this->DepositAlert = oCustomItemBank.attribute("DepositAlert").as_int();

	//= Mess Load
	pugi::xml_node Message = oCustomItemBank.child("Message");
	this->m_MessageInfoBP.clear();
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_ITEMBANK info;
		info.Index = msg.attribute("Index").as_int();
		strcpy_s(info.Message, msg.attribute("Text").as_string());
		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_ITEMBANK>(info.Index, info));
	}

	pugi::xml_node oListBank = oCustomItemBank.child("ListBank");
	for (pugi::xml_node rCustomItemBank = oListBank.child("Item"); rCustomItemBank; rCustomItemBank = rCustomItemBank.next_sibling())
	{
		DATA_LIST_ITEMBANK info = { 0 };
		info.Active = rCustomItemBank.attribute("Active").as_int();
		info.AutoLoot = rCustomItemBank.attribute("AutoLoot").as_int();
		info.ItemIndex = rCustomItemBank.attribute("ItemIndex").as_int();
		info.ItemLevel = rCustomItemBank.attribute("ItemLevel").as_int();

		info.Cum10Index = rCustomItemBank.attribute("Cum10Index").as_int();
		info.Cum10Level = rCustomItemBank.attribute("Cum10Level").as_int();
		info.Cum20Index = rCustomItemBank.attribute("Cum20Index").as_int();
		info.Cum20Level = rCustomItemBank.attribute("Cum20Level").as_int();
		info.Cum30Index = rCustomItemBank.attribute("Cum30Index").as_int();
		info.Cum30Level = rCustomItemBank.attribute("Cum30Level").as_int();

		info.MaxCountType[0] = rCustomItemBank.attribute("MaxCountType0").as_int();
		info.MaxCountType[1] = rCustomItemBank.attribute("MaxCountType1").as_int();
		info.MaxCountType[2] = rCustomItemBank.attribute("MaxCountType2").as_int();
		info.MaxCountType[3] = rCustomItemBank.attribute("MaxCountType3").as_int();
		this->mListItemBank.push_back(info);
	}
	this->ReloadInfoChar();
	LogAdd(LOG_BLUE, "[CustomItemBank] (%d) Load %d Item In List", this->Enable, this->mListItemBank.size());
}

// Begin Lock Transaction
bool BCustomItemBank::BeginBankTransaction(int aIndex)
{
	if (gTransaction[aIndex].BankProcessing)
	{
		return false;
	}
	gTransaction[aIndex].BankProcessing = true;
	return true;
}

// End Lock Transaction
void BCustomItemBank::EndBankTransaction(int aIndex)
{
	gTransaction[aIndex].BankProcessing = false;
}

//====================== CORE PROTECTION ===========================
bool BCustomItemBank::SafeTransaction(int aIndex, TransactionCallbackFunc func, void* pContext)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!this->BeginBankTransaction(aIndex))
	{
		// đang có giao dịch khác
		return false;
	}

	bool result = false;
	__try
	{
		result = func(pContext);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		gLog.Output(LOG_BANK_JEWEL, "[SafeTransaction] Exception for user [%s][%s]", lpObj->Account, lpObj->Name);
		result = false;
	}

	this->EndBankTransaction(aIndex);
	return result;
}

void BCustomItemBank::GSSendDSGetData(int aIndex) // Gửi yêu cầu đến DS để lấy dữ liệu SQL
{
	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT ||
		gObj[aIndex].Type != OBJECT_USER || !gObjIsConnected(aIndex) ||
		gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (!this->BeginBankTransaction(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL, "[GSSendDSGetData] Wait previous tx: %s", gObj[aIndex].Name);
		return;
	}

	BYTE send[4096];
	GSSENDDS_COUNT_ITEMBANK pMsg;
	pMsg.header.set(0xD9, 0x18, 0);
	int size = sizeof(pMsg);

	memset(pMsg.AccountID, 0, sizeof(pMsg.AccountID));
	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));

	pMsg.aIndex = aIndex;
	pMsg.Count = 0;

	USER_BANK_DATA info;
	std::vector<DATA_LIST_ITEMBANK>::iterator it;

	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
	{
		if (it->Active == 0) continue;

		info.ItemIndex = it->ItemIndex;
		info.ItemLevel = it->ItemLevel;
		info.ItemCount = 0;

		if ((size + (int)sizeof(info)) > (int)sizeof(send)) break; // Ngăn tràn bộ đệm
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	gDataServerConnection.DataSend(send, size);
}

// ======= helper: xóa và trả về số đã xóa (không đụng hàm cũ) =======
static int DeleteInventoryItemCountBankEx(LPOBJ lpObj, int index, int level, int want)
{
	if (lpObj == NULL || want <= 0) return 0;

	int removed = 0;
	int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);

	for (int n = MaxValue - 1; n >= 0 && removed < want; n--)
	{
		CItem* pItem = &lpObj->Inventory[n];

		if (!pItem->IsItem()) continue;
		if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0)) continue;
		if (pItem->m_Index != index) continue;
		if (level != -1 && pItem->m_Level != level) continue;

		int maxStack = gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level);

		if (maxStack <= 0)
		{
			gItemManager.InventoryDelItem(lpObj->Index, n);
			gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);
			removed += 1;
			gLog.Output(LOG_BANK_JEWEL, "[Bank][DelInv] [%s][%s] slot=%d idx=%d lvl=%d removed=1 total=%d",
				lpObj->Account, lpObj->Name, n, index, level, removed);
		}
		else
		{
			int can = (int)pItem->m_Durability;
			int take = (want - removed < can) ? (want - removed) : can;

			if (take < can)
			{
				pItem->m_Durability = (float)(can - take);
				gItemManager.GCItemDurSend(lpObj->Index, n, (BYTE)pItem->m_Durability, 0);
			}
			else
			{
				gItemManager.InventoryDelItem(lpObj->Index, n);
				gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);
			}
			removed += take;
			gLog.Output(LOG_BANK_JEWEL, "[Bank][DelStack] [%s][%s] slot=%d idx=%d lvl=%d take=%d total=%d",
				lpObj->Account, lpObj->Name, n, index, level, take, removed);
		}
	}
	return removed;
}

#if (SENDJEWELALL)
int BCustomItemBank::CheckInfoListItemBank2(int ItemIndex, int ItemLevel)
{
	int Count = 0;

	std::vector<DATA_LIST_ITEMBANK>::iterator it;
	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
	{
		if (it->Active == 0) continue;

		if (it->ItemIndex == ItemIndex && it->ItemLevel == ItemLevel)
		{
			return Count;
		}

		if (it->Cum10Index == ItemIndex && it->Cum10Level == ItemLevel)
		{
			return Count;
		}

		if (it->Cum20Index == ItemIndex && it->Cum20Level == ItemLevel)
		{
			return Count;
		}

		if (it->Cum30Index == ItemIndex && it->Cum30Level == ItemLevel)
		{
			return Count;
		}

		Count++;
	}

	return -1;
}

//void BCustomItemBank::JewelBankRecv(PSBMSG_JEWELBANK_RECV1* lpMsg, int aIndex)
//{
//	// Kiểm tra hợp lệ của nhân vật
//	if (aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
//	{
//		return;
//	}
//
//	LPOBJ lpObj = &gObj[aIndex];
//
//	int Slot = lpMsg->slot;
//
//	// Block khi đang tương tác/slot không hợp lệ
//	if (lpObj->Interface.use != 0 || lpObj->ChaosLock != 0 || INVENTORY_FULL_RANGE(Slot) == 0 || !lpObj->Inventory[Slot].IsItem())
//	{
//		return;
//	}
//
//	// Cooldown cho GỬI nhanh
//	DWORD CurrentTick = GetTickCount();
//	if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
//	{
//		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
//		return;
//	}
//
//	int SL1 = BCustomItemBank::GetInventoryItemCountBank(lpObj, lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level);
//	int SL10 = 0;
//	int SL20 = 0;
//	int SL30 = 0;
//	int mSlot = this->CheckInfoListItemBank2(lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level);
//
//	// === NEW: XÓA TRƯỚC -> CỘNG SAU ===
//	int totalUnitsAdded = 0;
//
//	// Gửi đơn vị
//	if (SL1 > 0)
//	{
//		int removed = DeleteInventoryItemCountBankEx(lpObj, lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level, SL1);
//		if (removed > 0)
//		{
//			if (BCustomItemBank::CongTruBank(aIndex, lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level, +removed))
//			{
//				totalUnitsAdded += removed;
//			}
//		}
//	}
//
//	if (mSlot == -1)
//	{
//		if (totalUnitsAdded == 0)
//		{
//			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), gItemLevel.GetItemName(lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level));
//		}
//		lpObj->LastTransactionTick = GetTickCount();
//		return;
//	}
//
//	// Gửi gói 10
//	if (this->mListItemBank[mSlot].Cum10Index != -1)
//	{
//		SL10 = BCustomItemBank::GetInventoryItemCountBank(lpObj, this->mListItemBank[mSlot].Cum10Index, this->mListItemBank[mSlot].Cum10Level);
//		if (SL10 > 0)
//		{
//			int removed = DeleteInventoryItemCountBankEx(lpObj, this->mListItemBank[mSlot].Cum10Index, this->mListItemBank[mSlot].Cum10Level, SL10);
//			if (removed > 0)
//			{
//				int units = removed * 10;
//				if (BCustomItemBank::CongTruBank(aIndex, gObj[aIndex].BankJewelData[mSlot].ItemIndex, gObj[aIndex].BankJewelData[mSlot].ItemLevel, +units))
//				{
//					totalUnitsAdded += units;
//				}
//			}
//		}
//	}
//	// Gửi gói 20
//	if (this->mListItemBank[mSlot].Cum20Index != -1)
//	{
//		SL20 = BCustomItemBank::GetInventoryItemCountBank(lpObj, this->mListItemBank[mSlot].Cum20Index, this->mListItemBank[mSlot].Cum20Level);
//		if (SL20 > 0)
//		{
//			int removed = DeleteInventoryItemCountBankEx(lpObj, this->mListItemBank[mSlot].Cum20Index, this->mListItemBank[mSlot].Cum20Level, SL20);
//			if (removed > 0)
//			{
//				int units = removed * 20;
//				if (BCustomItemBank::CongTruBank(aIndex, gObj[aIndex].BankJewelData[mSlot].ItemIndex, gObj[aIndex].BankJewelData[mSlot].ItemLevel, +units))
//				{
//					totalUnitsAdded += units;
//				}
//			}
//		}
//	}
//	// Gửi gói 30
//	if (this->mListItemBank[mSlot].Cum30Index != -1)
//	{
//		SL30 = BCustomItemBank::GetInventoryItemCountBank(lpObj, this->mListItemBank[mSlot].Cum30Index, this->mListItemBank[mSlot].Cum30Level);
//		if (SL30 > 0)
//		{
//			int removed = DeleteInventoryItemCountBankEx(lpObj, this->mListItemBank[mSlot].Cum30Index, this->mListItemBank[mSlot].Cum30Level, SL30);
//			if (removed > 0)
//			{
//				int units = removed * 30;
//				if (BCustomItemBank::CongTruBank(aIndex, gObj[aIndex].BankJewelData[mSlot].ItemIndex, gObj[aIndex].BankJewelData[mSlot].ItemLevel, +units))
//				{
//					totalUnitsAdded += units;
//				}
//			}
//		}
//	}
//
//	if (SL1 < 1 && SL10 < 1 && SL20 < 1 && SL30 < 1)
//	{
//		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), gItemLevel.GetItemName(lpObj->Inventory[Slot].m_Index, lpObj->Inventory[Slot].m_Level));
//	}
//
//	lpObj->LastTransactionTick = GetTickCount();
//}

#if (SENDJEWELALL)
void BCustomItemBank::JewelBankRecv(PSBMSG_JEWELBANK_RECV1* lpMsg, int aIndex)
{
	// Kiểm tra hợp lệ
	if (aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
		return;

	LPOBJ lpObj = &gObj[aIndex];
	int Slot = lpMsg->slot;

	// Không ở trạng thái cho phép / slot sai / không có item
	if (lpObj->Interface.use != 0 || lpObj->ChaosLock != 0 || INVENTORY_FULL_RANGE(Slot) == 0 || !lpObj->Inventory[Slot].IsItem())
		return;

	// NEW: từ chối nếu inventory đang bị khoá
	if (DenyWhenInvLocked(aIndex, "ITEMBANK-ShiftDeposit")) return;

	// Cooldown cho gửi nhanh bằng Shift
	DWORD CurrentTick = GetTickCount();
	if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		return;
	}

	const int dropIdx = lpObj->Inventory[Slot].m_Index;
	const int dropLvl = lpObj->Inventory[Slot].m_Level;

	// Tìm bankSlot cho item này (hỗ trợ cả base và pack 10/20/30)
	int bankSlot = this->CheckInfoListItemBank2(dropIdx, dropLvl);
	if (bankSlot == -1)
	{
		// Không thuộc danh sách bank
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), gItemLevel.GetItemName(dropIdx, dropLvl));
		return;
	}

	// Lấy cấu hình slot bank
	const DATA_LIST_ITEMBANK& cfg = this->mListItemBank[bankSlot];

	// Xác định "loại gửi" và hệ số quy đổi (1/10/20/30)
	int delIndex = -1, delLevel = -1, multiplier = 1;

	if (dropIdx == cfg.ItemIndex && dropLvl == cfg.ItemLevel) { delIndex = cfg.ItemIndex;  delLevel = cfg.ItemLevel;  multiplier = 1; }
	else if (dropIdx == cfg.Cum10Index && dropLvl == cfg.Cum10Level) { delIndex = cfg.Cum10Index; delLevel = cfg.Cum10Level; multiplier = 10; }
	else if (dropIdx == cfg.Cum20Index && dropLvl == cfg.Cum20Level) { delIndex = cfg.Cum20Index; delLevel = cfg.Cum20Level; multiplier = 20; }
	else if (dropIdx == cfg.Cum30Index && dropLvl == cfg.Cum30Level) { delIndex = cfg.Cum30Index; delLevel = cfg.Cum30Level; multiplier = 30; }
	else
	{
		// Lỡ map sai cấu hình
		gLog.Output(LOG_BANK_JEWEL, "[ShiftDeposit] Map mismatch dropIdx=%d dropLvl=%d slot=%d", dropIdx, dropLvl, bankSlot);
		return;
	}

	// Chốt cặp index/level GỐC (điểm cộng bank)
	int creditIndex = (lpObj->BankJewelData[bankSlot].ItemIndex != -1) ? lpObj->BankJewelData[bankSlot].ItemIndex : cfg.ItemIndex;
	int creditLevel = (lpObj->BankJewelData[bankSlot].ItemLevel != -1) ? lpObj->BankJewelData[bankSlot].ItemLevel : cfg.ItemLevel;

	// Đếm toàn bộ số item cùng loại trong túi để gửi (đúng hành vi Shift)
	int haveCount = BCustomItemBank::GetInventoryItemCountBank(lpObj, delIndex, delLevel);
	if (haveCount <= 0)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), gItemLevel.GetItemName(dropIdx, dropLvl));
		return;
	}

	// XÓA trước -> CỘNG sau (an toàn dupe)
	int removed = 0;
	gInventoryLock.LockTagged(aIndex, "ITEMBANK");
	removed = DeleteInventoryItemCountBankEx(lpObj, delIndex, delLevel, haveCount);
	gInventoryLock.Unlock(aIndex, "ITEMBANK");

	if (removed <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL, "[ShiftDeposit] Remove FAIL idx=%d lvl=%d count=%d", delIndex, delLevel, haveCount);
		return;
	}

	// Quy đổi sang "đơn vị" gửi vào bank
	int units = removed * multiplier;

	// Cộng vào bank tại slot gốc
	if (!BCustomItemBank::CongTruBank(aIndex, creditIndex, creditLevel, +units))
	{
		// (Hiếm) Nếu full cap -> nên hoàn trả, nhưng giữ nguyên hành vi cũ: chỉ báo fail
		gLog.Output(LOG_BANK_JEWEL, "[ShiftDeposit] Add FAIL base slot=%d creditIdx=%d creditLvl=%d removed=%d units=%d",
			bankSlot, creditIndex, creditLevel, removed, units);
		return;
	}

	// Log & thông báo
	gLog.Output(LOG_BANK_JEWEL, "[ShiftDeposit] OK [%s][%s] slot=%d drop(%d,%d) -> del(%d,%d)x%d removed=%d => +%d units to (%d,%d)",
		lpObj->Account, lpObj->Name, bankSlot, dropIdx, dropLvl, delIndex, delLevel, multiplier, removed, units, creditIndex, creditLevel);

	lpObj->LastTransactionTick = GetTickCount();

	// Cập nhật UI
	this->UserSendClientInfo(aIndex);
}
#endif


#endif

int BCustomItemBank::CheckInfoListItemBank(int ItemIndex, int ItemLevel)
{
	std::vector<DATA_LIST_ITEMBANK>::iterator it;
	int Count = 0;
	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
	{
		if (it->Active == 0) continue;

		if (it->ItemIndex == ItemIndex && it->ItemLevel == ItemLevel)
		{
			return Count;
		}
		Count++;
	}
	return -1;
}

void BCustomItemBank::DSSetInfoUserBankItem(GSSENDDS_COUNT_ITEMBANK* lpMsg) // Nhận dữ liệu từ DS và lưu vào cache
{
	int aIndex = lpMsg->aIndex;

	if (!this->Enable || !gObjIsConnected(aIndex) || gObj[aIndex].CloseType != -1 || gObj[aIndex].Type != OBJECT_USER ||
		gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];
	int maxItems = min(lpMsg->Count, 100);
	int validCount = 0;

	Lock();

	// reset
	for (int i = 0; i < 100; i++)
	{
		lpObj->BankJewelData[i].ItemIndex = -1;
		lpObj->BankJewelData[i].ItemLevel = -1;
		lpObj->BankJewelData[i].ItemCount = 0;
		lpObj->BankJewelData[i].AutoPick = 0;
	}

	for (int n = 0; n < maxItems; n++)
	{
		USER_BANK_DATA* lpInfo = (USER_BANK_DATA*)(((BYTE*)lpMsg) + sizeof(GSSENDDS_COUNT_ITEMBANK) + (sizeof(USER_BANK_DATA) * n));
		if (!lpInfo)
		{
			continue;
		}

		int bankSlot = this->CheckInfoListItemBank(lpInfo->ItemIndex, lpInfo->ItemLevel);
		if (bankSlot == -1)
		{
			gLog.Output(LOG_BANK_JEWEL, "[Bank][DSMap] Skip unknown idx=%d lvl=%d cnt=%d",
				lpInfo->ItemIndex, lpInfo->ItemLevel, lpInfo->ItemCount);
			continue;
		}

		// === NEW: ghi đúng slot (không ghi theo n) ===
		lpObj->BankJewelData[bankSlot].ItemIndex = lpInfo->ItemIndex;
		lpObj->BankJewelData[bankSlot].ItemLevel = lpInfo->ItemLevel;
		lpObj->BankJewelData[bankSlot].ItemCount = (lpInfo->ItemCount >= 0 ? lpInfo->ItemCount : 0);
		lpObj->BankJewelData[bankSlot].AutoPick = lpInfo->AutoPick;

		validCount++;
	}

	Unlock();

#if (CUSTOM_BCHOTROI)
	gBCustomChoTroi.GDReqItemStatus(aIndex);
#endif

	this->UserSendClientInfo(aIndex);
	this->EndBankTransaction(aIndex);

	gLog.Output(LOG_BANK_JEWEL, "[Bank][DSSet] aIndex:%d loaded %d item(s)", aIndex, validCount);
}

void BCustomItemBank::GSSendDSSaveDataUser(int aIndex, int Type)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1)
	{
		return;
	}

	if (!this->BeginBankTransaction(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL, "[GSSendDSSaveDataUser] Wait previous tx: %s", gObj[aIndex].Name);
		return;
	}

	BYTE send[4096];
	GSSENDDS_COUNT_ITEMBANK pMsg;
	pMsg.header.set(0xD9, 0x19, 0);
	int size = sizeof(pMsg);

	memcpy(pMsg.AccountID, lpObj->Account, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	pMsg.Count = 0;

	USER_BANK_DATA info;

	gLog.Output(LOG_PLAYER_ITEM, "================ LogSaveBank === [%s][%s][Type %d] ================", lpObj->Account, lpObj->Name, Type);

	Lock();
	for (int n = 0; n < 100; n++)
	{
		if (lpObj->BankJewelData[n].ItemIndex == -1)
			continue;

		info.ItemIndex = lpObj->BankJewelData[n].ItemIndex;
		info.ItemLevel = lpObj->BankJewelData[n].ItemLevel;
		info.ItemCount = lpObj->BankJewelData[n].ItemCount;
		info.AutoPick = lpObj->BankJewelData[n].AutoPick;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;

		gLog.Output(LOG_PLAYER_ITEM, "SAVE BANK: %4d Lvl:%2d SL:%5d | %s (AutoPick %d)",
			info.ItemIndex, info.ItemLevel, info.ItemCount,
			gItemLevel.GetItemName(info.ItemIndex, info.ItemLevel), info.AutoPick);
	}
	Unlock();

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	gDataServerConnection.DataSend(send, size);

	this->EndBankTransaction(aIndex);
}

void BCustomItemBank::UserSendClientInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1)
	{
		return;
	}

	BYTE send[4096];
	PMSG_NEW_HEALTH_BAR_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.header.set(0xFA, 0x19, 0);
	int size = sizeof(pMsg);
	pMsg.count = 0;

	USER_BANK_DATA info;
	int countValidItems = 0;

	Lock();
	for (int n = 0; n < 100; n++)
	{
		if (lpObj->BankJewelData[n].ItemIndex == -1)
			continue;

		if (this->CheckInfoListItemBank(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel) == -1)
			continue;

		info.ItemIndex = lpObj->BankJewelData[n].ItemIndex;
		info.ItemLevel = lpObj->BankJewelData[n].ItemLevel;
		info.ItemCount = lpObj->BankJewelData[n].ItemCount;
		info.AutoPick = lpObj->BankJewelData[n].AutoPick;

		if ((size + (int)sizeof(info)) > (int)sizeof(send)) break;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.count++;
		countValidItems++;
	}
	Unlock();

	if (countValidItems == 0)
	{
		return;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}

char* BCustomItemBank::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_ITEMBANK>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
	{
		static char Error[256];
		wsprintf(Error, "Could not find message %d!", index);
		return Error;
	}
	else
	{
		return it->second.Message;
	}
}

bool BCustomItemBank::CheckItemBankAutoPick(int aIndex, int ItemIndex, int ItemLevel)
{
	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1 || lpObj->m_OfflineMode != 0)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2255));
		return false;
	}

	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		return false;
	}

	// 👉 THÊM CHECK CONFIG
	if (this->mListItemBank[mSlot].AutoLoot == 0)
		return false;

	for (int n = 0; n < 100; n++)
	{
		if (lpObj->BankJewelData[n].ItemIndex == -1)
		{
			continue;
		}

		if (lpObj->BankJewelData[n].ItemIndex == ItemIndex && lpObj->BankJewelData[n].ItemLevel == ItemLevel)
		{
			return lpObj->BankJewelData[n].AutoPick;
		}
	}

	return false;
}

int BCustomItemBank::CheckCountItemBank(int aIndex, int ItemIndex, int ItemLevel)
{
	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1 || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1 || lpObj->m_OfflineMode != 0)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2255));
		return 0;
	}

	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		return 0;
	}

	for (int n = 0; n < 100; n++)
	{
		if (lpObj->BankJewelData[n].ItemIndex == -1)
		{
			continue;
		}

		if (lpObj->BankJewelData[n].ItemIndex == ItemIndex && lpObj->BankJewelData[n].ItemLevel == ItemLevel)
		{
			return lpObj->BankJewelData[n].ItemCount;
		}
	}

	return 0;
}

int BCustomItemBank::GetInventoryItemCountBank(LPOBJ lpObj, int index, int level) // OK
{
	if (lpObj == NULL)
	{
		return 0;
	}

	int count = 0;
	int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);

	for (int n = 0; n < MaxValue; n++)
	{
		CItem* pItem = &lpObj->Inventory[n];

		if (!pItem->IsItem()) continue;
		if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0)) continue;
		if (pItem->m_Index != index) continue;
		if (level != -1 && pItem->m_Level != level) continue;

		if (gItemStack.GetCountDropStack(pItem->m_Index) == 0)
		{
			count++;
		}
		else
		{
			count += (int)pItem->m_Durability;
		}
	}

	return count;
}

void BCustomItemBank::DeleteInventoryItemCountBank(LPOBJ lpObj, int index, int level, int count) // giữ nguyên cho tương thích
{
	if (lpObj == NULL || count <= 0)
	{
		return;
	}

	int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);

	for (int n = 0; n < MaxValue; n++)
	{
		if (count <= 0) break;

		CItem* pItem = &lpObj->Inventory[n];

		if (!pItem->IsItem()) continue;
		if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0)) continue;
		if (pItem->m_Index != index || (level != -1 && pItem->m_Level != level)) continue;

		int maxStack = gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level);

		if (maxStack <= 0)
		{
			gItemManager.InventoryDelItem(lpObj->Index, n);
			gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);
			count--;
		}
		else
		{
			if (pItem->m_Durability > count)
			{
				pItem->m_Durability -= count;
				gItemManager.GCItemDurSend(lpObj->Index, n, (BYTE)pItem->m_Durability, 0);
				count = 0;
			}
			else
			{
				count -= (int)pItem->m_Durability;
				gItemManager.InventoryDelItem(lpObj->Index, n);
				gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);
			}
		}
	}
}

bool BCustomItemBank::ProcessWithdraw(int aIndex, int n, int SoLuong)
{
	LPOBJ lpObj = &gObj[aIndex];
	int ItemIndex = lpObj->BankJewelData[n].ItemIndex;
	int ItemLevel = lpObj->BankJewelData[n].ItemLevel;
	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);

	if (mSlot == -1)
		return false;

	int SubtractCount = SoLuong;

	int MakeItemIndex = ItemIndex;
	int MakeItemLevel = ItemLevel;

	// Anti spam check
	DWORD CurrentTick = GetTickCount();
	if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		return 0;
	}

	if (SoLuong == 10)
	{
		if (this->mListItemBank[mSlot].Cum10Index != -1)
		{
			MakeItemIndex = this->mListItemBank[mSlot].Cum10Index;
			MakeItemLevel = this->mListItemBank[mSlot].Cum10Level;
		}
		SubtractCount = 10;
	}
	else if (SoLuong == 20)
	{
		if (this->mListItemBank[mSlot].Cum20Index != -1)
		{
			MakeItemIndex = this->mListItemBank[mSlot].Cum20Index;
			MakeItemLevel = this->mListItemBank[mSlot].Cum20Level;
		}
		SubtractCount = 20;
	}
	else if (SoLuong == 30)
	{
		if (this->mListItemBank[mSlot].Cum30Index != -1)
		{
			MakeItemIndex = this->mListItemBank[mSlot].Cum30Index;
			MakeItemLevel = this->mListItemBank[mSlot].Cum30Level;
		}
		SubtractCount = 30;
	}

	// Kiểm tra tồn kho đủ rút
	if (lpObj->BankJewelData[n].ItemCount < SubtractCount)
		return false;

	// Kiểm tra inventory đủ chỗ
	int MaxCount = gItemManager.GetInventoryItemSpace(lpObj, MakeItemIndex);
	if (MaxCount < 1)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(6));
		return false;
	}

	// === NEW: TẠO ITEM TRƯỚC, TRỪ BANK SAU ===
	if ((SoLuong == 10 && this->mListItemBank[mSlot].Cum10Index == -1) ||
		(SoLuong == 20 && this->mListItemBank[mSlot].Cum20Index == -1) ||
		(SoLuong == 30 && this->mListItemBank[mSlot].Cum30Index == -1))
	{
		int CreateCount = SubtractCount;
		for (int i = 0; i < CreateCount; i++)
		{
			GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y, MakeItemIndex, MakeItemLevel,
				0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
		}
	}
	else
	{
		GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y, MakeItemIndex, MakeItemLevel,
			0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
	}

	// Trừ bank sau khi đã gửi tạo item
	Lock();
	lpObj->BankJewelData[n].ItemCount -= SubtractCount;
	int remain = lpObj->BankJewelData[n].ItemCount;
	Unlock();

	gLog.Output(LOG_BANK_JEWEL, "[JewelBank][%s][%s] Withdraw -%d [%s] -> Remain: %d",
		lpObj->Account, lpObj->Name, SubtractCount,
		gItemLevel.GetItemName(ItemIndex, ItemLevel), remain);

	lpObj->LastTransactionTick = GetTickCount();
	this->UserSendClientInfo(aIndex);
	return true;
}

//====================== RÚT ALL =======================
bool BCustomItemBank::ProcessWithdrawAll(int aIndex, int n)
{
	LPOBJ lpObj = &gObj[aIndex];
	int itemIndex = gObj[aIndex].BankJewelData[n].ItemIndex;
	int itemLevel = gObj[aIndex].BankJewelData[n].ItemLevel;

	int available = gObj[aIndex].BankJewelData[n].ItemCount;
	int maxWithdraw = 0;
	int maxWithdraw1 = gItemManager.GetInventoryItemSpace(lpObj, itemIndex);
	int maxWithdraw2 = this->WithdrawAll;

	if (this->WithdrawAll != -1)
	{
		maxWithdraw = (maxWithdraw2 > maxWithdraw1) ? maxWithdraw1 : maxWithdraw2;
	}
	else
	{
		maxWithdraw = gItemManager.GetInventoryItemSpace(lpObj, itemIndex);
	}

	if (maxWithdraw < 1 || available < 1)
		return false;

	int withdrawCount = min(available, maxWithdraw);

	DWORD CurrentTick = GetTickCount();
	if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		return 0;
	}

	// === NEW: tạo hết trước, rồi trừ bank ===
	for (int i = 0; i < withdrawCount; i++)
	{
		GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y, itemIndex, itemLevel, 0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
	}

	Lock();
	lpObj->BankJewelData[n].ItemCount -= withdrawCount;
	int remain = lpObj->BankJewelData[n].ItemCount;
	Unlock();

	gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(5), withdrawCount, gItemLevel.GetItemName(itemIndex, itemLevel));
	gLog.Output(LOG_BANK_JEWEL, "[JewelBank][%s][%s] WithdrawAll -%d [%s] -> Remain: %d",
		lpObj->Account, lpObj->Name, withdrawCount, gItemLevel.GetItemName(itemIndex, itemLevel), remain);

	lpObj->LastTransactionTick = GetTickCount();
	this->UserSendClientInfo(aIndex);
	return true;
}

int BCustomItemBank::ConvertItemToJewelCount(int ItemIndex, int ItemLevel)
{
	int mSlot = this->GetSlotIsItem(ItemIndex, ItemLevel);
	if (mSlot == -1)
		return 0;

	if (this->mListItemBank[mSlot].ItemIndex == ItemIndex && this->mListItemBank[mSlot].ItemLevel == ItemLevel)
		return 1;
	if (this->mListItemBank[mSlot].Cum10Index == ItemIndex && this->mListItemBank[mSlot].Cum10Level == ItemLevel)
		return 10;
	if (this->mListItemBank[mSlot].Cum20Index == ItemIndex && this->mListItemBank[mSlot].Cum20Level == ItemLevel)
		return 20;
	if (this->mListItemBank[mSlot].Cum30Index == ItemIndex && this->mListItemBank[mSlot].Cum30Level == ItemLevel)
		return 30;

	return 0;
}

//====================== GỬI NGỌC (AUTO SAFE DEPOSIT) =======================
bool BCustomItemBank::ProcessDepositAll(int aIndex, int n)
{
	LPOBJ lpObj = &gObj[aIndex];
	int itemIndex = gObj[aIndex].BankJewelData[n].ItemIndex;
	int itemLevel = gObj[aIndex].BankJewelData[n].ItemLevel;

	if (DenyWhenInvLocked(aIndex, "ITEMBANK-DepositAll")) return false;

	// Cooldown cho GỬI all
	DWORD CurrentTick = GetTickCount();
	if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		return false;
	}

	int count = this->GetInventoryItemCountBank(lpObj, itemIndex, itemLevel);
	if (count < 1)
		return false;

	// === NEW: XÓA TRƯỚC -> CỘNG THEO SỐ XÓA ĐƯỢC ===
	int removed = 0;
	gInventoryLock.LockTagged(aIndex, "ITEMBANK");
	removed = DeleteInventoryItemCountBankEx(lpObj, itemIndex, itemLevel, count);
	gInventoryLock.Unlock(aIndex, "ITEMBANK");


	if (removed <= 0)
	{
		return false;
	}

	if (!this->CongTruBank(aIndex, itemIndex, itemLevel, +removed))
	{
		// rất hiếm: nếu cộng bank fail, không rollback inventory (đơn giản hóa) – nhưng logic CongTruBank chỉ fail do vượt MAX
		gLog.Output(LOG_BANK_JEWEL, "[JewelBank][DepositAll] Add bank FAIL after removed=%d", removed);
		return false;
	}

	lpObj->LastTransactionTick = GetTickCount();
	this->UserSendClientInfo(aIndex);
	return true;
}

// JewelBank processing callback
bool JewelBankTransactionCallback(void* pData)
{
	JewelBankTransactionData* data = (JewelBankTransactionData*)pData;

	int aIndex = data->aIndex;
	int TypeRQ = data->TypeRQ;
	int n = data->n;
	BCustomItemBank* pThis = data->pThis;

	LPOBJ lpObj = &gObj[aIndex];

	int mSlot = pThis->CheckInfoListItemBank(
		lpObj->BankJewelData[n].ItemIndex,
		lpObj->BankJewelData[n].ItemLevel);

	if (mSlot == -1)
		return false;

	switch (TypeRQ)
	{
	case eAutoPick:
		lpObj->BankJewelData[n].AutoPick ^= 1;
		pThis->UserSendClientInfo(aIndex);
		return true;

	case eRut1:
		if (pThis->ProcessWithdraw(aIndex, n, 1))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(5), 1,
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));
			return true;
		}
		return false;

	case eRut10:
		if (pThis->ProcessWithdraw(aIndex, n, 10))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(5), 10,
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));
			return true;
		}
		return false;

	case eRut20:
		if (pThis->ProcessWithdraw(aIndex, n, 20))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(5), 20,
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));
			return true;
		}
		return false;

	case eRut30:
		if (pThis->ProcessWithdraw(aIndex, n, 30))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(5), 30,
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));
			return true;
		}
		return false;

	case eRutAll:
		if (pThis->ProcessWithdrawAll(aIndex, n))
		{
			return true;
		}
		return false;

	case eGuiAll:
	{
		if (DenyWhenInvLocked(aIndex, "ITEMBANK-GuiAll")) return false;

		gInventoryLock.LockTagged(aIndex, "ITEMBANK");  // NEW: giữ lock trong suốt quá trình duyệt inventory

		int totalItemsConsumed = 0;   // số item (slot) đã lấy
		int totalUnitsAdded = 0;   // tổng đơn vị (1/10/20/30) đã cộng vào bank

		// mSlot là slot bank (đã check ở trên), n là index trong BankJewelData
		const DATA_LIST_ITEMBANK& cfg = pThis->mListItemBank[mSlot];

		// Chốt “điểm cộng” vào bank (item gốc)
		int creditIndex = (lpObj->BankJewelData[n].ItemIndex != -1) ? lpObj->BankJewelData[n].ItemIndex : cfg.ItemIndex;
		int creditLevel = (lpObj->BankJewelData[n].ItemLevel != -1) ? lpObj->BankJewelData[n].ItemLevel : cfg.ItemLevel;

		// Sức chứa còn lại của bank cho slot này (chống vượt cap)
		int maxCap = cfg.MaxCountType[lpObj->AccountLevel];
		int haveInBank = lpObj->BankJewelData[n].ItemCount;
		int capacityLeft = (maxCap > haveInBank) ? (maxCap - haveInBank) : 0;

		if (capacityLeft <= 0)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, pThis->GetMessage(6)); // Full
			return true;
		}

		// Duyệt inventory: gom tất cả base + gói 10/20/30
		int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);
		for (int i = INVENTORY_WEAR_SIZE; i < MaxValue && capacityLeft > 0; i++)
		{
			CItem* pItem = &lpObj->Inventory[i];
			if (!pItem->IsItem()) continue;
			if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0)) continue;

			int mul = 0; // hệ số quy đổi
			if (pItem->m_Index == cfg.ItemIndex && (cfg.ItemLevel == -1 || pItem->m_Level == cfg.ItemLevel))   mul = 1;
			else if (pItem->m_Index == cfg.Cum10Index && pItem->m_Level == cfg.Cum10Level) mul = 10;
			else if (pItem->m_Index == cfg.Cum20Index && pItem->m_Level == cfg.Cum20Level) mul = 20;
			else if (pItem->m_Index == cfg.Cum30Index && pItem->m_Level == cfg.Cum30Level) mul = 30;
			else continue;

			// Đếm số lượng trong 1 slot (stack hay không)
			int isStackable = (gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level) > 0) ? 1 : 0;
			int stackCount = isStackable ? (int)pItem->m_Durability : 1; // số viên/cục trong slot này

			// Tổng đơn vị quy đổi của slot này
			int units = stackCount * mul;

			if (units <= 0) continue;

			// Nếu vượt sức chứa còn lại, chỉ lấy phần phù hợp
			int addUnits = (units > capacityLeft) ? capacityLeft : units;
			if (addUnits <= 0) continue;

			// Cộng vào bank
			if (!pThis->CongTruBank(aIndex, creditIndex, creditLevel, +addUnits))
			{
				// Không cộng được (ví dụ đầy đúng lúc) → bỏ qua các slot còn lại
				break;
			}

			totalUnitsAdded += addUnits;
			capacityLeft -= addUnits;

			// Cập nhật/loại bỏ item trong slot i theo phần đã “gửi”
			if (isStackable)
			{
				// số "món" tương ứng đã gửi từ slot này
				// với mul==1: gửi addUnits món
				// với mul>1: gửi addUnits/mul "cục" (lấy phần nguyên)
				int consumedItems = (mul == 1) ? addUnits : (addUnits / mul);

				if (consumedItems >= stackCount)
				{
					gItemManager.InventoryDelItem(lpObj->Index, i);
					gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
					totalItemsConsumed++;
				}
				else if (consumedItems > 0)
				{
					pItem->m_Durability -= consumedItems;
					gItemManager.GCItemDurSend(lpObj->Index, i, (BYTE)pItem->m_Durability, 0);
					totalItemsConsumed++;
				}
				// nếu addUnits < mul → consumedItems = 0, không đụng vào slot (do hết capacityLeft)
			}
			else
			{
				// Item không stack: 1 slot = 1 món; chỉ “ăn” nếu đủ ít nhất 1 lần theo mul
				int needUnitsForThisItem = mul; // để tiêu thụ 1 item không stack (gói 10/20/30) cần đủ mul đơn vị capacity
				if (addUnits >= needUnitsForThisItem)
				{
					gItemManager.InventoryDelItem(lpObj->Index, i);
					gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
					totalItemsConsumed++;
					// Nếu addUnits > mul (hiếm với non-stack), phần dư vẫn đã cộng vào bank, không sao
				}
				// nếu addUnits < mul → không xoá item (đã cộng 0 đơn vị hoặc bị capacity chặn)
			}
		}

		gInventoryLock.Unlock(aIndex, "ITEMBANK");                  // NEW: nhả lock

		if (totalUnitsAdded <= 0)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(1),
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));
		}
		else
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(4),
				totalUnitsAdded,
				gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel));

			gLog.Output(LOG_BANK_JEWEL, "[JewelBank][GuiAll][%s][%s] +%d units to (%d,%d) | items consumed: %d",
				lpObj->Account, lpObj->Name, totalUnitsAdded,
				creditIndex, creditLevel, totalItemsConsumed);
		}

		pThis->UserSendClientInfo(aIndex);
		return true;
	}

	default:
		return false;
	}
}

bool BCustomItemBank::ClientSendRutOrGui(REQUEST_RUTGUIBANK* lpMsg, int aIndex)
{
	if (!this->Enable || !gObjIsConnected(aIndex))
		return false;

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Interface.use != 0 || lpObj->Transaction == 1 || lpObj->PShopOpen != 0)
		return false;

	if (DenyWhenInvLocked(aIndex, "ClientSendRutOrGui")) return false;

	int TypeRQ = lpMsg->TypeSend;
	int n = lpMsg->IndexList;

	if (n < 0 || n >= 100 || gObj[aIndex].BankJewelData[n].ItemIndex == -1)
		return false;

	int mSlot = this->CheckInfoListItemBank(
		gObj[aIndex].BankJewelData[n].ItemIndex,
		gObj[aIndex].BankJewelData[n].ItemLevel);

	if (mSlot == -1)
		return false;

	JewelBankTransactionData transData;
	transData.aIndex = aIndex;
	transData.TypeRQ = TypeRQ;
	transData.n = n;
	transData.pThis = this;

	return this->SafeTransaction(aIndex, JewelBankTransactionCallback, &transData);
}

//====================== SAFE ADD/SUB CORE =======================
bool BCustomItemBank::CongTruBank(int aIndex, int ItemIndex, int ItemLevel, int Value)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!strcmp(lpObj->Account, "") || !strcmp(lpObj->Name, ""))
	{
		return false;
	}

	if (Value == 0)
	{
		return false;
	}

	if (!this->Enable || gObj[aIndex].Type != OBJECT_USER || gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0)
	{
		return false;
	}

	int foundIdx = -1;
	for (int n = 0; n < 100; n++)
	{
		if (lpObj->BankJewelData[n].ItemIndex == ItemIndex && lpObj->BankJewelData[n].ItemLevel == ItemLevel)
		{
			foundIdx = n;
			break;
		}
	}
	if (foundIdx == -1)
	{
		return false;
	}

	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		return false;
	}

	// Tính trước giá trị sau
	int newCount = lpObj->BankJewelData[foundIdx].ItemCount + Value;

	if (Value > 0)
	{
		int maxCount = this->mListItemBank[mSlot].MaxCountType[lpObj->AccountLevel];
		if (newCount > maxCount)
		{
			return false;
		}
	}
	else
	{
		if (newCount < 0)
		{
			return false;
		}
	}

	// Cập nhật trong critical section
	Lock();
	lpObj->BankJewelData[foundIdx].ItemCount = newCount;
	Unlock();

	// Thông báo/log ngoài lock
	if (Value > 0)
	{

		// ========== ALERT CHECK ==========
		DWORD now = GetTickCount();
		if (now - lpObj->BankLastDepositTick > 60000) // >60s, reset cửa sổ
		{
			lpObj->BankRecentDeposit = 0;
			lpObj->BankLastDepositTick = now;
		}
		lpObj->BankRecentDeposit += Value;

		if (lpObj->BankRecentDeposit > this->DepositAlert) // NGƯỠNG ALERT
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[BankAlert][%s][%s] Deposit spike detected: %d jewels in <1min (last add %d)",
				lpObj->Account, lpObj->Name,
				lpObj->BankRecentDeposit, Value);

			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				this->GetMessage(7)); // hoặc GMNotice

			// Tuỳ chọn: Kick user
			// CloseClient(lpObj->Index);
		}
		// ========== END ALERT ==========

		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(4), Value, gItemLevel.GetItemName(ItemIndex, ItemLevel));
		gLog.Output(LOG_BANK_JEWEL, "[BankJewel][Deposit][MAP:%s] [%s][%s] +%d [%s+%d] -> Total:%d",
			gMapManager.GetMapName(lpObj->Map), lpObj->Account, lpObj->Name,
			Value, gItemLevel.GetItemName(ItemIndex, ItemLevel), ItemLevel, newCount);
	}
	else
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(5), Value, gItemLevel.GetItemName(ItemIndex, ItemLevel));
		gLog.Output(LOG_BANK_JEWEL, "[BankJewel][Withdraw][MAP:%s] [%s][%s] %d [%s+%d] -> Total:%d",
			gMapManager.GetMapName(lpObj->Map), lpObj->Account, lpObj->Name,
			Value, gItemLevel.GetItemName(ItemIndex, ItemLevel), ItemLevel, newCount);
	}

	this->UserSendClientInfo(aIndex);
	return true;
}

int BCustomItemBank::GetSlotIsItem(int ItemIndex, int ItemLevel)
{
	int GetSlot = 0;

	std::vector<DATA_LIST_ITEMBANK>::iterator it;
	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
	{
		if (it->Active == 0) continue;

		if (it->ItemIndex == ItemIndex && it->ItemLevel == ItemLevel ||
			it->Cum10Index == ItemIndex && it->Cum10Level == ItemLevel ||
			it->Cum20Index == ItemIndex && it->Cum20Level == ItemLevel ||
			it->Cum30Index == ItemIndex && it->Cum30Level == ItemLevel)
		{
			return GetSlot;
		}
		GetSlot++;
	}
	return -1;
}

int BCustomItemBank::GetCountItemSlot(int mSlot, int ItemIndex, int ItemLevel)
{
	int GetCount = 0;

	std::vector<DATA_LIST_ITEMBANK>::iterator it;
	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
	{
		if (it->Active == 0) continue;

		if (it->ItemIndex == ItemIndex && it->ItemLevel == ItemLevel)
		{
			GetCount += 1;
		}
		if (it->Cum10Index == ItemIndex && it->Cum10Level == ItemLevel)
		{
			GetCount += 10;
		}
		if (it->Cum20Index == ItemIndex && it->Cum20Level == ItemLevel)
		{
			GetCount += 20;
		}
		if (it->Cum30Index == ItemIndex && it->Cum30Level == ItemLevel)
		{
			GetCount += 30;
		}
	}
	return GetCount;
}

DWORD CacheAutoPick = 0;

void BCustomItemBank::ProcAutoPic()
{
	static DWORD s_LastRun = 0;
	DWORD now = GetTickCount();
	if (now < s_LastRun) return;
	s_LastRun = now + 500; // quét nhanh hơn 3s để đỡ “lọt nhịp”, tuỳ bạn

	int nUser;
	for (nUser = OBJECT_START_USER; nUser < MAX_OBJECT; ++nUser)
	{
		LPOBJ lpObj = &gObj[nUser];
		if (lpObj->Type != OBJECT_USER) continue;
		if (!gObjIsConnected(lpObj->Index)) continue;
		if (lpObj->DieRegen != 0) continue;
		if (lpObj->Transaction == 1) continue;
		if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP) continue;
		if (!MAP_RANGE(lpObj->Map)) continue;

		gTransaction[lpObj->Index].AutoPickProcessing = true;

		int pickedCount = 0;

		int i = -1;
		for (i = 0; i < MAX_MAP_ITEM; ++i)
		{
			if (!MAP_ITEM_RANGE(i)) continue;

			CMapItem* lpItem = &gMap[lpObj->Map].m_Item[i];

			// slot rỗng / event / ngoài trạng thái render hợp lệ
			if (lpItem->m_Live == 0) continue;
			if (lpItem->IsEventItem() != 0) continue;
			if (lpItem->m_State != OBJECT_CREATE && lpItem->m_State != OBJECT_PLAYING) continue;

			// ngoài tầm nhìn, hoặc không được nhặt theo rule
			if (!gViewport.CheckViewportObjectPosition(lpObj->Index, lpObj->Map, lpItem->m_X, lpItem->m_Y, gMapManager.GetMapViewRange(lpObj->Map)))
				continue;


			// Chỉ xử lý item thuộc bank
			int bankSlot = gBCustomItemBank.GetSlotIsItem(lpItem->m_Index, lpItem->m_Level);
			if (bankSlot == -1) continue;

			if (!gMap[lpObj->Map].CheckItemGive(lpObj->Index, i))
				continue;


			// Theo CGItemGetRecv: kiểm tra flag auto-pick bằng cặp index/level cấu hình trong bank
			int cfgIdx = gBCustomItemBank.mListItemBank[bankSlot].ItemIndex;
			int cfgLvl = gBCustomItemBank.mListItemBank[bankSlot].ItemLevel;
			if (!gBCustomItemBank.CheckItemBankAutoPick(lpObj->Index, cfgIdx, cfgLvl))
				continue;

			// Quy đổi số đơn vị SL (1/10/20/30)
			int SL = gBCustomItemBank.GetCountItemSlot(bankSlot, lpItem->m_Index, lpItem->m_Level);
			if (SL <= 0) continue;


			//// 1) Đánh dấu chết để hệ thống khác bỏ qua ngay
			//lpItem->m_Live = 0;
			//lpItem->m_Give = 1;
			//lpItem->m_State = OBJECT_DIECMD;	// giống CMap::ItemGive

			gMap[lpObj->Map].ItemGive(lpObj->Index, i);

			// Cộng bank
			if (!gBCustomItemBank.CongTruBank(lpObj->Index, cfgIdx, cfgLvl, SL))
			{
				// cộng thất bại -> trả lại cho vòng sau/ người khác
				lpItem->m_Live = 1;
				continue;
			}

			CItem& item = *lpItem;


			// Thông báo nhặt
			IGMU_DropNotice.PickUpNotice(lpObj, lpItem);

			GCPartyItemInfoSend(lpObj->Index, &item);

			lpItem->Clear();

			//pickedCount++;

			gLog.Output(LOG_BANK_JEWEL, "[JewelBank][AutoPick][%s][%s] +%d [%s]",
				lpObj->Account, lpObj->Name, SL, gItemLevel.GetItemName(cfgIdx, cfgLvl));
		}

		gTransaction[lpObj->Index].AutoPickProcessing = false;
	}
}

#endif
