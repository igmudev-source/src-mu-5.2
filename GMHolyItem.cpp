#include "StdAfx.h"
#include "Util.h"
#include "Notice.h"
#include "Message.h"
#include "GameMain.h"
#include "MemScript.h"
#include "DSProtocol.h"
#include "GMHolyItem.h"
#include "ItemStack.h"

static __int64 Clamp64(__int64 v, __int64 lo, __int64 hi)
{
	if (v < lo) return lo;
	if (v > hi) return hi;
	return v;
}

static int IsValidIndexRange(int idx, int size)
{
	return (idx >= 0 && idx < size);
}

CGMHolyItem::CGMHolyItem()
{
	// Sửa đúng MAX 64-bit signed
	//bItemCountMax = 9223372036854775807LL;
	//bItemCountMin = 0LL;

	bItemCountMax = 8223372036854775807; 
	bItemCountMin = 0x0000000000000000;
}

CGMHolyItem::~CGMHolyItem()
{
	m_bItems.clear();
}

void CGMHolyItem::LoadInfo(char* filename)
{
#ifdef INVENTORY_HOLY_JOH
	CMemScript* lpMemScript = new CMemScript;

	if (lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR, filename);
		return;
	}

	if (lpMemScript->SetBuffer(filename) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	m_bItems.clear();

	try
	{
		while (true)
		{
			if (lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if (strcmp("end", lpMemScript->GetString()) == 0)
			{
				break;
			}

			template_holy info;
			memset(&info, 0, sizeof(info));

			info.ItemIndex = lpMemScript->GetNumber();
			info.ItemLevel = lpMemScript->GetAsNumber();
			info.BundledIndex = lpMemScript->GetAsNumber();
			info.ValueUnit = lpMemScript->GetAsNumber();

			// Bảo vệ chỉ số ValuePack
			int i;
			for (i = 0; i < MAX_JEWEL_PACKAGE; i++)
			{
				info.ValuePack[i] = lpMemScript->GetAsNumber();
				if (info.ValuePack[i] < 0) info.ValuePack[i] = 0;
			}

			lpMemScript->GetAsString(); // bỏ qua comment cuối dòng nếu có
			m_bItems.push_back(info);
		}
	}
	catch (...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
#endif // INVENTORY_HOLY_JOH
}

bool CGMHolyItem::GetInfo(int index, template_holy* lpInfo)
{
	if (index >= 0 && (size_t)index < m_bItems.size())
	{
		(*lpInfo) = m_bItems[index];
		return true;
	}
	return false;
}

void CGMHolyItem::DGHolyInventoryReq(int aIndex)
{
#ifdef INVENTORY_HOLY_JOH
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsAccountValid(aIndex, lpObj->Account) == 0)
	{
		LogAdd(LOG_RED, "[DGHolyInventoryReq] Invalid Account [%d](%s)", aIndex, lpObj->Account);
		return;
	}

	if (lpObj->LoadHolyInventory != 0)
	{
		return;
	}

	SDHP_INVENTORY_HOLY_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.header.set(0x41, 0x00, sizeof(pMsg));
	pMsg.index = aIndex;

	memcpy(pMsg.account, gObj[aIndex].Account, sizeof(pMsg.account));
	memcpy(pMsg.name, gObj[aIndex].Name, sizeof(pMsg.name));

	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);
#endif // INVENTORY_HOLY_JOH
}

void CGMHolyItem::DGHolyInventoryRecv(SDHP_INVENTORY_HOLY_RECV* lpMsg)
{
#ifdef INVENTORY_HOLY_JOH
	if (gObjIsAccountValid(lpMsg->index, lpMsg->account) == 0)
	{
		LogAdd(LOG_RED, "[DGHolyInventoryRecv] Invalid Account [%d](%s)", lpMsg->index, lpMsg->account);
		CloseClient(lpMsg->index);
		return;
	}

	if (gObjIsConnected(lpMsg->index) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->index];

	if (lpObj->LoadHolyInventory != 0)
	{
		return;
	}

	lpObj->LoadHolyInventory = 1;

	int n;
	for (n = 0; n < HOLY_INVENTORY_SIZE; n++)
	{
		DBItemByteConvert(n, lpMsg->Inventory[n], &lpObj->HolyInventory[n]);
	}

	GCInventoryListSend(lpMsg->index);
#endif // INVENTORY_HOLY_JOH
}

void CGMHolyItem::DGHolyInventorySave(int aIndex)
{
#ifdef INVENTORY_HOLY_JOH
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->LoadHolyInventory == 0)
	{
		return;
	}

	SDHP_INVENTORY_HOLY_SAVE_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.header.set(0x41, 0x01, sizeof(pMsg));

	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));
	memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));

	int n;
	for (n = 0; n < HOLY_INVENTORY_SIZE; n++)
	{
		ItemByteConvert(n, pMsg.Inventory[n], lpObj->HolyInventory[n]);
	}

	gDataServerConnection.DataSend((BYTE*)&pMsg, sizeof(pMsg));
#endif // INVENTORY_HOLY_JOH
}

// ===== PHÂN TRANG, KHÔNG BAO GIỜ TRÀN BUFFER =====
void CGMHolyItem::GCInventoryListSend(int aIndex)
{
#ifdef INVENTORY_HOLY_JOH
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// Tăng buffer rộng rãi và chia trang nếu đầy
	BYTE send[2048];

	PMSG_INVENTORY_HOLY_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.header.setE(0x4F, 0x01, 0);

	// layout page
	int pageSize = sizeof(pMsg);
	int pageCount = 0;

	PMSG_INVENTORY_HOLY info;
	memset(&info, 0, sizeof(info));

	int n;
	for (n = 0; n < HOLY_INVENTORY_SIZE; n++)
	{
		if (lpObj->HolyInventory[n].bItemindex != -1)
		{
			// build info
			memset(&info, 0, sizeof(info));
			info.Inventory[11] = (BYTE)n;
			this->ItemByteConvert(n, info.Inventory, lpObj->HolyInventory[n]);

			// nếu thêm nữa bị tràn -> chốt trang hiện tại, gửi đi, rồi mở trang mới
			if ((pageSize + (int)sizeof(info)) > (int)sizeof(send))
			{
				// chốt trang
				pMsg.header.size[0] = SET_NUMBERHB(pageSize);
				pMsg.header.size[1] = SET_NUMBERLB(pageSize);
				memcpy(send, &pMsg, sizeof(pMsg));
				DataSend(aIndex, send, pageSize);

				// reset trang
				memset(&pMsg, 0, sizeof(pMsg));
				pMsg.header.setE(0x4F, 0x01, 0);
				pageSize = sizeof(pMsg);
				pageCount = 0;
			}

			memcpy(&send[pageSize], &info, sizeof(info));
			pageSize += sizeof(info);
			pageCount++;
			pMsg.Value = (BYTE)pageCount;
		}
	}

	// gửi trang cuối (nếu có)
	if (pageCount > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(pageSize);
		pMsg.header.size[1] = SET_NUMBERLB(pageSize);
		memcpy(send, &pMsg, sizeof(pMsg));
		DataSend(aIndex, send, pageSize);
	}
	else
	{
		// vẫn gửi gói rỗng để client clear view nếu cần
		pMsg.header.size[0] = SET_NUMBERHB(sizeof(pMsg));
		pMsg.header.size[1] = SET_NUMBERLB(sizeof(pMsg));
		memcpy(send, &pMsg, sizeof(pMsg));
		DataSend(aIndex, send, sizeof(pMsg));
	}
#endif // INVENTORY_HOLY_JOH
}

// Pack: 8 byte count (LE), 2 byte bItemindex tại +8, 1 byte bItemLevel tại +10, 1 byte slot tại +11
void CGMHolyItem::ItemByteConvert(int index, BYTE* btData, HOLY_INVENTORY lpItem)
{
	// an toàn: clear 12 byte vùng ghi (nếu caller cấp hơn 12 cũng không sao)
	memset(btData, 0, 12);

	// count 8 byte little-endian
	unsigned __int64 cnt = (unsigned __int64)Clamp64(lpItem.bItemCount, bItemCountMin, bItemCountMax);

	btData[0] = (BYTE)(cnt & 0xFF);
	btData[1] = (BYTE)((cnt >> 8) & 0xFF);
	btData[2] = (BYTE)((cnt >> 16) & 0xFF);
	btData[3] = (BYTE)((cnt >> 24) & 0xFF);
	btData[4] = (BYTE)((cnt >> 32) & 0xFF);
	btData[5] = (BYTE)((cnt >> 40) & 0xFF);
	btData[6] = (BYTE)((cnt >> 48) & 0xFF);
	btData[7] = (BYTE)((cnt >> 56) & 0xFF);

	// bItemindex (2 byte)
	memcpy(btData + 8, &lpItem.bItemindex, 2);

	// bổ sung level + slot
	btData[10] = (BYTE)lpItem.bItemLevel;
	btData[11] = (BYTE)index;
}

void CGMHolyItem::DBItemByteConvert(int index, BYTE* btData, HOLY_INVENTORY* lpItem)
{
	// Phục hồi đúng 8 byte little-endian
	__int64 v = 0;
	v |= (__int64)btData[0];
	v |= ((__int64)btData[1]) << 8;
	v |= ((__int64)btData[2]) << 16;
	v |= ((__int64)btData[3]) << 24;
	v |= ((__int64)btData[4]) << 32;
	v |= ((__int64)btData[5]) << 40;
	v |= ((__int64)btData[6]) << 48;
	v |= ((__int64)btData[7]) << 56;

	lpItem->bItemCount = Clamp64(v, bItemCountMin, bItemCountMax);

	// bItemindex 2 byte tại +8
	memcpy(&lpItem->bItemindex, btData + 8, 2);

	// bItemLevel tại +10 (nếu có lưu)
	lpItem->bItemLevel = btData[10];

	// Chuẩn hóa theo dữ liệu config (nếu vector m_bItems có phần tử tương ứng)
	if (IsValidIndexRange(index, (int)m_bItems.size()))
	{
		// Nếu còn rỗng hoặc sai, đồng bộ lại theo cấu hình
		if (lpItem->bItemindex == -1 || lpItem->bItemindex != m_bItems[index].ItemIndex)
		{
			lpItem->bItemindex = m_bItems[index].ItemIndex;
		}

		lpItem->bItemLevel = m_bItems[index].ItemLevel;
	}
}

void CGMHolyItem::GCInventoryRemove(int aIndex, PMSG_INVENTORY_HOLY_RECV* Data)
{
#ifdef INVENTORY_HOLY_JOH
	if (!gObjIsConnected(aIndex) || gObj[aIndex].CloseType != -1 ||
		gObj[aIndex].Type != OBJECT_USER || gObj[aIndex].IsBot >= 1 ||
		gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0 ||
		gObj[aIndex].Map == g_pBattleRoyale.EventMap ||
		gObj[aIndex].Map == g_pBattleZombie.EventMap ||
		gObj[aIndex].Map == gBEventEndLess.mEventConfigMAP->EventMap*/)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2255));
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE btType = Data->btType;
	BYTE btIndex = Data->btIndex;
	DWORD btValue = Data->btValue;

	if (btValue == 0)
	{
		return;
	}

	if (!IsValidIndexRange(btIndex, HOLY_INVENTORY_SIZE))
	{
		return;
	}

	template_holy item_info;
	if (this->GetInfo(btIndex, &item_info) == false)
	{
		return;
	}

	HOLY_INVENTORY* ItemHoly = &lpObj->HolyInventory[btIndex];

	// Tính số muốn đổi ra thật sự (đơn vị)
	__int64 btValueReal = (__int64)btValue;
	__int64 btStockBank = Clamp64(ItemHoly->bItemCount, bItemCountMin, bItemCountMax);

	int btBundledLevel = ((int)btType) - 1; // 0=đổi vật phẩm gốc; 1..=bundle

	int ItemIndex = item_info.ItemIndex;
	int ItemLevel = item_info.ItemLevel;
	int BundledIndex = item_info.BundledIndex;

	if (btType != 0)
	{
		// bundle theo cấp
		if (btBundledLevel < 0 || btBundledLevel >= MAX_JEWEL_PACKAGE)
		{
			return;
		}
		btValueReal = (__int64)btValue * item_info.ValuePack[btBundledLevel];
	}

	// Không đủ tồn kho
	if (btStockBank <= bItemCountMin || btValueReal <= 0 || btValueReal > btStockBank)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "%s: (%lld of %lld)", gMessage.GlobalText(822), btValueReal, btStockBank);
		return;
	}

	// Kiểm tra slot trống trước khi tạo
	if (btType == 0)
	{
		// đổi ra ItemIndex với số lượng btValueReal
		if (gItemManager.CheckItemInventorySpace(lpObj, ItemIndex, btValueReal, true, true) == false)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(824));
			return;
		}

		// Tạo từng món (giữ nguyên mô hình hiện tại để an toàn)
		__int64 i;
		for (i = 0; i < btValueReal; i++)
		{
			BYTE levelCreate = (BYTE)((ItemLevel >= 0) ? ItemLevel : 0);
			GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, ItemIndex, levelCreate, 1, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0);
		}
	}
	else
	{
		// bundle → tạo BundledIndex với Level = btBundledLevel và số lượng = btValue
		if (BundledIndex == -1)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "[%s][BundledIndex:-1 | btBundledLevel:%d]", gMessage.GlobalText(822), btBundledLevel);
			return;
		}

		if (gItemManager.CheckItemInventorySpace(lpObj, BundledIndex, btValue, true, true) == false)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(824));
			return;
		}

		__int64 j;
		for (j = 0; j < (__int64)btValue; j++)
		{
			GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, BundledIndex, (BYTE)btBundledLevel, 1, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0);
		}
	}

	// Trừ kho và clamp
	ItemHoly->bItemCount = Clamp64(ItemHoly->bItemCount - btValueReal, bItemCountMin, bItemCountMax);

	gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(823));
	GCInventoryListSend(aIndex);
#endif
}

void CGMHolyItem::GCInventoryAddItem(int aIndex, PMSG_INVENTORY_HOLY_RECV* Data)
{
#ifdef INVENTORY_HOLY_JOH
	if (!gObjIsConnected(aIndex) || gObj[aIndex].CloseType != -1 ||
		gObj[aIndex].Type != OBJECT_USER || gObj[aIndex].IsBot >= 1 ||
		gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0 ||
		gObj[aIndex].Map == g_pBattleRoyale.EventMap ||
		gObj[aIndex].Map == g_pBattleZombie.EventMap ||
		gObj[aIndex].Map == gBEventEndLess.mEventConfigMAP->EventMap*/)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2255));
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE btType = Data->btType;   // hiện không dùng ở Add
	BYTE btIndex = Data->btIndex;
	DWORD btValue = Data->btValue; // hiện không dùng ở Add (theo mô hình quét inv)

	UNREFERENCED_PARAMETER(btType);
	UNREFERENCED_PARAMETER(btValue);

	if (!IsValidIndexRange(btIndex, HOLY_INVENTORY_SIZE))
	{
		return;
	}

	template_holy item_info;
	if (this->GetInfo(btIndex, &item_info) == false)
	{
		return;
	}

	HOLY_INVENTORY* ItemHoly = &lpObj->HolyInventory[btIndex];

	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return;
	}

	__int64 btValueReal = 0;

	int ItemIndex = item_info.ItemIndex;
	int ItemLevelCfg = item_info.ItemLevel;    // -1 = chấp nhận mọi level khi gom
	int BundledIndex = item_info.BundledIndex;

	__int64 PackBundled1 = item_info.ValuePack[0]; // level 0
	__int64 PackBundled2 = item_info.ValuePack[1]; // level 1
	__int64 PackBundled3 = item_info.ValuePack[2]; // level 2

	int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);

	// Duyệt từ cuối về đầu để xóa an toàn
	int i;
	for (i = MaxValue - 1; i >= INVENTORY_WEAR_SIZE; i--)
	{
		CItem* pIt = &lpObj->Inventory[i];
		if (pIt->IsItem() == 0)
		{
			continue;
		}

		// Gom vật phẩm gốc
		if (pIt->m_Index == ItemIndex && (ItemLevelCfg == -1 || ItemLevelCfg == pIt->m_Level))
		{
			if (gItemStack.GetItemMaxStack(ItemIndex, pIt->m_Level) != 0)
			{
				// đồ stack: Durability là số đếm
				if (pIt->m_Durability >= 1.0f)
				{
					btValueReal += (__int64)pIt->m_Durability;
				}
			}
			else
			{
				// đồ không stack: +1 mỗi món
				btValueReal += 1;
			}

			gItemManager.InventoryDelItem(lpObj->Index, i);
			gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
			continue;
		}

		// Gom bundle (BundledIndex, level 0..2)
		if (pIt->m_Index == BundledIndex)
		{
			if (pIt->m_Level == 2)
			{
				btValueReal += PackBundled3;
				gItemManager.InventoryDelItem(lpObj->Index, i);
				gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
			}
			else if (pIt->m_Level == 1)
			{
				btValueReal += PackBundled2;
				gItemManager.InventoryDelItem(lpObj->Index, i);
				gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
			}
			else if (pIt->m_Level == 0)
			{
				btValueReal += PackBundled1;
				gItemManager.InventoryDelItem(lpObj->Index, i);
				gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
			}
		}
	}

	if (btValueReal > 0)
	{
		// Cộng và clamp
		__int64 after = ItemHoly->bItemCount + btValueReal;
		if (after < ItemHoly->bItemCount) // overflow guard (dù đã dùng 64-bit)
		{
			after = bItemCountMax;
		}
		ItemHoly->bItemCount = Clamp64(after, bItemCountMin, bItemCountMax);

		GCInventoryListSend(aIndex);
	}
#endif
}
