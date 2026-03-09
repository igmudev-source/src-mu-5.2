#include "StdAfx.h"
#include "IGMU_CustomItemBank.h"
#include "user.h"
#include "Message.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "ItemManager.h"
#include "GameMain.h"
#include "Util.h"
#include "ItemLevel.h"
#include "Log.h"
#include "ItemStack.h"
#include "IGMU_CustomChoTroi.h"
#include "MapManager.h"
#include "Viewport.h"
#include "Map.h"
#include "ServerInfo.h"
#include "TransactionSafeSystem.h"
#include "InventoryLock.h"
#include "IGMU_DropNotice.h"
#include "ItemSerialLock.h"

extern bool g_BankFreezeForShutdown = false;

#if (JEWELBANKVER2)
BCustomItemBank gBCustomItemBank;
static std::map<int, BANK_PENDING_WD> g_BankPendingWD; // key=aIndex
static std::map<int, int> g_BankPendingCreatedOK; // key=aIndex, value=đã tạo thành công bao nhiêu item
static CCriticalSection g_csBankPending;

#define LOG_BANK_ACTION(lpObj, msg) \
gLog.Output(LOG_BANK_JEWEL, \
"[NGAN_HANG][HANH_DONG] Acc=%s | Name=%s | %s", \
lpObj->Account, lpObj->Name, msg)

#define LOG_BANK_BLOCK(lpObj, reason) \
gLog.Output(LOG_BANK_JEWEL, \
"[NGAN_HANG][BI_CHAN] Acc=%s | Name=%s | LyDo=%s", \
lpObj->Account, lpObj->Name, reason)

#define LOG_BANK_STATE(lpObj, state) \
gLog.Output(LOG_BANK_JEWEL, \
"[NGAN_HANG][TRANG_THAI] Acc=%s | Name=%s | %s", \
lpObj->Account, lpObj->Name, state)

#define LOG_BANK_DATA(lpObj, fmt, ...) \
gLog.Output(LOG_BANK_JEWEL, \
"[NGAN_HANG][CHI_TIET] Acc=%s | Name=%s | " fmt, \
lpObj->Account, lpObj->Name, __VA_ARGS__)

BCustomItemBank::BCustomItemBank()
{
	this->Enable = 0;
	InitializeCriticalSection(&m_cs);
}

BCustomItemBank::~BCustomItemBank()
{
	DeleteCriticalSection(&m_cs);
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
		if (gObj[n].IsBot >= 1 || (gObj[n].m_OfflineMode != 0 && gObj[n].IsSystemAction == 0))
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

static std::map<int, DWORD> s_BankTxTick;
static CCriticalSection s_csBankTxTick;
static CCriticalSection s_csBankBeginEnd;          // atomic check/set BankProcessing
static CCriticalSection s_csBankLastOp;           // protect last op tick
static std::map<int, DWORD> s_BankLastOpTick;     // key=aIndex
static DWORD s_BankGlobalTxId = 0;                // global tx counter
static CCriticalSection s_csBankTxId;

static DWORD Bank_NextTxId()
{
	DWORD id = 0;
	s_csBankTxId.lock();
	s_BankGlobalTxId++;
	id = s_BankGlobalTxId;
	s_csBankTxId.unlock();
	return id;
}

static bool Bank_EarlySpamBlock(int aIndex, DWORD minIntervalMs, const char* opTag, LPOBJ lpObj)
{
	DWORD now = GetTickCount();
	DWORD last = 0;

	s_csBankLastOp.lock();
	std::map<int, DWORD>::iterator it = s_BankLastOpTick.find(aIndex);
	if (it != s_BankLastOpTick.end())
	{
		last = it->second;
	}
	if (last != 0 && (now - last) < minIntervalMs)
	{
		s_csBankLastOp.unlock();

		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][%s][CHAN] Acc=%s Name=%s | LyDo=SpamPacket | Δ=%u ms | Min=%u ms",
			(opTag ? opTag : "OP"), lpObj->Account, lpObj->Name,
			(now - last), minIntervalMs);

		return false;
	}

	// set last tick ngay khi accept (tránh lọt 2 packet cùng tick)
	s_BankLastOpTick[aIndex] = now;
	s_csBankLastOp.unlock();
	return true;
}

class BankTxGuard
{
public:
	BankTxGuard(BCustomItemBank* pBank, int aIndex, const char* opTag, DWORD minIntervalMs)
	{
		m_pBank = pBank;
		m_aIndex = aIndex;
		m_ok = false;
		m_txid = 0;
		memset(m_op, 0, sizeof(m_op));
		if (opTag)
		{
			strncpy(m_op, opTag, sizeof(m_op) - 1);
		}

		if (m_pBank == 0) return;
		if (m_aIndex < 0 || m_aIndex >= MAX_OBJECT) return;
		if (!gObjIsConnected(m_aIndex)) return;

		LPOBJ lpObj = &gObj[m_aIndex];
		if (lpObj->Type != OBJECT_USER) return;

		// 1) HARD early spam block (TRƯỚC khi chạm vào inventory/bank)
		if (!Bank_EarlySpamBlock(m_aIndex, minIntervalMs, m_op, lpObj))
		{
			return;
		}

		// 2) Atomic begin (không cho 2 giao dịch chồng)
		if (!m_pBank->BeginBankTransaction(m_aIndex))
		{
			return;
		}

		m_txid = Bank_NextTxId();

		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][%s][BEGIN] TX=%u Acc=%s Name=%s",
			m_op, m_txid, lpObj->Account, lpObj->Name);

		m_ok = true;
	}

	~BankTxGuard()
	{
		if (m_ok && m_pBank)
		{
			LPOBJ lpObj = &gObj[m_aIndex];

			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][%s][END] TX=%u Acc=%s Name=%s",
				m_op, m_txid, lpObj->Account, lpObj->Name);

			m_pBank->EndBankTransaction(m_aIndex);
		}
	}

	bool IsOK() const { return m_ok; }
	DWORD TxId() const { return m_txid; }

private:
	BCustomItemBank* m_pBank;
	int m_aIndex;
	bool m_ok;
	DWORD m_txid;
	char m_op[16];
};
bool BCustomItemBank::BeginBankTransaction(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	// ========== ATOMIC BEGIN/END (CHỐNG RACE) ==========
	s_csBankBeginEnd.lock();

	// nếu đang kẹt quá lâu -> tự nhả
	if (gTransaction[aIndex].BankProcessing)
	{
		DWORD last = 0;
		s_csBankTxTick.lock();
		std::map<int, DWORD>::iterator it = s_BankTxTick.find(aIndex);
		if (it != s_BankTxTick.end())
		{
			last = it->second;
		}
		s_csBankTxTick.unlock();

		if (last != 0 && (GetTickCount() - last) > 15000) // 15s
		{
			gTransaction[aIndex].BankProcessing = false;
			gTransaction[aIndex].WithdrawAll = false;

			s_csBankTxTick.lock();
			s_BankTxTick.erase(aIndex);
			s_csBankTxTick.unlock();

			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][WATCHDOG] Force unlock BankProcessing (timeout) Acc=%s Name=%s",
				lpObj->Account, lpObj->Name);
		}
	}

	if (gTransaction[aIndex].BankProcessing)
	{
		s_csBankBeginEnd.unlock();
		LOG_BANK_BLOCK(lpObj, "Dang co giao dich ngan hang khac chua ket thuc");
		return false;
	}

	// ====== SET PROCESSING (FIX CHÍNH) ======
	gTransaction[aIndex].BankProcessing = true;

	// tick
	s_csBankTxTick.lock();
	s_BankTxTick[aIndex] = GetTickCount();
	s_csBankTxTick.unlock();

	s_csBankBeginEnd.unlock();

	LOG_BANK_STATE(lpObj, "Bat dau khoa giao dich ngan hang");
	return true;
}


void BCustomItemBank::EndBankTransaction(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	// ========== ATOMIC BEGIN/END (CHỐNG RACE) ==========
	s_csBankBeginEnd.lock();

	gTransaction[aIndex].WithdrawAll = false;

	// ====== CLEAR PROCESSING (FIX CHÍNH) ======
	gTransaction[aIndex].BankProcessing = false;

	s_csBankTxTick.lock();
	s_BankTxTick.erase(aIndex);
	s_csBankTxTick.unlock();

	s_csBankBeginEnd.unlock();

	LOG_BANK_STATE(lpObj, "Ket thuc khoa giao dich ngan hang");
}

int BCustomItemBank::Bank_GetUnitsPerItem(const BANK_PENDING_WD& wd)
{
	// Nếu rút dạng “cục 10/20/30” thì CreateCount thường = 1, nhưng thực tế tương ứng 10/20/30 đơn vị ngọc
	if (wd.CreateCount == 1 && (wd.SoLuong == 10 || wd.SoLuong == 20 || wd.SoLuong == 30))
	{
		return wd.SoLuong;
	}
	return 1; // mặc định: mỗi item = 1 ngọc
}

static bool Bank_HasDuplicateSerialInInventory(LPOBJ lpObj, const char* tag)
{
	return gObjAntiDupeCheckInventorySerial(lpObj, tag);
}

static void BankPending_Set(int aIndex, const BANK_PENDING_WD& wd)
{
	g_csBankPending.lock();
	g_BankPendingWD[aIndex] = wd;
	g_csBankPending.unlock();
}

static bool BankPending_Get(int aIndex, BANK_PENDING_WD& out)
{
	bool ok = false;
	g_csBankPending.lock();
	std::map<int, BANK_PENDING_WD>::iterator it = g_BankPendingWD.find(aIndex);
	if (it != g_BankPendingWD.end())
	{
		out = it->second;
		ok = true;
	}
	g_csBankPending.unlock();
	return ok;
}

static void BankPending_Erase(int aIndex)
{
	g_csBankPending.lock();
	std::map<int, BANK_PENDING_WD>::iterator it = g_BankPendingWD.find(aIndex);
	if (it != g_BankPendingWD.end())
	{
		g_BankPendingWD.erase(it);
	}
	g_BankPendingCreatedOK.erase(aIndex);
	g_csBankPending.unlock();
}

static int BankPending_Exists_Locked(int aIndex)
{
	return (g_BankPendingWD.find(aIndex) != g_BankPendingWD.end()) ? 1 : 0;
}

int BCustomItemBank::BankPending_Exists(int aIndex)
{
	int r = 0;
	g_csBankPending.lock();
	r = BankPending_Exists_Locked(aIndex);
	g_csBankPending.unlock();
	return r;
}

// thay thế BankPending_Clear cũ bằng bản này
void BCustomItemBank::BankPending_Clear(int aIndex)
{
	BankPending_Erase(aIndex);
}

void BCustomItemBank::ForceResetOnLogout(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	// 1) Clear pending withdraw / created counters (tránh dính user mới)
	g_csBankPending.lock();
	g_BankPendingWD.erase(aIndex);
	g_BankPendingCreatedOK.erase(aIndex);
	g_csBankPending.unlock();

	// 2) Clear tick map của BankTxGuard (nếu bạn dùng s_BankTxTick)
	s_csBankTxTick.lock();
	s_BankTxTick.erase(aIndex);
	s_csBankTxTick.unlock();

	// 3) Clear trạng thái transaction
	gTransaction[aIndex].WithdrawAll = false;
	gTransaction[aIndex].BankProcessing = false;

	// 4) Clear anti-spam map nếu có (Bank_EarlySpamBlock)
	s_csBankLastOp.lock();
	s_BankLastOpTick.erase(aIndex);
	s_csBankLastOp.unlock();

	gLog.Output(LOG_BANK_JEWEL,
		"[JBV2][FORCE_RESET] aIndex=%d Acc=%s Name=%s T=%u",
		aIndex, lpObj->Account, lpObj->Name, GetTickCount());
}

void BCustomItemBank::OnCreateItemResult(int aIndex, int itemIndex, int itemLevel, BYTE invSlot)
{
	g_csBankPending.lock();

	std::map<int, BANK_PENDING_WD>::iterator it = g_BankPendingWD.find(aIndex);
	if (it == g_BankPendingWD.end())
	{
		g_csBankPending.unlock();
		return;
	}

	BANK_PENDING_WD& wd = it->second;

	if (wd.Active == 0 ||
		wd.MakeItemIndex != itemIndex ||
		wd.MakeItemLevel != itemLevel)
	{
		g_csBankPending.unlock();
		return;
	}

	int& createdOK = g_BankPendingCreatedOK[aIndex];

	if (invSlot != 0xFF)
	{
		createdOK++;

		// đủ số item đã tạo
		if (createdOK >= wd.CreateCount)
		{
			wd.Active = 0;
			g_BankPendingCreatedOK.erase(aIndex);
			g_BankPendingWD.erase(aIndex);
		}

		g_csBankPending.unlock();
		return;
	}

	// FAIL -> rollback
	int remain = wd.CreateCount - createdOK;
	if (remain < 1) remain = 1;

	int refund = remain * Bank_GetUnitsPerItem(wd);

	wd.Active = 0;
	g_BankPendingCreatedOK.erase(aIndex);
	g_BankPendingWD.erase(aIndex);

	g_csBankPending.unlock();

	// rollback làm ngoài lock
	this->CongTruBank(aIndex, itemIndex, itemLevel, refund);
	this->GSSendDSSaveDataUser(aIndex, 6010);
}


//====================== CORE PROTECTION ===========================
bool BCustomItemBank::SafeTransaction(int aIndex, TransactionCallbackFunc func, void* pContext)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!this->BeginBankTransaction(aIndex))
	{
		return false;
	}

	bool result = false;

	__try
	{
		LOG_BANK_ACTION(lpObj, "Bat dau xu ly giao dich an toan");
		result = func(pContext);
	}
	__except (EXCEPTION_EXECUTE_HANDLER)
	{
		LOG_BANK_ACTION(lpObj, "LOI HE THONG! Giao dich bi huy de bao ve du lieu");
		result = false;
	}

	this->EndBankTransaction(aIndex);
	return result;
}


void BCustomItemBank::GSSendDSGetData(int aIndex) // Gửi yêu cầu đến DS để lấy dữ liệu SQL
{
	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT ||
		gObj[aIndex].Type != OBJECT_USER || !gObjIsConnected(aIndex) ||
		gObj[aIndex].IsBot >= 1 || (gObj[aIndex].m_OfflineMode != 0 && gObj[aIndex].IsSystemAction == 0))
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

static int DeleteInventoryItemCountBankEx(LPOBJ lpObj, int index, int level, int want)
{
	if (lpObj == NULL || want <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][XOÁ_ITEM][HUỶ] Người chơi NULL hoặc số lượng cần xoá không hợp lệ (want=%d)",
			want);
		return 0;
	}

	int removed = 0;
	int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][XOÁ_ITEM][BẮT_ĐẦU] Acc=%s Name=%s | Cần xoá=%d | Item=%d Level=%d | SlotMax=%d",
		lpObj->Account, lpObj->Name, want, index, level, MaxValue);

	// Duyệt từ cuối túi để tránh dồn stack sai
	for (int n = MaxValue - 1; n >= 0 && removed < want; n--)
	{
		CItem* pItem = &lpObj->Inventory[n];

		// ===== BỎ QUA SLOT TRỐNG =====
		if (!pItem->IsItem())
			continue;

		// ===== ITEM KHÔNG ĐƯỢC PHÉP GIAO DỊCH =====
		if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0))
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[BANK][XOÁ_ITEM][BỎ_QUA] Slot=%d | Item không cho phép thao tác",
				n);
			continue;
		}

		// ===== KHÔNG ĐÚNG ITEM =====
		if (pItem->m_Index != index)
			continue;

		if (level != -1 && pItem->m_Level != level)
			continue;

		// ================= SERIAL LOCK =================
		DWORD serial = pItem->m_Serial;
		bool needLock = (serial != 0);

		if (needLock)
		{
			// Serial đang bị lock ở nơi khác
			if (gItemSerialLock.IsLocked(serial))
			{
				gLog.Output(LOG_HACK,
					"[ANTI_DUPE][BANK][BỎ_QUA] Acc=%s Name=%s Slot=%d | Serial=%08X đang bị LOCK",
					lpObj->Account, lpObj->Name, n, serial);
				continue;
			}

			// Không lock được → bỏ
			if (!gItemSerialLock.TryLock(serial, lpObj->Index))
			{
				gLog.Output(LOG_HACK,
					"[ANTI_DUPE][BANK][BỎ_QUA] Acc=%s Name=%s Slot=%d | Không lock được Serial=%08X",
					lpObj->Account, lpObj->Name, n, serial);
				continue;
			}
		}

		// ================= XỬ LÝ STACK / NON-STACK =================
		int maxStack = gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level);

		// ===== ITEM KHÔNG STACK =====
		if (maxStack <= 0)
		{
			gItemManager.InventoryDelItem(lpObj->Index, n);
			gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);

			removed += 1;

			gLog.Output(LOG_BANK_JEWEL,
				"[BANK][XOÁ_ITEM][THÀNH_CÔNG] Acc=%s Name=%s | Slot=%d | Xoá 1 viên | Tổng đã xoá=%d/%d",
				lpObj->Account, lpObj->Name, n, removed, want);
		}
		else
		{
			// ===== ITEM STACK =====
			int currentStack = (int)pItem->m_Durability;
			int canTake = want - removed;
			int take = (canTake < currentStack) ? canTake : currentStack;

			if (take < currentStack)
			{
				pItem->m_Durability = (float)(currentStack - take);
				gItemManager.GCItemDurSend(lpObj->Index, n, (BYTE)pItem->m_Durability, 0);

				gLog.Output(LOG_BANK_JEWEL,
					"[BANK][XOÁ_STACK][GIẢM_STACK] Acc=%s Name=%s | Slot=%d | Lấy=%d | Còn=%d",
					lpObj->Account, lpObj->Name, n, take, (int)pItem->m_Durability);
			}
			else
			{
				gItemManager.InventoryDelItem(lpObj->Index, n);
				gItemManager.GCItemDeleteSend(lpObj->Index, n, 1);

				gLog.Output(LOG_BANK_JEWEL,
					"[BANK][XOÁ_STACK][XOÁ_SLOT] Acc=%s Name=%s | Slot=%d | Lấy hết=%d",
					lpObj->Account, lpObj->Name, n, take);
			}

			removed += take;

			gLog.Output(LOG_BANK_JEWEL,
				"[BANK][XOÁ_STACK][CẬP_NHẬT] Tổng đã xoá=%d/%d",
				removed, want);
		}

		// ===== UNLOCK SERIAL (BẮT BUỘC) =====
		if (needLock)
		{
			gItemSerialLock.Unlock(serial);
		}
	}

	// ================= KẾT THÚC =================
	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][XOÁ_ITEM][KẾT_THÚC] Acc=%s Name=%s | Yêu cầu=%d | Thực tế xoá=%d",
		lpObj->Account, lpObj->Name, want, removed);

	return removed;
}


#if (SENDJEWELALL)
void BCustomItemBank::JewelBankRecv(PSBMSG_JEWELBANK_RECV1* lpMsg, int aIndex)
{
	if (aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
		return;

	LPOBJ lpObj = &gObj[aIndex];
	int Slot = lpMsg->slot;

	// =========================================================
	// 0. KIỂM TRA DUP SERIAL TRONG INVENTORY
	// =========================================================
	if (Bank_HasDuplicateSerialInInventory(lpObj, "ShiftDeposit"))
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Inventory bat thuong (trung serial).");
		gLog.Output(LOG_BANK_JEWEL, "[NGAN_HANG][SHIFT][CHAN] Acc=%s Name=%s | LyDo=TrungSerialTrongInventory", lpObj->Account, lpObj->Name);
		return;
	}

	// =========================================================
	// 1. KIỂM TRA TRẠNG THÁI NGƯỜI CHƠI
	// =========================================================
	if (lpObj->Interface.use != 0 ||
		lpObj->ChaosLock != 0 ||
		INVENTORY_FULL_RANGE(Slot) == 0 ||
		!lpObj->Inventory[Slot].IsItem() ||
		lpObj->Transaction == 1 ||
		lpObj->PShopOpen != 0)
	{
		return;
	}

	if (DenyWhenInvLocked(aIndex, "ITEMBANK-ShiftDeposit"))
		return;

	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
		return;
	}*/

	// =========================================================
	// 2. CHẶN TRÙNG GIAO DỊCH (PENDING RÚT)
	// =========================================================
	if (BankPending_Exists(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][SHIFT][CHAN] Acc=%s Name=%s | LyDo=DangChoRut",
			lpObj->Account, lpObj->Name);
		return;
	}

	// =========================================================
	// 3. HARD LOCK + EARLY SPAM BLOCK (FINAL PATCH)
	//    - Chặn từ ĐẦU trước khi xoá item / cộng bank
	//    - Atomic BeginBankTransaction (chống race)
	// =========================================================
	BankTxGuard tx(this, aIndex, "SHIFT", 1000);
	if (!tx.IsOK())
	{
		return;
	}

	// =========================================================
	// 4. DELAY GIAO DỊCH CHUNG
	DWORD now = GetTickCount();

	// =========================================================
	if (now - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		return;
	}

	// =========================================================
	// 5. XÁC ĐỊNH ITEM & SLOT BANK
	// =========================================================
	const int dropIdx = lpObj->Inventory[Slot].m_Index;
	const int dropLvl = lpObj->Inventory[Slot].m_Level;

	int bankSlot = this->CheckInfoListItemBank2(dropIdx, dropLvl);
	if (bankSlot == -1)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
			this->GetMessage(1),
			gItemLevel.GetItemName(dropIdx, dropLvl));

		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][SHIFT][HUY] Acc=%s Name=%s | LyDo=ItemKhongThuocBank | Item=%s",
			lpObj->Account, lpObj->Name,
			gItemLevel.GetItemName(dropIdx, dropLvl));
		return;
	}

	const DATA_LIST_ITEMBANK& cfg = this->mListItemBank[bankSlot];

	int delIndex = -1, delLevel = -1, multiplier = 1;

	if (dropIdx == cfg.ItemIndex && dropLvl == cfg.ItemLevel) { delIndex = cfg.ItemIndex; delLevel = cfg.ItemLevel; multiplier = 1; }
	else if (dropIdx == cfg.Cum10Index && dropLvl == cfg.Cum10Level) { delIndex = cfg.Cum10Index; delLevel = cfg.Cum10Level; multiplier = 10; }
	else if (dropIdx == cfg.Cum20Index && dropLvl == cfg.Cum20Level) { delIndex = cfg.Cum20Index; delLevel = cfg.Cum20Level; multiplier = 20; }
	else if (dropIdx == cfg.Cum30Index && dropLvl == cfg.Cum30Level) { delIndex = cfg.Cum30Index; delLevel = cfg.Cum30Level; multiplier = 30; }
	else
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][SHIFT][HUY] Acc=%s Name=%s | LyDo=MapKhongKhopConfig | Item=%d:%d",
			lpObj->Account, lpObj->Name, dropIdx, dropLvl);
		return;
	}

	int creditIndex = (lpObj->BankJewelData[bankSlot].ItemIndex != -1)
		? lpObj->BankJewelData[bankSlot].ItemIndex : cfg.ItemIndex;
	int creditLevel = (lpObj->BankJewelData[bankSlot].ItemLevel != -1)
		? lpObj->BankJewelData[bankSlot].ItemLevel : cfg.ItemLevel;

	// =========================================================
	// 6. BẮT ĐẦU TRANSACTION
	// =========================================================

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][SHIFT][BAT_DAU] Acc=%s Name=%s | SlotInv=%d | Item=%s | HeSo=%d",
		lpObj->Account, lpObj->Name, Slot,
		gItemLevel.GetItemName(dropIdx, dropLvl), multiplier);

	// =========================================================
	// 7. TÍNH SỐ LƯỢNG & XÓA INVENTORY
	// =========================================================
	int haveCount = GetInventoryItemCountBank(lpObj, delIndex, delLevel);
	if (haveCount <= 0)
	{
		return;
	}

	int removed = DeleteInventoryItemCountBankEx(lpObj, delIndex, delLevel, haveCount);
	if (removed <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][SHIFT][LOI] Acc=%s Name=%s | KhongXoaDuocItemTrongInventory",
			lpObj->Account, lpObj->Name);
		return;
	}

	int units = removed * multiplier;

	// =========================================================
	// 8. CỘNG BANK – CÓ ROLLBACK NẾU FAIL
	// =========================================================
	if (!BCustomItemBank::CongTruBank(aIndex, creditIndex, creditLevel, units))
	{
		// rollback inventory
		for (int i = 0; i < removed; i++)
		{
			GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y,
				delIndex, delLevel,
				0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
		}
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][SHIFT][ROLLBACK] Acc=%s Name=%s | ThemBankThatBai, da tra lai item",
			lpObj->Account, lpObj->Name);
		return;
	}

	// =========================================================
	// 9. SAVE SQL & HOÀN TẤT
	// =========================================================
	this->GSSendDSSaveDataUser(aIndex, 2002);
	lpObj->LastTransactionTick = GetTickCount();

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][SHIFT][THANH_CONG] Acc=%s Name=%s | +%d %s",
		lpObj->Account, lpObj->Name,
		units,
		gItemLevel.GetItemName(creditIndex, creditLevel));


	this->UserSendClientInfo(aIndex);
}

#endif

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

//void BCustomItemBank::DSSetInfoUserBankItem(GSSENDDS_COUNT_ITEMBANK* lpMsg)
//{
//	int aIndex = lpMsg->aIndex;
//
//	if (!this->Enable ||
//		!gObjIsConnected(aIndex) ||
//		gObj[aIndex].CloseType != -1 ||
//		gObj[aIndex].Type != OBJECT_USER ||
//		gObj[aIndex].IsBot >= 1 ||
//		gObj[aIndex].m_OfflineMode != 0)
//	{
//		return;
//	}
//
//	LPOBJ lpObj = &gObj[aIndex];
//
//	// =========================================================
//	// BƯỚC 1: RESET CACHE
//	// =========================================================
//	for (int i = 0; i < 100; i++)
//	{
//		lpObj->BankJewelData[i].ItemIndex = -1;
//		lpObj->BankJewelData[i].ItemLevel = -1;
//		lpObj->BankJewelData[i].ItemCount = 0;
//		lpObj->BankJewelData[i].AutoPick = 0;
//	}
//
//	// =========================================================
//	// BƯỚC 2: KHỞI TẠO SLOT THEO CONFIG (TRÁNH SLOT RỖNG)
//	// =========================================================
//	for (int s = 0; s < (int)this->mListItemBank.size() && s < 100; s++)
//	{
//		if (this->mListItemBank[s].Active == 0)
//			continue;
//
//		lpObj->BankJewelData[s].ItemIndex = this->mListItemBank[s].ItemIndex;
//		lpObj->BankJewelData[s].ItemLevel = this->mListItemBank[s].ItemLevel;
//		lpObj->BankJewelData[s].ItemCount = 0;
//		lpObj->BankJewelData[s].AutoPick = 0;
//	}
//
//	// =========================================================
//	// BƯỚC 3: NẠP DỮ LIỆU TỪ SQL
//	// =========================================================
//	int maxItems = min(lpMsg->Count, 100);
//	int validCount = 0;
//
//	for (int n = 0; n < maxItems; n++)
//	{
//		USER_BANK_DATA* lpInfo =
//			(USER_BANK_DATA*)(((BYTE*)lpMsg) +
//				sizeof(GSSENDDS_COUNT_ITEMBANK) +
//				sizeof(USER_BANK_DATA) * n);
//
//		if (!lpInfo)
//			continue;
//
//		int bankSlot = this->CheckInfoListItemBank(lpInfo->ItemIndex, lpInfo->ItemLevel);
//		if (bankSlot == -1)
//		{
//			gLog.Output(LOG_BANK_JEWEL,
//				"[NGAN_HANG][BO_QUA_SQL] Acc=%s Name=%s Item=%d:%d (khong co trong config)",
//				lpObj->Account, lpObj->Name,
//				lpInfo->ItemIndex, lpInfo->ItemLevel);
//			continue;
//		}
//
//		lpObj->BankJewelData[bankSlot].ItemIndex = lpInfo->ItemIndex;
//		lpObj->BankJewelData[bankSlot].ItemLevel = lpInfo->ItemLevel;
//		lpObj->BankJewelData[bankSlot].ItemCount = (lpInfo->ItemCount >= 0 ? lpInfo->ItemCount : 0);
//		lpObj->BankJewelData[bankSlot].AutoPick = lpInfo->AutoPick;
//
//		validCount++;
//
//		gLog.Output(LOG_BANK_JEWEL,
//			"[NGAN_HANG][NAP_SQL] Acc=%s Name=%s Slot=%d Item=%s SoLuong=%d",
//			lpObj->Account, lpObj->Name, bankSlot,
//			gItemLevel.GetItemName(lpInfo->ItemIndex, lpInfo->ItemLevel),
//			lpObj->BankJewelData[bankSlot].ItemCount);
//	}
//
//	// =========================================================
//	// BƯỚC 4: XỬ LÝ RÚT ĐANG CHỜ (2-PHASE COMMIT)
//	// =========================================================
//	std::map<int, BANK_PENDING_WD>::iterator itWD = g_BankPendingWD.find(aIndex);
//	if (itWD != g_BankPendingWD.end())
//	{
//		BANK_PENDING_WD& wd = itWD->second;
//
//		DWORD delta = GetTickCount() - wd.Tick;
//
//		if (delta > 10000)
//		{
//			gLog.Output(LOG_BANK_JEWEL,
//				"[NGAN_HANG][RUT_CHO_DB][HUY_TIMEOUT] TaiKhoan=%s NhanVat=%s | Slot=%d | Qua 10 giay khong thay DB xac nhan -> huy",
//				lpObj->Account, lpObj->Name, wd.BankSlot);
//
//			BankPending_Clear(aIndex);
//		}
//		else
//		{
//			int slot = wd.BankSlot;
//			int dbRemain = -1;
//
//			if (slot >= 0 && slot < 100 &&
//				lpObj->BankJewelData[slot].ItemIndex != -1)
//			{
//				dbRemain = lpObj->BankJewelData[slot].ItemCount;
//			}
//
//			if (dbRemain == wd.ExpectRemain)
//			{
//				// ================= OK =================
//				gLog.Output(LOG_BANK_JEWEL,
//					"[NGAN_HANG][RUT_OK] Acc=%s Name=%s TaoItem=%s SoLuong=%d ConLai=%d",
//					lpObj->Account, lpObj->Name,
//					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
//					wd.CreateCount, dbRemain);
//
//				for (int i = 0; i < wd.CreateCount; i++)
//				{
//					GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y,
//						wd.MakeItemIndex, wd.MakeItemLevel,
//						0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
//				}
//
//				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
//					this->GetMessage(5), wd.CreateCount,
//					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel));
//
//				BankPending_Clear(aIndex);
//			}
//			else
//			{
//				// ================= FAIL =================
//				gLog.Output(LOG_BANK_JEWEL,
//					"[NGAN_HANG][HUY_RUT] Acc=%s Name=%s LyDo=SQL_KhongKhop DuKien=%d SQL=%d",
//					lpObj->Account, lpObj->Name,
//					wd.ExpectRemain, dbRemain);
//
//				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
//					this->GetMessage(8));
//
//				BankPending_Clear(aIndex);
//			}
//		}
//	}
//
//#if (CUSTOM_BCHOTROI)
//	gBCustomChoTroi.GDReqItemStatus(aIndex);
//#endif
//
//	gTransaction[aIndex].WithdrawAll = false;
//
//	this->EndBankTransaction(aIndex);
//	this->UserSendClientInfo(aIndex);
//
//	/*gLog.Output(LOG_BANK_JEWEL,
//		"[NGAN_HANG][HOAN_TAT] Acc=%s Name=%s NapSQL=%d dong",
//		lpObj->Account, lpObj->Name, validCount);*/
//}

void BCustomItemBank::DSSetInfoUserBankItem(GSSENDDS_COUNT_ITEMBANK* lpMsg) // Nhận dữ liệu từ DS và lưu vào cache
{
	int aIndex = lpMsg->aIndex;

	if (!this->Enable || !gObjIsConnected(aIndex) || gObj[aIndex].CloseType != -1 || gObj[aIndex].Type != OBJECT_USER ||
		gObj[aIndex].IsBot >= 1 || (gObj[aIndex].m_OfflineMode != 0 && gObj[aIndex].IsSystemAction == 0))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	int maxItems = min(lpMsg->Count, 100);
	int validCount = 0;

	// ===== Reset cache 100 ô =====
	for (int i = 0; i < 100; i++)
	{
		lpObj->BankJewelData[i].ItemIndex = -1;
		lpObj->BankJewelData[i].ItemLevel = -1;
		lpObj->BankJewelData[i].ItemCount = 0;
		lpObj->BankJewelData[i].AutoPick = 0;
	}

	// ===== init theo config list (slot cố định) =====
	for (int s = 0; s < (int)this->mListItemBank.size() && s < 100; s++)
	{
		if (this->mListItemBank[s].Active == 0) continue;

		lpObj->BankJewelData[s].ItemIndex = this->mListItemBank[s].ItemIndex;
		lpObj->BankJewelData[s].ItemLevel = this->mListItemBank[s].ItemLevel;
		lpObj->BankJewelData[s].ItemCount = 0;
		lpObj->BankJewelData[s].AutoPick = 0; // default OFF, client bật/tắt
	}

	// ===== load data DS trả về =====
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
			continue;
		}

		lpObj->BankJewelData[bankSlot].ItemIndex = lpInfo->ItemIndex;
		lpObj->BankJewelData[bankSlot].ItemLevel = lpInfo->ItemLevel;
		lpObj->BankJewelData[bankSlot].ItemCount = (lpInfo->ItemCount >= 0 ? lpInfo->ItemCount : 0);
		lpObj->BankJewelData[bankSlot].AutoPick = lpInfo->AutoPick;

		validCount++;
	}

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][NAP_SQL] TaiKhoan=%s NhanVat=%s | DS tra ve %d dong hop le (Count=%d)",
		lpObj->Account, lpObj->Name, validCount, lpMsg->Count);

	// ===================== FINALIZE PENDING WITHDRAW =====================
	//std::map<int, BANK_PENDING_WD>::iterator itWD = g_BankPendingWD.find(aIndex);
	//if (itWD != g_BankPendingWD.end())
	//{
	//	BANK_PENDING_WD& wd = itWD->second;

	//	// timeout pending (ví dụ 10s)
	//	if ((GetTickCount() - wd.Tick) > 10000)
	//	{
	//		gLog.Output(LOG_BANK_JEWEL,
	//			"[NGAN_HANG][RUT_CHO_DB][HUY_TIMEOUT] TaiKhoan=%s NhanVat=%s | Slot=%d | Qua 10 giay khong thay DB xac nhan -> huy",
	//			lpObj->Account, lpObj->Name, wd.BankSlot);

	//		BankPending_Clear(aIndex);
	//	}
	//	else
	//	{
	//		int slot = wd.BankSlot;
	//		int dbRemain = -1;

	//		if (slot >= 0 && slot < 100 && lpObj->BankJewelData[slot].ItemIndex != -1)
	//		{
	//			dbRemain = lpObj->BankJewelData[slot].ItemCount;
	//		}

	//		// ===== DB đã trừ đúng như mong đợi? =====
	//		if (dbRemain == wd.ExpectRemain)
	//		{
	//			// ===== TÍNH SỐ "ĐƠN VỊ" SẼ HOÀN LẠI NẾU TÚI KHÔNG ĐỦ CHỖ =====
	//			// - Nếu tạo 20 viên lẻ: CreateCount=20 -> mỗi item = 1 đơn vị
	//			// - Nếu rút 10/20/30 mà có "cục": CreateCount=1 nhưng SoLuong=10/20/30 -> mỗi item = 10/20/30 đơn vị
	//			int unitsPerItem = 1;
	//			if ((wd.SoLuong == 10 || wd.SoLuong == 20 || wd.SoLuong == 30) && wd.CreateCount == 1)
	//			{
	//				unitsPerItem = wd.SoLuong;
	//			}

	//			// ===== KIỂM TRA SỨC CHỨA TÚI TRƯỚC KHI TẠO =====
	//			int canCreate = gItemManager.GetInventoryItemSpace(lpObj, wd.MakeItemIndex);
	//			if (canCreate < wd.CreateCount)
	//			{
	//				// Không đủ chỗ -> KHÔNG TẠO ITEM, HOÀN BANK + LƯU LẠI SQL
	//				int needBack = (wd.CreateCount * unitsPerItem);

	//				// cộng lại vào bank cache (đúng slot đang rút)
	//				if (slot >= 0 && slot < 100 && lpObj->BankJewelData[slot].ItemIndex != -1)
	//				{
	//					lpObj->BankJewelData[slot].ItemCount += needBack;

	//					gLog.Output(LOG_BANK_JEWEL,
	//						"[NGAN_HANG][RUT_OK_NHUNG_TUI_FULL] TaiKhoan=%s NhanVat=%s | Khong du cho trong tui (Can=%d, Duoc=%d) -> Hoan lai bank +%d | BankMoi=%d | ItemTao=%s (%d:%d)",
	//						lpObj->Account, lpObj->Name,
	//						wd.CreateCount, canCreate,
	//						needBack,
	//						lpObj->BankJewelData[slot].ItemCount,
	//						gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
	//						wd.MakeItemIndex, wd.MakeItemLevel);
	//				}
	//				else
	//				{
	//					gLog.Output(LOG_BANK_JEWEL,
	//						"[NGAN_HANG][RUT_OK_NHUNG_TUI_FULL] TaiKhoan=%s NhanVat=%s | Slot bank khong hop le -> khong the hoan bank | Slot=%d",
	//						lpObj->Account, lpObj->Name, slot);
	//				}

	//				// ép lưu lại để DB khớp (tránh mất đồ)
	//				this->GSSendDSSaveDataUser(aIndex, 1010);

	//				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
	//					this->GetMessage(9));

	//				BankPending_Clear(aIndex);
	//			}
	//			else
	//			{
	//				// OK: DB đã trừ count -> giờ mới tạo item
	//				gLog.Output(LOG_BANK_JEWEL,
	//					"[NGAN_HANG][RUT_OK] TaiKhoan=%s NhanVat=%s | DB da xac nhan tru bank | Slot=%d | Se tao=%d | BankCon=%d | ItemTao= %s (%d:%d)",
	//					lpObj->Account, lpObj->Name,
	//					slot, wd.CreateCount, dbRemain,
	//					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
	//					wd.MakeItemIndex, wd.MakeItemLevel);

	//				//for (int i = 0; i < wd.CreateCount; i++)
	//				//{
	//				//	// Giữ logic cũ: gọi GDCreateItemSend như bạn đang dùng
	//				//	GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y,
	//				//		wd.MakeItemIndex, wd.MakeItemLevel,
	//				//		0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);

	//				//	gLog.Output(LOG_BANK_JEWEL,
	//				//		"[NGAN_HANG][TAO_ITEM] TaiKhoan=%s NhanVat=%s | Lan=%d/%d | Item=%s (%d:%d)",
	//				//		lpObj->Account, lpObj->Name, i + 1, wd.CreateCount,
	//				//		gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
	//				//		wd.MakeItemIndex, wd.MakeItemLevel);
	//				//}

	//				// reset đếm tạo thành công
	//				g_BankPendingCreatedOK[aIndex] = 0;

	//				for (int i = 0; i < wd.CreateCount; i++)
	//				{
	//					// BẮT BUỘC: 0xEB để DS trả về nhánh InventoryInsertItem
	//					GDCreateItemSend(aIndex, 0xEB, lpObj->X, lpObj->Y,
	//						wd.MakeItemIndex, wd.MakeItemLevel,
	//						0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);

	//					gLog.Output(LOG_BANK_JEWEL,
	//						"[NGAN_HANG][GUI_TAO_ITEM] TaiKhoan=%s NhanVat=%s | Lan=%d/%d | Gui len DS de tao vao TUI | Item=%s (%d:%d)",
	//						lpObj->Account, lpObj->Name,
	//						i + 1, wd.CreateCount,
	//						gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
	//						wd.MakeItemIndex, wd.MakeItemLevel);
	//				}


	//				// notice giống logic cũ
	//				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
	//					this->GetMessage(5), wd.CreateCount,
	//					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel));

	//				//BankPending_Clear(aIndex);
	//			}
	//		}
	//		else
	//		{
	//			// MISMATCH: DB chưa trừ -> HỦY, KHÔNG CREATE => chặn dupe
	//			gLog.Output(LOG_HACK,
	//				"[NGAN_HANG][CANH_BAO] TaiKhoan=%s NhanVat=%s | Rút bị lệch dữ liệu | Slot=%d | BankCon=%d | DBTraVe=%d | KHONG tao item",
	//				lpObj->Account, lpObj->Name,
	//				slot, wd.ExpectRemain, dbRemain);

	//			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
	//				this->GetMessage(8));

	//			BankPending_Clear(aIndex);
	//		}
	//	}
	//}
	//// =====================================================================

	BANK_PENDING_WD wd;
	if (BankPending_Get(aIndex, wd))
	{
		if ((GetTickCount() - wd.Tick) > 10000)
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][RUT_CHO_DB][HUY_TIMEOUT] TaiKhoan=%s NhanVat=%s | Slot=%d | Qua 10 giay khong thay DB xac nhan -> huy",
				lpObj->Account, lpObj->Name, wd.BankSlot);

			BankPending_Clear(aIndex);
		}
		else
		{
			int slot = wd.BankSlot;
			int dbRemain = -1;

			if (slot >= 0 && slot < 100 && lpObj->BankJewelData[slot].ItemIndex != -1)
			{
				dbRemain = lpObj->BankJewelData[slot].ItemCount;
			}

			if (dbRemain == wd.ExpectRemain)
			{
				// OK -> tạo item như bạn đang làm
				g_csBankPending.lock();
				g_BankPendingCreatedOK[aIndex] = 0;
				g_csBankPending.unlock();
				// OK: DB đã trừ count -> giờ mới tạo item
				gLog.Output(LOG_BANK_JEWEL,
					"[NGAN_HANG][RUT_OK] TaiKhoan=%s NhanVat=%s | DB da xac nhan tru bank | Slot=%d | Se tao=%d | BankCon=%d | ItemTao= %s (%d:%d)",
					lpObj->Account, lpObj->Name,
					slot, wd.CreateCount, dbRemain,
					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
					wd.MakeItemIndex, wd.MakeItemLevel);

				for (int i = 0; i < wd.CreateCount; i++)
				{
					GDCreateItemSend(aIndex, 0xEB, lpObj->X, lpObj->Y,
						wd.MakeItemIndex, wd.MakeItemLevel,
						0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
					gLog.Output(LOG_BANK_JEWEL,
						"[NGAN_HANG][TAO_ITEM] TaiKhoan=%s NhanVat=%s | Lan=%d/%d | Item=%s (%d:%d)",
						lpObj->Account, lpObj->Name, i + 1, wd.CreateCount,
						gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
						wd.MakeItemIndex, wd.MakeItemLevel);
				}

				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
					this->GetMessage(5), wd.CreateCount,
					gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel));

				// KHÔNG clear pending ở đây nữa, chờ OnCreateItemResult báo đủ createCount để clear
				// (nếu bạn clear ở đây sẽ mất tracking và không rollback được khi inv full)
			}
			else
			{
				gLog.Output(LOG_HACK,
					"[NGAN_HANG][CANH_BAO] TaiKhoan=%s NhanVat=%s | Rút bị lệch dữ liệu | Slot=%d | BankCon=%d | DBTraVe=%d | KHONG tao item",
					lpObj->Account, lpObj->Name,
					slot, wd.ExpectRemain, dbRemain);

				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
					this->GetMessage(8));

				BankPending_Clear(aIndex);
			}
		}
	}
	// =====================================================================

#if (CUSTOM_BCHOTROI)
	gBCustomChoTroi.GDReqItemStatus(aIndex);
#endif

	gTransaction[aIndex].WithdrawAll = false;

	this->EndBankTransaction(aIndex);
	this->UserSendClientInfo(aIndex);

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][KET_THUC] TaiKhoan=%s NhanVat=%s | Nap cache xong | HopLe=%d",
		lpObj->Account, lpObj->Name, validCount);
}

void BCustomItemBank::GSSendDSSaveDataUser(int aIndex, int Type)
{
	if (aIndex < OBJECT_START_USER || aIndex >= MAX_OBJECT)
		return;

	LPOBJ lpObj = &gObj[aIndex];

	// ❌ BOT / NPC / FAKE OBJECT → KHÔNG SAVE BANK
	if (lpObj->IsBot == 6 || lpObj->Type != OBJECT_USER)
	{
		LogAdd(LOG_BLUE,
			"[NGAN_HANG][SAVE_SQL][SKIP] BOT or non-user aIndex=%d",
			aIndex);
		return;
	}

	if (!gObjIsConnected(aIndex))
		return;

	if (lpObj->BankJewelData == NULL)
	{
		LogAdd(LOG_RED,
			"[NGAN_HANG][SAVE_SQL][BLOCK] Acc=%s BankJewelData=NULL",
			lpObj->Account);
		return;
	}

	LOG_BANK_ACTION(lpObj, "Gui du lieu ngan hang len DataServer de luu");

	BYTE send[4096];
	GSSENDDS_COUNT_ITEMBANK pMsg;
	pMsg.header.set(0xD9, 0x19, 0);

	int size = sizeof(pMsg);
	pMsg.aIndex = aIndex;
	memcpy(pMsg.AccountID, lpObj->Account, sizeof(pMsg.AccountID));
	pMsg.Count = 0;

	for (int i = 0; i < 100; i++)
	{
		if (lpObj->BankJewelData == NULL)
			break;

		if (lpObj->BankJewelData[i].ItemIndex == -1)
			continue;

		USER_BANK_DATA info;
		info.ItemIndex = lpObj->BankJewelData[i].ItemIndex;
		info.ItemLevel = lpObj->BankJewelData[i].ItemLevel;
		info.ItemCount = lpObj->BankJewelData[i].ItemCount;
		info.AutoPick = lpObj->BankJewelData[i].AutoPick;

		if ((size + (int)sizeof(info)) > (int)sizeof(send))
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][SAVE_SQL][CHAN] Packet day, stop. Acc=%s Name=%s Count=%d",
				lpObj->Account, lpObj->Name, pMsg.Count);
			break;
		}

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;

		LOG_BANK_DATA(lpObj,
			"Luu SQL: %s | SoLuong=%d",
			gItemLevel.GetItemName(info.ItemIndex, info.ItemLevel),
			info.ItemCount);
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	gDataServerConnection.DataSend(send, size);

	LOG_BANK_ACTION(lpObj, "Da gui xong du lieu ngan hang len DataServer");
}


//void BCustomItemBank::UserSendClientInfo(int aIndex)
//{
//	LPOBJ lpObj = &gObj[aIndex];
//
//	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1)
//	{
//		return;
//	}
//
//	BYTE send[4096];
//	PMSG_NEW_HEALTH_BAR_SEND pMsg;
//	memset(&pMsg, 0, sizeof(pMsg));
//
//	pMsg.header.set(0xFA, 0x19, 0);
//	int size = sizeof(pMsg);
//	pMsg.count = 0;
//
//	USER_BANK_DATA info;
//	int countValidItems = 0;
//
//	for (int n = 0; n < 100; n++)
//	{
//		if (lpObj->BankJewelData[n].ItemIndex == -1)
//			continue;
//
//		if (this->CheckInfoListItemBank(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel) == -1)
//			continue;
//
//		info.ItemIndex = lpObj->BankJewelData[n].ItemIndex;
//		info.ItemLevel = lpObj->BankJewelData[n].ItemLevel;
//		info.ItemCount = lpObj->BankJewelData[n].ItemCount;
//		info.AutoPick = lpObj->BankJewelData[n].AutoPick;
//
//		if ((size + (int)sizeof(info)) > (int)sizeof(send)) break;
//
//		memcpy(&send[size], &info, sizeof(info));
//		size += sizeof(info);
//		pMsg.count++;
//		countValidItems++;
//	}
//
//	if (countValidItems == 0)
//	{
//		return;
//	}
//
//	pMsg.header.size[0] = SET_NUMBERHB(size);
//	pMsg.header.size[1] = SET_NUMBERLB(size);
//	memcpy(send, &pMsg, sizeof(pMsg));
//
//	DataSend(aIndex, send, size);
//}

void BCustomItemBank::UserSendClientInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1)
		return;

	BYTE send[4096];
	PMSG_NEW_HEALTH_BAR_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));

	pMsg.header.set(0xFA, 0x19, 0);
	int size = sizeof(pMsg);
	pMsg.count = 0;

	USER_BANK_DATA info;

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

		if ((size + (int)sizeof(info)) > (int)sizeof(send))
			break;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}

//char* BCustomItemBank::GetMessage(int index) // OK
//{
//	std::map<int, MESSAGE_INFO_ITEMBANK>::iterator it = this->m_MessageInfoBP.find(index);
//
//	if (it == this->m_MessageInfoBP.end())
//	{
//		static char Error[256];
//		wsprintf(Error, "Could not find message %d!", index);
//		return Error;
//	}
//	else
//	{
//		return it->second.Message;
//	}
//}

char* BCustomItemBank::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_ITEMBANK>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
	{
		// IMPORTANT: không được return buffer local
		static char sError[256];
#if defined(_MSC_VER)
		_snprintf_s(sError, sizeof(sError), _TRUNCATE, "Could not find message %d!", index);
#else
		_snprintf(sError, sizeof(sError) - 1, "Could not find message %d!", index);
		sError[sizeof(sError) - 1] = 0;
#endif
		return sError;
	}

	return it->second.Message;
}

bool BCustomItemBank::CheckItemBankAutoPick(int aIndex, int ItemIndex, int ItemLevel)
{
	if (!this->Enable || aIndex < 0 || aIndex >= MAX_OBJECT || !gObjIsConnected(aIndex))
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1 || (lpObj->m_OfflineMode != 0 && lpObj->IsSystemAction == 0))
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2255));
		return false;
	}

	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		return false;
	}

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
		//LogAdd(LOG_RED, "[RS] 11111d11");
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->CloseType != -1 || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1 || (lpObj->m_OfflineMode != 0 && lpObj->IsSystemAction == 0))
	{
		//LogAdd(LOG_RED, "[RS] 222222222");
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

	//// ===== FINAL HARD LOCK (no overlap + early spam) =====
	//BankTxGuard tx(this, aIndex, "RUT", 800);
	//if (!tx.IsOK())
	//{
	//	return false;
	//}
	// 
	// chống spam packet ngay trong callback (SafeTransaction đã khóa rồi)
	if (!Bank_EarlySpamBlock(aIndex, 200, "RUT", lpObj))
	{
		return false;
	}


	//if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	//{
	//	LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
	//	gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
	//	return false;
	//}
	// ================== KIỂM TRA DUP SERIAL ==================
	if (Bank_HasDuplicateSerialInInventory(lpObj, "Withdraw"))
	{
		gLog.Output(LOG_HACK,
			"[BANK][RÚT][CHẶN] Acc=%s Name=%s | Phát hiện trùng serial trong túi",
			lpObj->Account, lpObj->Name);
		return false;
	}

	int ItemIndex = lpObj->BankJewelData[n].ItemIndex;
	int ItemLevel = lpObj->BankJewelData[n].ItemLevel;

	// ================== LOG YÊU CẦU ==================
	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT][YÊU_CẦU] Acc=%s Name=%s | Slot=%d | Item= %s (%d:%d) | Số lượng yêu cầu=%d | Bank hiện có=%d | ΔT=%u",
		lpObj->Account, lpObj->Name,
		n, gItemLevel.GetItemName(ItemIndex, ItemLevel),
		lpObj->BankJewelData[n].ItemIndex,
		lpObj->BankJewelData[n].ItemLevel,
		SoLuong,
		lpObj->BankJewelData[n].ItemCount,
		GetTickCount() - lpObj->LastTransactionTick);



	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT][HUỶ] Item không tồn tại trong cấu hình ngân hàng");
		return false;
	}

	// ================== CHỐNG SPAM ==================
	DWORD now = GetTickCount();
	if (now - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT][HUỶ] Acc=%s Name=%s | Thao tác quá nhanh",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== XÁC ĐỊNH ITEM TẠO RA ==================
	int SubtractCount = SoLuong;
	int MakeItemIndex = ItemIndex;
	int MakeItemLevel = ItemLevel;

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

	// ================== KIỂM TRA SỐ LƯỢNG ==================
	if (lpObj->BankJewelData[n].ItemCount < SubtractCount)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT][HUỶ] Acc=%s Name=%s | Bank không đủ | Có=%d Cần=%d",
			lpObj->Account, lpObj->Name,
			lpObj->BankJewelData[n].ItemCount, SubtractCount);
		return false;
	}

	// ================== KIỂM TRA CHỖ TRỐNG TÚI ==================
	if (gItemManager.GetInventoryItemSpace(lpObj, MakeItemIndex) < 1)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(6));
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT][HUỶ] Acc=%s Name=%s | Túi đồ không còn chỗ trống",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== KHÔNG CHO RÚT KHI ĐANG PENDING ==================
	if (BankPending_Exists(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT][CHẶN] Acc=%s Name=%s | Đang có giao dịch rút chờ xác nhận",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== TRỪ BANK (CHƯA TẠO ITEM) ==================
	lpObj->BankJewelData[n].ItemCount -= SubtractCount;
	if (lpObj->BankJewelData[n].ItemCount < 0)
		lpObj->BankJewelData[n].ItemCount = 0;

	int remain = lpObj->BankJewelData[n].ItemCount;

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT][TRỪ_BANK] Acc=%s Name=%s |Item: %s |Trừ=%d | Còn lại=%d",
		lpObj->Account, lpObj->Name, gItemLevel.GetItemName(lpObj->BankJewelData[n].ItemIndex, lpObj->BankJewelData[n].ItemLevel), SubtractCount, remain);

	// ================== LƯU DB ==================
	this->GSSendDSSaveDataUser(aIndex, 1001);

	// ================== ĐẶT PENDING (2-PHASE) ==================
	BANK_PENDING_WD wd;
	memset(&wd, 0, sizeof(wd));
	wd.Active = 1;
	wd.BankSlot = n;
	wd.MakeItemIndex = MakeItemIndex;
	wd.MakeItemLevel = MakeItemLevel;

	// Nếu không có item gộp → tạo từng viên
	if ((SoLuong == 10 && this->mListItemBank[mSlot].Cum10Index == -1) ||
		(SoLuong == 20 && this->mListItemBank[mSlot].Cum20Index == -1) ||
		(SoLuong == 30 && this->mListItemBank[mSlot].Cum30Index == -1))
	{
		wd.CreateCount = SubtractCount;
	}
	else
	{
		wd.CreateCount = 1;
	}

	wd.ExpectRemain = remain;
	wd.Tick = GetTickCount();
	wd.SoLuong = SoLuong;

	//g_BankPendingWD[aIndex] = wd;
	BankPending_Set(aIndex, wd);

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT][CHỜ_XÁC_NHẬN] Acc=%s Name=%s | Sẽ tạo %d item %s (%d:%d) | Bank còn=%d",
		lpObj->Account, lpObj->Name,
		wd.CreateCount, gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
		wd.MakeItemIndex, wd.MakeItemLevel,
		wd.ExpectRemain);

	// ================== KẾT THÚC ==================
	lpObj->LastTransactionTick = GetTickCount();
	this->UserSendClientInfo(aIndex);

	return true;
}


//====================== RÚT ALL =======================
bool BCustomItemBank::ProcessWithdrawAll(int aIndex, int n)
{
	LPOBJ lpObj = &gObj[aIndex];

	// ===== FINAL HARD LOCK (no overlap + early spam) =====
	/*BankTxGuard tx(this, aIndex, "RUTALL", 800);
	if (!tx.IsOK())
	{
		return false;
	}*/

	if (!Bank_EarlySpamBlock(aIndex, 250, "RUTALL", lpObj))
	{
		return false;
	}


	// ================== CHECK BASIC ==================
	if (!gObjIsConnected(aIndex))
		return false;

	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
		return false;
	}*/

	// ================== CHECK DUP SERIAL ==================
	if (Bank_HasDuplicateSerialInInventory(lpObj, "WithdrawAll"))
	{
		gLog.Output(LOG_HACK,
			"[BANK][RÚT_ALL][CHẶN] Acc=%s Name=%s | Trùng serial trong túi đồ",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== CHECK PENDING ==================
	if (BankPending_Exists(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT_ALL][CHẶN] Acc=%s Name=%s | Đang có giao dịch rút chờ xác nhận",
			lpObj->Account, lpObj->Name);
		return false;
	}

	//// ================== CHECK TRANSACTION STATE ==================
	//if (gTransaction[aIndex].BankProcessing ||
	//	gTransaction[aIndex].WithdrawAll ||
	//	gTransaction[aIndex].AutoPickProcessing)
	//{
	//	gLog.Output(LOG_BANK_JEWEL,
	//		"[BANK][RÚT_ALL][CHẶN] Acc=%s Name=%s | Đang có giao dịch khác đang xử lý",
	//		lpObj->Account, lpObj->Name);
	//	return false;
	//}

	int itemIndex = lpObj->BankJewelData[n].ItemIndex;
	int itemLevel = lpObj->BankJewelData[n].ItemLevel;
	int available = lpObj->BankJewelData[n].ItemCount;

	if (itemIndex < 0 || available <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT_ALL][HUỶ] Acc=%s Name=%s | Không có item trong bank",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== ANTI SPAM ==================
	DWORD now = GetTickCount();
	if (now - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT_ALL][HUỶ] Acc=%s Name=%s | Thao tác quá nhanh",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== CHECK CONFIG ==================
	int mSlot = this->CheckInfoListItemBank(itemIndex, itemLevel);
	if (mSlot == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT_ALL][HUỶ] Acc=%s Name=%s | Item không tồn tại trong cấu hình",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== CALC WITHDRAW COUNT ==================
	int maxByInventory = gItemManager.GetInventoryItemSpace(lpObj, itemIndex);
	int maxByConfig = (this->WithdrawAll != -1) ? this->WithdrawAll : maxByInventory;
	int withdrawCount = min(available, min(maxByInventory, maxByConfig));

	if (withdrawCount <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][RÚT_ALL][HUỶ] Acc=%s Name=%s | Túi đồ không đủ chỗ",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== LOG REQUEST ==================
	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT_ALL][YÊU_CẦU] Acc=%s Name=%s | Item= %s (%d:%d) | Bank=%d | Rút=%d",
		lpObj->Account, lpObj->Name, gItemLevel.GetItemName(itemIndex, itemLevel),
		itemIndex, itemLevel,
		available, withdrawCount);

	// ================== SUBTRACT BANK (NO CREATE) ==================
	lpObj->BankJewelData[n].ItemCount -= withdrawCount;
	if (lpObj->BankJewelData[n].ItemCount < 0)
		lpObj->BankJewelData[n].ItemCount = 0;

	int remain = lpObj->BankJewelData[n].ItemCount;

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT_ALL][TRỪ_BANK] Acc=%s Name=%s | Item= %s| Trừ=%d | Còn=%d",
		lpObj->Account, lpObj->Name, gItemLevel.GetItemName(itemIndex, itemLevel),
		withdrawCount, remain);

	// ================== SAVE DB ==================
	this->GSSendDSSaveDataUser(aIndex, 3001);

	// ================== SET PENDING ==================
	BANK_PENDING_WD wd;
	memset(&wd, 0, sizeof(wd));
	wd.Active = 1;
	wd.BankSlot = n;
	wd.MakeItemIndex = itemIndex;
	wd.MakeItemLevel = itemLevel;
	wd.CreateCount = withdrawCount;
	wd.ExpectRemain = remain;
	wd.Tick = GetTickCount();
	wd.SoLuong = -1; // ALL

	//g_BankPendingWD[aIndex] = wd;
	BankPending_Set(aIndex, wd);

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][RÚT_ALL][CHỜ_XÁC_NHẬN] Acc=%s Name=%s | Sẽ tạo=%d Item=%s | Bank còn=%d",
		lpObj->Account, lpObj->Name,
		wd.CreateCount, gItemLevel.GetItemName(itemIndex, itemLevel), wd.ExpectRemain);

	// ================== FINAL ==================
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

	// ================== BASIC ==================
	if (!gObjIsConnected(aIndex))
		return false;

	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
		return false;
	}*/

	int itemIndex = lpObj->BankJewelData[n].ItemIndex;
	int itemLevel = lpObj->BankJewelData[n].ItemLevel;


	// ================== DUP SERIAL CHECK ==================
	if (Bank_HasDuplicateSerialInInventory(lpObj, "DepositAll"))
	{
		gLog.Output(LOG_HACK,
			"[BANK][GỬI_ALL][CHẶN] Acc=%s Name=%s | Trùng serial trong túi đồ",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== LOCK CHECK ==================
	if (DenyWhenInvLocked(aIndex, "ITEMBANK-DepositAll"))
		return false;

	// ================== TRANSACTION STATE ==================
	if (BankPending_Exists(aIndex) ||
		gTransaction[aIndex].BankProcessing ||
		gTransaction[aIndex].WithdrawAll ||
		gTransaction[aIndex].AutoPickProcessing)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][GỬI_ALL][CHẶN] Acc=%s Name=%s | Đang có giao dịch khác",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== ANTI SPAM ==================
	DWORD now = GetTickCount();
	if (now - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][GỬI_ALL][HUỶ] Acc=%s Name=%s | Thao tác quá nhanh",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== CHECK CONFIG ==================
	int mSlot = this->CheckInfoListItemBank(itemIndex, itemLevel);
	if (mSlot == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][GỬI_ALL][HUỶ] Acc=%s Name=%s | Item không có trong cấu hình",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== COUNT INVENTORY ==================
	int haveCount = this->GetInventoryItemCountBank(lpObj, itemIndex, itemLevel);
	if (haveCount <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][GỬI_ALL][HUỶ] Acc=%s Name=%s | Không có item trong túi",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== LOG REQUEST ==================
	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][GỬI_ALL][YÊU_CẦU] Acc=%s Name=%s | Item=%d:%d | Số lượng=%d",
		lpObj->Account, lpObj->Name,
		itemIndex, itemLevel,
		haveCount);

	// ================== REMOVE INVENTORY ==================
	int removed = DeleteInventoryItemCountBankEx(lpObj, itemIndex, itemLevel, haveCount);

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][GỬI_ALL][XOÁ_TÚI] Acc=%s Name=%s | Đã xoá=%d/%d",
		lpObj->Account, lpObj->Name,
		removed, haveCount);

	if (removed <= 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[BANK][GỬI_ALL][HUỶ] Acc=%s Name=%s | Không xoá được item",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================== ADD BANK ==================
	if (!this->CongTruBank(aIndex, itemIndex, itemLevel, +removed))
	{
		gLog.Output(LOG_HACK,
			"[BANK][GỬI_ALL][LỖI_NGHIÊM_TRỌNG] Acc=%s Name=%s | Đã xoá túi nhưng cộng bank thất bại | removed=%d",
			lpObj->Account, lpObj->Name, removed);

		// ⚠️ KHÔNG ROLLBACK ĐƯỢC → PHẢI LOG RÕ
		return false;
	}

	// ================== SAVE DB ==================
	this->GSSendDSSaveDataUser(aIndex, 2001);

	gLog.Output(LOG_BANK_JEWEL,
		"[BANK][GỬI_ALL][SAVE_DB] Acc=%s Name=%s | Đã lưu DB | +%d",
		lpObj->Account, lpObj->Name, removed);

	// ================== FINAL ==================
	lpObj->LastTransactionTick = GetTickCount();
	this->UserSendClientInfo(aIndex);

	return true;
}


bool JewelBankTransactionCallback(void* pData)
{
	// ===================== LOG MACRO (TIẾNG VIỆT) =====================
#define BANKLOG(fmt, ...) \
		gLog.Output(LOG_BANK_JEWEL, "[NGAN_HANG_NGOC] " fmt, __VA_ARGS__)

#define BANKLOG0(msg) \
		gLog.Output(LOG_BANK_JEWEL, "[NGAN_HANG_NGOC] %s", msg)

#define BANKHACK(fmt, ...) \
		gLog.Output(LOG_HACK, "[CANH_BAO] " fmt, __VA_ARGS__)

	// ===================== CHECK DATA POINTER =====================
	if (pData == 0)
	{
		BANKLOG0("LỖI: Callback nhận pData = NULL");
		return false;
	}

	JewelBankTransactionData* data = (JewelBankTransactionData*)pData;

	int aIndex = data->aIndex;
	int TypeRQ = data->TypeRQ;
	int n = data->n;
	BCustomItemBank* pThis = data->pThis;

	// ===================== CHECK BASIC =====================
	if (pThis == 0)
	{
		BANKLOG0("LỖI: pThis = NULL (không có hệ thống ngân hàng)");
		return false;
	}

	if (aIndex < 0 || aIndex >= MAX_OBJECT)
	{
		BANKLOG("[BỊ CHẶN] aIndex không hợp lệ: %d", aIndex);
		return false;
	}

	if (!gObjIsConnected(aIndex))
	{
		BANKLOG("[BỊ CHẶN] Người chơi chưa kết nối: aIndex=%d", aIndex);
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJECT_USER)
	{
		BANKLOG("[BỊ CHẶN] Không phải người chơi: aIndex=%d Type=%d", aIndex, lpObj->Type);
		return false;
	}

	// n là slot bank 0..99
	if (n < 0 || n >= 100)
	{
		BANKLOG("[BỊ CHẶN] Ô ngân hàng không hợp lệ: n=%d (0..99) Acc=%s Name=%s",
			n, lpObj->Account, lpObj->Name);
		return false;
	}

	// Log đầu vào
	BANKLOG("[NHẬN LỆNH] Acc=%s Name=%s aIndex=%d TypeRQ=%d Slot=%d",
		lpObj->Account, lpObj->Name, aIndex, TypeRQ, n);

	// ===================== CHECK BANK SLOT CONFIG =====================
	int itemIndex = lpObj->BankJewelData[n].ItemIndex;
	int itemLevel = lpObj->BankJewelData[n].ItemLevel;
	int itemCount = lpObj->BankJewelData[n].ItemCount;

	BANKLOG("[THÔNG TIN SLOT] Acc=%s Name=%s Slot=%d Item= %s (%d:%d) SốLượngTrongBank=%d AutoPick=%d", lpObj->Account, lpObj->Name,
		n, gItemLevel.GetItemName(itemIndex, itemLevel), itemIndex, itemLevel, itemCount, lpObj->BankJewelData[n].AutoPick);

	int mSlot = pThis->CheckInfoListItemBank(itemIndex, itemLevel);
	if (mSlot == -1)
	{
		BANKLOG("[BỊ CHẶN] Slot này không có trong danh sách cấu hình (item không hợp lệ): Slot=%d Item=%s (%d:%d) Acc=%s Name=%s",
			n, gItemLevel.GetItemName(itemIndex, itemLevel), itemIndex, itemLevel, lpObj->Account, lpObj->Name);
		return false;
	}

	// ===================== SWITCH REQUEST =====================
	switch (TypeRQ)
	{
	case eAutoPick:
	{
		int before = lpObj->BankJewelData[n].AutoPick;
		lpObj->BankJewelData[n].AutoPick ^= 1;
		int after = lpObj->BankJewelData[n].AutoPick;

		BANKLOG("[TỰ NHẶT] Đổi trạng thái: Slot=%d Item=%s (%d:%d) %s -> %s (0=tắt 1=bật)",
			n, gItemLevel.GetItemName(itemIndex, itemLevel), itemIndex, itemLevel,
			(before ? "BẬT" : "TẮT"),
			(after ? "BẬT" : "TẮT"));

		pThis->UserSendClientInfo(aIndex);
		BANKLOG("[TỰ NHẶT] Gửi thông tin về client xong: Acc=%s Name=%s", lpObj->Account, lpObj->Name);
		return true;
	}

	case eRut1:
	case eRut10:
	case eRut20:
	case eRut30:
	{
		int soLuong = 1;
		if (TypeRQ == eRut10) soLuong = 10;
		else if (TypeRQ == eRut20) soLuong = 20;
		else if (TypeRQ == eRut30) soLuong = 30;

		BANKLOG("[RÚT] Bắt đầu rút: Acc=%s Name=%s Slot=%d Item=%s (%d:%d) SốLượngMuốnRút=%d", lpObj->Account, lpObj->Name,
			n, gItemLevel.GetItemName(itemIndex, itemLevel), itemIndex, itemLevel, soLuong);

		bool ok = pThis->ProcessWithdraw(aIndex, n, soLuong);

		BANKLOG("[RÚT] Kết quả: %s | Acc=%s Name=%s Slot=%d",
			(ok ? "THÀNH CÔNG" : "THẤT BẠI"),
			lpObj->Account, lpObj->Name, n);

		return ok;
	}

	case eRutAll:
	{
		BANKLOG("[RÚT HẾT] Bắt đầu rút hết: Slot=%d Item= %s (%d:%d)", n, gItemLevel.GetItemName(itemIndex, itemLevel), itemIndex, itemLevel);

		bool ok = pThis->ProcessWithdrawAll(aIndex, n);

		BANKLOG("[RÚT HẾT] Kết quả: %s | Acc=%s Name=%s Slot=%d",
			(ok ? "THÀNH CÔNG" : "THẤT BẠI"),
			lpObj->Account, lpObj->Name, n);

		return ok;
	}

	case eGuiAll:
	{
		bool setWithdrawAllFlag = false;

		// luôn reset flag khi thoát
#define GUIALL_CLEANUP() \
				do { \
					if (setWithdrawAllFlag) { \
						gTransaction[aIndex].WithdrawAll = false; \
						BANKLOG("[GỬI HẾT] Đã trả lại trạng thái (WithdrawAll=0) cho Acc=%s Name=%s", lpObj->Account, lpObj->Name); \
					} \
				} while(0)

		BANKLOG("[GỬI HẾT] Bắt đầu xử lý: Acc=%s Name=%s Slot=%d", lpObj->Account, lpObj->Name, n);

		// ===== FINAL HARD LOCK (no overlap + early spam) =====
		/*BankTxGuard tx(pThis, aIndex, "GUIALL", 1200);
		if (!tx.IsOK())
		{
			GUIALL_CLEANUP();
			return false;
		}*/
		// SafeTransaction đã khóa -> không lock lại
		if (!Bank_EarlySpamBlock(aIndex, 300, "GUIALL", lpObj))
		{
			GUIALL_CLEANUP();
			return false;
		}


		if (DenyWhenInvLocked(aIndex, "ITEMBANK-GuiAll"))
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Túi đang khóa, không cho thao tác. Acc=%s Name=%s", lpObj->Account, lpObj->Name);
			GUIALL_CLEANUP();
			return false;
		}

		// 1) Không cho gửi nếu đang có “lệnh rút đang chờ”
		if (gBCustomItemBank.BankPending_Exists(aIndex))
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Đang có lệnh rút chờ xử lý, vui lòng đợi xong rồi làm tiếp. Acc=%s Name=%s",
				lpObj->Account, lpObj->Name);
			GUIALL_CLEANUP();
			return false;
		}

		// 2) Không cho gửi nếu đang trong trạng thái “đang gửi hết” trước đó
		if (gTransaction[aIndex].WithdrawAll)
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Hệ thống đang xử lý gửi hết từ trước (đang bận). Acc=%s Name=%s",
				lpObj->Account, lpObj->Name);
			GUIALL_CLEANUP();
			return false;
		}

		// 3) Không cho gửi nếu đang tự nhặt
		if (gTransaction[aIndex].AutoPickProcessing)
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Đang tự nhặt ngoài map, không cho gửi hết. Acc=%s Name=%s",
				lpObj->Account, lpObj->Name);
			GUIALL_CLEANUP();
			return false;
		}

		// 4) Chặn spam theo thời gian
		static std::map<int, DWORD> s_GuiAllLock;
		DWORD now = GetTickCount();
		DWORD last = s_GuiAllLock[aIndex];

		if (last != 0 && (now - last) < 1000)
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Bấm quá nhanh, vui lòng chờ 1 giây. Acc=%s Name=%s (Δ=%u ms)",
				lpObj->Account, lpObj->Name, (now - last));
			GUIALL_CLEANUP();
			return false;
		}
		s_GuiAllLock[aIndex] = now;

		// 5) Delay chống spam chung của bank
		DWORD CurrentTick = GetTickCount();
		if (CurrentTick - lpObj->LastTransactionTick < gServerInfo.DELAY_JEWELBANK)
		{
			BANKLOG("[GỬI HẾT][BỊ CHẶN] Chưa đủ thời gian chờ, vui lòng thử lại. Acc=%s Name=%s (Δ=%u ms)",
				lpObj->Account, lpObj->Name, (CurrentTick - lpObj->LastTransactionTick));
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2884));
			GUIALL_CLEANUP();
			return false;
		}

		// Set trạng thái đang xử lý gửi hết (sau khi đã qua hết chặn)
		gTransaction[aIndex].WithdrawAll = true;
		setWithdrawAllFlag = true;

		const DATA_LIST_ITEMBANK& cfg = pThis->mListItemBank[mSlot];

		int creditIndex = (lpObj->BankJewelData[n].ItemIndex != -1) ? lpObj->BankJewelData[n].ItemIndex : cfg.ItemIndex;
		int creditLevel = (lpObj->BankJewelData[n].ItemLevel != -1) ? lpObj->BankJewelData[n].ItemLevel : cfg.ItemLevel;

		int maxCap = cfg.MaxCountType[lpObj->AccountLevel];
		int haveInBank = lpObj->BankJewelData[n].ItemCount;
		int capacityLeft = (maxCap > haveInBank) ? (maxCap - haveInBank) : 0;

		BANKLOG("[GỬI HẾT][KIỂM TRA] Bank đang có=%d | Giới hạn=%d | Còn chứa được=%d | Item= %s (%d:%d)",
			haveInBank, maxCap, capacityLeft, gItemLevel.GetItemName(creditIndex, creditLevel), creditIndex, creditLevel);

		if (capacityLeft <= 0)
		{
			BANKLOG("[GỬI HẾT][DỪNG] Ngân hàng đã đầy, không thể gửi thêm. Acc=%s Name=%s", lpObj->Account, lpObj->Name);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, pThis->GetMessage(6));
			GUIALL_CLEANUP();
			return true; // giữ logic cũ: return true (không báo lỗi)
		}

		// ================= PHASE 1: QUÉT TÚI (CHƯA ĐỤNG VÀO ĐỒ) =================
		int MaxValue = gItemManager.GetInventoryMaxValue(lpObj);
		int totalUnitsCanAdd = 0;

		struct INV_CONSUME
		{
			int slot;
			int consumeCount; // số item sẽ trừ (hoặc số stack trừ)
			int mul;          // 1/10/20/30
			int itemIdx;
			int itemLvl;
			DWORD serial;
			bool needSerialLock;
		};

		std::vector<INV_CONSUME> consumeList;

		BANKLOG("[GỬI HẾT][QUÉT TÚI] Bắt đầu quét từ slot=%d đến %d", INVENTORY_WEAR_SIZE, (MaxValue - 1));

		for (int i = INVENTORY_WEAR_SIZE; i < MaxValue && capacityLeft > 0; i++)
		{
			CItem* pItem = &lpObj->Inventory[i];
			if (!pItem->IsItem())
				continue;

			// không cho đụng item đang bị hệ thống cấm di chuyển
			if (!gItemManager.CheckItemMoveToTrade(lpObj, pItem, 0))
				continue;

			int mul = 0;
			if (pItem->m_Index == cfg.ItemIndex && (cfg.ItemLevel == -1 || pItem->m_Level == cfg.ItemLevel)) mul = 1;
			else if (pItem->m_Index == cfg.Cum10Index && pItem->m_Level == cfg.Cum10Level) mul = 10;
			else if (pItem->m_Index == cfg.Cum20Index && pItem->m_Level == cfg.Cum20Level) mul = 20;
			else if (pItem->m_Index == cfg.Cum30Index && pItem->m_Level == cfg.Cum30Level) mul = 30;
			else continue;

			int maxStack = gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level);
			int isStack = (maxStack > 0);

			int itemCount = isStack ? (int)pItem->m_Durability : 1;
			int units = itemCount * mul;

			if (units <= 0)
				continue;

			int addUnits = min(units, capacityLeft);
			int consumeItems = (mul == 1) ? addUnits : (addUnits / mul); // số “cục” cần trừ

			if (consumeItems <= 0)
				continue;

			INV_CONSUME c;
			c.slot = i;
			c.consumeCount = consumeItems;
			c.mul = mul;
			c.itemIdx = pItem->m_Index;
			c.itemLvl = pItem->m_Level;
			c.serial = pItem->m_Serial;
			c.needSerialLock = (c.serial != 0);

			consumeList.push_back(c);

			totalUnitsCanAdd += (consumeItems * mul);
			capacityLeft -= (consumeItems * mul);

			BANKLOG("[GỬI HẾT][QUÉT TÚI] Tìm thấy: invSlot=%d Item=%s (%d:%d) SốTrongÔ=%d HệSố=%d => Dự kiến trừ=%d => Cộng bank=%d | Còn chứa=%d",
				i, gItemLevel.GetItemName(c.itemIdx, c.itemLvl), c.itemIdx, c.itemLvl, itemCount, mul, consumeItems, (consumeItems * mul), capacityLeft);
		}

		if (totalUnitsCanAdd <= 0 || consumeList.empty())
		{
			BANKLOG("[GỬI HẾT][DỪNG] Không có đồ phù hợp trong túi để gửi. Acc=%s Name=%s", lpObj->Account, lpObj->Name);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
				pThis->GetMessage(1),
				gItemLevel.GetItemName(creditIndex, creditLevel));
			GUIALL_CLEANUP();
			return true; // giữ logic cũ
		}

		BANKLOG("[GỬI HẾT][TỔNG KẾT QUÉT] Sẽ cộng vào bank tổng=%d (đơn vị) | Danh sách ô sẽ trừ=%d ô",
			totalUnitsCanAdd, (int)consumeList.size());

		// ================= PHASE 1.5: KHÓA SERIAL TRƯỚC (KHÔNG XÓA NẾU KHÓA FAIL) =================
		// Đây là phần vá quan trọng chống dupe do đua luồng.
		BANKLOG("[GỬI HẾT][KHÓA ĐỒ] Bắt đầu khóa đồ trong túi để đảm bảo không bị can thiệp lúc đang gửi...");

		std::vector<DWORD> lockedSerials;
		lockedSerials.reserve(consumeList.size());

		for (size_t k = 0; k < consumeList.size(); k++)
		{
			if (!consumeList[k].needSerialLock)
			{
				// serial=0 (đồ shop/NPC) không khóa
				BANKLOG("[GỬI HẾT][KHÓA ĐỒ] Bỏ qua khóa vì serial=0: invSlot=%d Item=%s (%d:%d)",
					consumeList[k].slot, gItemLevel.GetItemName(consumeList[k].itemIdx, consumeList[k].itemLvl), consumeList[k].itemIdx, consumeList[k].itemLvl);
				continue;
			}

			DWORD s = consumeList[k].serial;

			if (gItemSerialLock.IsLocked(s))
			{
				BANKHACK("[GỬI HẾT][BỊ CHẶN] Đồ đang bị khóa bởi thao tác khác: Acc=%s Name=%s invSlot=%d serial=%08X",
					lpObj->Account, lpObj->Name, consumeList[k].slot, s);

				// mở những serial đã khóa trước đó
				for (size_t u = 0; u < lockedSerials.size(); u++)
					gItemSerialLock.Unlock(lockedSerials[u]);

				BANKLOG("[GỬI HẾT][HỦY] Không làm gì cả vì không khóa được đồ. Acc=%s Name=%s", lpObj->Account, lpObj->Name);
				GUIALL_CLEANUP();
				return false;
			}

			if (!gItemSerialLock.TryLock(s, lpObj->Index))
			{
				BANKHACK("[GỬI HẾT][BỊ CHẶN] Không khóa được đồ (TryLock fail): Acc=%s Name=%s invSlot=%d serial=%08X",
					lpObj->Account, lpObj->Name, consumeList[k].slot, s);

				for (size_t u = 0; u < lockedSerials.size(); u++)
					gItemSerialLock.Unlock(lockedSerials[u]);

				BANKLOG("[GỬI HẾT][HỦY] Không làm gì cả vì không khóa được đồ. Acc=%s Name=%s", lpObj->Account, lpObj->Name);
				GUIALL_CLEANUP();
				return false;
			}

			lockedSerials.push_back(s);

			BANKLOG("[GỬI HẾT][KHÓA ĐỒ] OK: invSlot=%d serial=%08X Item=%s (%d:%d)",
				consumeList[k].slot, s, gItemLevel.GetItemName(consumeList[k].itemIdx, consumeList[k].itemLvl), consumeList[k].itemIdx, consumeList[k].itemLvl);
		}

		BANKLOG("[GỬI HẾT][KHÓA ĐỒ] Hoàn tất khóa. Tổng serial đã khóa=%d", (int)lockedSerials.size());

		// ================= PHASE 2: TRỪ ĐỒ TRONG TÚI =================
		BANKLOG("[GỬI HẾT][TRỪ TÚI] Bắt đầu trừ đồ trong túi theo danh sách đã quét...");

		// dùng để rollback nếu commit bank fail
		struct ROLLBACK_ITEM
		{
			int idx;
			int lvl;
			int count; // số item (hoặc số stack) đã trừ
		};
		std::vector<ROLLBACK_ITEM> rollbackList;

		for (size_t k = 0; k < consumeList.size(); k++)
		{
			int slot = consumeList[k].slot;
			int cnt = consumeList[k].consumeCount;

			CItem* pItem = &lpObj->Inventory[slot];
			if (!pItem->IsItem())
			{
				BANKHACK("[GỬI HẾT][LỖI] Đồ ở slot đã biến mất trước khi trừ: Acc=%s Name=%s invSlot=%d",
					lpObj->Account, lpObj->Name, slot);
				// unlock serials
				for (size_t u = 0; u < lockedSerials.size(); u++)
					gItemSerialLock.Unlock(lockedSerials[u]);
				GUIALL_CLEANUP();
				return false;
			}

			int maxStack = gItemStack.GetItemMaxStack(pItem->m_Index, pItem->m_Level);

			ROLLBACK_ITEM rb;
			rb.idx = pItem->m_Index;
			rb.lvl = pItem->m_Level;
			rb.count = cnt;

			if (maxStack <= 0)
			{
				// item không stack: cnt thực tế chỉ nên là 1
				gItemManager.InventoryDelItem(lpObj->Index, slot);
				gItemManager.GCItemDeleteSend(lpObj->Index, slot, 1);

				rollbackList.push_back(rb);

				BANKLOG("[GỬI HẾT][TRỪ TÚI] Đã xóa 1 item: invSlot=%d Item=%s (%d:%d)",
					slot, gItemLevel.GetItemName(rb.idx, rb.lvl), rb.idx, rb.lvl);
			}
			else
			{
				int can = (int)pItem->m_Durability;
				if (cnt >= can)
				{
					gItemManager.InventoryDelItem(lpObj->Index, slot);
					gItemManager.GCItemDeleteSend(lpObj->Index, slot, 1);

					// rb.count = can (đã trừ hết)
					rb.count = can;
					rollbackList.push_back(rb);

					BANKLOG("[GỬI HẾT][TRỪ TÚI] Đã xóa cả chồng: invSlot=%d Item=%s (%d:%d) Trừ=%d (hết chồng)",
						slot, gItemLevel.GetItemName(rb.idx, rb.lvl), rb.idx, rb.lvl, can);
				}
				else
				{
					pItem->m_Durability -= cnt;
					gItemManager.GCItemDurSend(lpObj->Index, slot, (BYTE)pItem->m_Durability, 0);

					rollbackList.push_back(rb);

					BANKLOG("[GỬI HẾT][TRỪ TÚI] Đã trừ trong chồng: invSlot=%d Item=%s (%d:%d) Trừ=%d Còn=%d",
						slot, gItemLevel.GetItemName(rb.idx, rb.lvl), rb.idx, rb.lvl, cnt, (int)pItem->m_Durability);
				}
			}
		}

		BANKLOG("[GỬI HẾT][TRỪ TÚI] Hoàn tất trừ túi. Số dòng rollback=%d", (int)rollbackList.size());

		// ================= PHASE 3: CỘNG VÀO NGÂN HÀNG =================
		BANKLOG("[GỬI HẾT][CỘNG BANK] Bắt đầu cộng vào ngân hàng: +%d đơn vị Item=%s (%d:%d)",
			totalUnitsCanAdd, gItemLevel.GetItemName(creditIndex, creditLevel), creditIndex, creditLevel);

		if (!pThis->CongTruBank(aIndex, creditIndex, creditLevel, totalUnitsCanAdd))
		{
			BANKHACK("[GỬI HẾT][LỖI NGHIÊM TRỌNG] Cộng ngân hàng thất bại sau khi đã trừ túi! Acc=%s Name=%s +%d đơn vị ,%s (%d:%d)",
				lpObj->Account, lpObj->Name, totalUnitsCanAdd, gItemLevel.GetItemName(creditIndex, creditLevel), creditIndex, creditLevel);

			// ===== ROLLBACK: tạo lại đồ đã trừ để không mất =====
			BANKLOG("[GỬI HẾT][HOÀN ĐỒ] Bắt đầu hoàn lại đồ vào người chơi vì cộng bank thất bại...");

			for (size_t r = 0; r < rollbackList.size(); r++)
			{
				// tạo lại từng item (an toàn nhất). Nếu là stack thì sẽ tạo từng cái.
				for (int c = 0; c < rollbackList[r].count; c++)
				{
					GDCreateItemSend(aIndex, 235, lpObj->X, lpObj->Y,
						rollbackList[r].idx, rollbackList[r].lvl,
						0, 0, 0, 0, aIndex, 0, 0, 0, 0, 0, 0, 0);
				}

				BANKLOG("[GỬI HẾT][HOÀN ĐỒ] Hoàn: Item=%d:%d Số=%d",
					rollbackList[r].idx, rollbackList[r].lvl, rollbackList[r].count);
			}

			// unlock serials
			for (size_t u = 0; u < lockedSerials.size(); u++)
				gItemSerialLock.Unlock(lockedSerials[u]);

			BANKLOG("[GỬI HẾT][HOÀN ĐỒ] Hoàn tất. Thông báo người chơi thử lại.");
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Gửi ngọc thất bại. Đã hoàn đồ lại. Vui lòng thử lại.");

			GUIALL_CLEANUP();
			return false;
		}

		BANKLOG("[GỬI HẾT][CỘNG BANK] Cộng bank thành công: Acc=%s Name=%s +%d đơn vị",
			lpObj->Account, lpObj->Name, totalUnitsCanAdd);

		// ================= LƯU DB =================
		pThis->GSSendDSSaveDataUser(aIndex, 2003);
		BANKLOG("[GỬI HẾT][LƯU DB] Đã gửi yêu cầu lưu DB (2003). Acc=%s Name=%s", lpObj->Account, lpObj->Name);

		// unlock serials sau khi đã xong
		for (size_t u = 0; u < lockedSerials.size(); u++)
			gItemSerialLock.Unlock(lockedSerials[u]);

		BANKLOG("[GỬI HẾT][MỞ KHÓA] Đã mở khóa serial trong túi. Tổng=%d", (int)lockedSerials.size());

		// gửi lại info client
		lpObj->LastTransactionTick = GetTickCount();
		pThis->UserSendClientInfo(aIndex);

		BANKLOG("[GỬI HẾT][THÀNH CÔNG] Acc=%s Name=%s +%d đơn vị %s (%d:%d) | Cập nhật client xong",
			lpObj->Account, lpObj->Name, totalUnitsCanAdd, gItemLevel.GetItemName(creditIndex, creditLevel), creditIndex, creditLevel);

		GUIALL_CLEANUP();
		return true;
	}

	default:
	{
		BANKLOG("[BỊ CHẶN] TypeRQ không hỗ trợ: %d | Acc=%s Name=%s", TypeRQ, lpObj->Account, lpObj->Name);
		return false;
	}
	}

#undef BANKLOG
#undef BANKLOG0
#undef BANKHACK
}


static void BankLog_Action(LPOBJ lpObj, const char* act, int type, int n)
{
	gLog.Output(LOG_BANK_JEWEL,
		"[BANK_ACT][%s] aIndex=%d Acc=%s Name=%s Type=%d n=%d BankProc=%d  WithdrawAllProc=%d Pending=%d T=%u",
		act, lpObj->Index, lpObj->Account, lpObj->Name,
		type, n,
		gTransaction[lpObj->Index].BankProcessing, gTransaction[lpObj->Index].WithdrawAll,
		gBCustomItemBank.BankPending_Exists(lpObj->Index),
		GetTickCount());
}

bool BCustomItemBank::ClientSendRutOrGui(REQUEST_RUTGUIBANK* lpMsg, int aIndex)
{
	if (!this->Enable || !gObjIsConnected(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][TU_CHOI] Máy chủ tắt hoặc người chơi không online | aIndex=%d",
			aIndex);
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][YEU_CAU] Tài khoản=%s Nhân vật=%s | Hành động=%d | Ô=%d",
		lpObj->Account, lpObj->Name,
		lpMsg->TypeSend, lpMsg->IndexList);

	// ===== CHỐNG SPAM RẤT NHANH =====
	DWORD now1 = GetTickCount();
	DWORD delta = now1 - lpObj->LastTransactionTick;
	if (delta < 120)
	{
		gLog.Output(LOG_HACK,
			"[NGAN_HANG][CHAN_SPAM] Bấm quá nhanh | Tài khoản=%s Nhân vật=%s | %u ms | Hành động=%d",
			lpObj->Account, lpObj->Name, delta, lpMsg->TypeSend);
		return false;
	}

	// ===== KHÓA GIAO DIỆN =====
	if (lpObj->Interface.use != 0 || lpObj->Transaction == 1 || lpObj->PShopOpen != 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][TU_CHOI] Đang mở giao diện khác | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
		return false;
	}*/


	if (DenyWhenInvLocked(aIndex, "ClientSendRutOrGui"))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][TU_CHOI] Kho đồ đang bị khóa | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ===== ĐANG CHỜ RÚT TRƯỚC ĐÓ =====
	if (BankPending_Exists(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Đang chờ xác nhận rút trước đó | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ===== ĐANG XỬ LÝ NGÂN HÀNG =====
	if (gTransaction[aIndex].BankProcessing)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Ngân hàng đang xử lý | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ===== ĐANG TỰ NHẶT =====
	if (gTransaction[aIndex].AutoPickProcessing)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Đang tự nhặt vật phẩm | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ===== CHỐNG BẤM LIÊN TỤC =====
	static std::map<int, DWORD> s_ActionLock;
	DWORD now = GetTickCount();
	if (now - s_ActionLock[aIndex] < 1000)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN_SPAM] Bấm liên tục | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}
	s_ActionLock[aIndex] = now;

	int TypeRQ = lpMsg->TypeSend;
	int n = lpMsg->IndexList;

	if (n < 0 || n >= 100 || lpObj->BankJewelData[n].ItemIndex == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Ô ngân hàng không hợp lệ | Tài khoản=%s Nhân vật=%s | Ô=%d",
			lpObj->Account, lpObj->Name, n);
		return false;
	}

	int mSlot = this->CheckInfoListItemBank(
		lpObj->BankJewelData[n].ItemIndex,
		lpObj->BankJewelData[n].ItemLevel);

	if (mSlot == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Vật phẩm không có trong cấu hình ngân hàng | Tài khoản=%s Nhân vật=%s | Item=%d:%d",
			lpObj->Account, lpObj->Name,
			lpObj->BankJewelData[n].ItemIndex,
			lpObj->BankJewelData[n].ItemLevel);
		return false;
	}

	// ===== BẮT ĐẦU GIAO DỊCH AN TOÀN =====
	JewelBankTransactionData transData;
	transData.aIndex = aIndex;
	transData.TypeRQ = TypeRQ;
	transData.n = n;
	transData.pThis = this;

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][BAT_DAU] Thực hiện giao dịch | Tài khoản=%s Nhân vật=%s | Hành động=%d | Ô=%d",
		lpObj->Account, lpObj->Name, TypeRQ, n);

	bool ok = this->SafeTransaction(aIndex, JewelBankTransactionCallback, &transData);

	if (!ok)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][THAT_BAI] Giao dịch không thành công | Tài khoản=%s Nhân vật=%s | Hành động=%d",
			lpObj->Account, lpObj->Name, TypeRQ);
		return false;
	}

	// ===== NẾU CÓ PENDING → KÉO DB VỀ KIỂM TRA =====
	if (BankPending_Exists(aIndex))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHO_DB] Đang chờ dữ liệu xác nhận từ máy chủ dữ liệu | Tài khoản=%s Nhân vật=%s",
			lpObj->Account, lpObj->Name);

		this->GSSendDSGetData(aIndex);
	}

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][HOAN_TAT] Đã xử lý xong yêu cầu | Tài khoản=%s Nhân vật=%s",
		lpObj->Account, lpObj->Name);

	return true;
}

bool BCustomItemBank::CongTruBank(int aIndex, int ItemIndex, int ItemLevel, int Value)
{
	LPOBJ lpObj = &gObj[aIndex];

	// ================= KIỂM TRA CƠ BẢN =================
	if (!strcmp(lpObj->Account, "") || !strcmp(lpObj->Name, ""))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Thông tin tài khoản rỗng | aIndex=%d", aIndex);
		return false;
	}

	if (lpObj->Transaction == 1 && lpObj->Interface.type != INTERFACE_DATAOHOA)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Đang trong giao dịch khác | TK=%s NV=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		LOG_BANK_BLOCK(lpObj, "ServerDangBaoTri");
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(10));
		return false;
	}*/


	if (lpObj->PShopOpen != 0 && lpObj->PShopTransaction == 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Đang mở cửa hàng cá nhân | TK=%s NV=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	if (Value == 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Giá trị cộng/trừ bằng 0 | TK=%s NV=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	if (!this->Enable || lpObj->Type != OBJECT_USER || lpObj->IsBot >= 1 || (lpObj->m_OfflineMode != 0 && lpObj->IsSystemAction == 0))
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][CHAN] Điều kiện không hợp lệ | TK=%s NV=%s",
			lpObj->Account, lpObj->Name);
		return false;
	}

	// ================= TÌM SLOT TRONG CACHE =================
	int foundIdx = -1;
	for (int i = 0; i < 100; i++)
	{
		if (lpObj->BankJewelData[i].ItemIndex == ItemIndex &&
			lpObj->BankJewelData[i].ItemLevel == ItemLevel)
		{
			foundIdx = i;
			break;
		}
	}

	if (foundIdx == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Không tìm thấy vật phẩm trong ngân hàng | TK=%s NV=%s Item=%d:%d",
			lpObj->Account, lpObj->Name, ItemIndex, ItemLevel);
		return false;
	}

	int mSlot = this->CheckInfoListItemBank(ItemIndex, ItemLevel);
	if (mSlot == -1)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][LOI] Vật phẩm không có trong cấu hình | TK=%s NV=%s Item=%d:%d",
			lpObj->Account, lpObj->Name, ItemIndex, ItemLevel);
		return false;
	}

	// ================= TÍNH TOÁN SỐ LƯỢNG =================
	int oldCount = lpObj->BankJewelData[foundIdx].ItemCount;
	int newCount = oldCount + Value;

	gLog.Output(LOG_BANK_JEWEL,
		"[NGAN_HANG][TINH_TOAN] TK=%s NV=%s Item=%d:%d | Trước=%d | ThayĐổi=%d | Sau=%d",
		lpObj->Account, lpObj->Name,
		ItemIndex, ItemLevel,
		oldCount, Value, newCount);

	// ================= KIỂM TRA GIỚI HẠN =================
	if (Value > 0)
	{
		int maxCount = this->mListItemBank[mSlot].MaxCountType[lpObj->AccountLevel];
		if (newCount > maxCount)
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][CHAN] Vượt quá giới hạn | TK=%s NV=%s Trước=%d Cộng=%d GiớiHạn=%d",
				lpObj->Account, lpObj->Name, oldCount, Value, maxCount);
			return false;
		}
	}
	else
	{
		if (newCount < 0)
		{
			gLog.Output(LOG_BANK_JEWEL,
				"[NGAN_HANG][CHAN] Trừ quá số đang có | TK=%s NV=%s Trước=%d Trừ=%d",
				lpObj->Account, lpObj->Name, oldCount, -Value);
			return false;
		}
	}

	// ================= GHI DỮ LIỆU =================
	lpObj->BankJewelData[foundIdx].ItemCount = newCount;

	// ================= LOG + THÔNG BÁO =================
	if (Value > 0)
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][GUI_VAO] TK=%s NV=%s +%d %s | Tổng=%d",
			lpObj->Account, lpObj->Name,
			Value, gItemLevel.GetItemName(ItemIndex, ItemLevel), newCount);

		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
			this->GetMessage(4), Value,
			gItemLevel.GetItemName(ItemIndex, ItemLevel));
	}
	else
	{
		gLog.Output(LOG_BANK_JEWEL,
			"[NGAN_HANG][RUT_RA] TK=%s NV=%s -%d %s | Còn=%d",
			lpObj->Account, lpObj->Name,
			-Value, gItemLevel.GetItemName(ItemIndex, ItemLevel), newCount);

		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0,
			this->GetMessage(5), -Value,
			gItemLevel.GetItemName(ItemIndex, ItemLevel));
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

//int BCustomItemBank::GetCountItemSlot(int mSlot, int ItemIndex, int ItemLevel)
//{
//	int GetCount = 0;
//
//	std::vector<DATA_LIST_ITEMBANK>::iterator it;
//	for (it = this->mListItemBank.begin(); it != this->mListItemBank.end(); ++it)
//	{
//		if (it->Active == 0) continue;
//
//		if (it->ItemIndex == ItemIndex && it->ItemLevel == ItemLevel)
//		{
//			GetCount += 1;
//		}
//		if (it->Cum10Index == ItemIndex && it->Cum10Level == ItemLevel)
//		{
//			GetCount += 10;
//		}
//		if (it->Cum20Index == ItemIndex && it->Cum20Level == ItemLevel)
//		{
//			GetCount += 20;
//		}
//		if (it->Cum30Index == ItemIndex && it->Cum30Level == ItemLevel)
//		{
//			GetCount += 30;
//		}
//	}
//	return GetCount;
//}

int BCustomItemBank::GetCountItemSlot(int mSlot, int ItemIndex, int ItemLevel)
{
	if (mSlot < 0 || mSlot >= (int)this->mListItemBank.size())
		return 0;

	const DATA_LIST_ITEMBANK& it = this->mListItemBank[mSlot];
	if (it.Active == 0) return 0;

	if (it.ItemIndex == ItemIndex && it.ItemLevel == ItemLevel) return 1;
	if (it.Cum10Index == ItemIndex && it.Cum10Level == ItemLevel) return 10;
	if (it.Cum20Index == ItemIndex && it.Cum20Level == ItemLevel) return 20;
	if (it.Cum30Index == ItemIndex && it.Cum30Level == ItemLevel) return 30;

	return 0;
}

static bool LockMapItem(CMapItem* lpItem)
{
	if (lpItem->m_State == OBJECT_DIECMD || lpItem->m_Give != 0)
		return false;

	lpItem->m_Give = 1;              // lock logical
	lpItem->m_State = OBJECT_DIECMD;    // prevent other pick
	return true;
}

static void UnlockMapItem(CMapItem* lpItem)
{
	lpItem->m_Give = 0;
	lpItem->m_State = OBJECT_PLAYING;
}

void BCustomItemBank::ProcAutoPic()
{
	/*if (gCloseMsg != 0 || g_BankFreezeForShutdown)
	{
		return;
	}*/

	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		LPOBJ lpObj = &gObj[n];
		if (lpObj->Type != OBJECT_USER || !gObjIsConnected(lpObj->Index)) continue;
		if (lpObj->DieRegen != 0 || (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP) || lpObj->Transaction == 1) continue;

		gTransaction[lpObj->Index].AutoPickProcessing = true;

		for (int i = 0; i < MAX_MAP_ITEM; i++)
		{
			if (!MAP_RANGE(lpObj->Map) || !MAP_ITEM_RANGE(i)) continue;

			CMapItem* lpItem = &gMap[lpObj->Map].m_Item[i];
			if (lpItem->m_Live == 0 || lpItem->IsEventItem() != 0) continue;
			if (lpItem->m_State != OBJECT_CREATE && lpItem->m_State != OBJECT_PLAYING) continue;

			// ===== 1) lọc đúng item có trong danh sách bank (slot config) =====
			int bankSlot = gBCustomItemBank.GetSlotIsItem(lpItem->m_Index, lpItem->m_Level);
			if (bankSlot == -1)
			{
				// Không thuộc danh sách bank -> tuyệt đối không đụng vào
				continue;
			}

			// ===== 2) slot bank phải tồn tại trong cache + đúng index/level =====
			if (bankSlot < 0 || bankSlot >= 100) continue;
			if (lpObj->BankJewelData[bankSlot].ItemIndex == -1) continue;

			// Bắt buộc phải đúng item của slot đó (tránh nhặt nhầm do map item có level khác)
			if (lpObj->BankJewelData[bankSlot].ItemIndex != lpItem->m_Index ||
				lpObj->BankJewelData[bankSlot].ItemLevel != lpItem->m_Level)
			{
				continue;
			}

			// ===== 3) bắt buộc AutoPick đang bật ở đúng slot =====
			if (lpObj->BankJewelData[bankSlot].AutoPick == 0)
			{
				continue;
			}

			// ===== 4) viewport check giữ nguyên =====
			if (!gViewport.CheckViewportObjectPosition(lpObj->Index, lpObj->Map, lpItem->m_X, lpItem->m_Y, gMapManager.GetMapViewRange(lpObj->Map)))
				continue;

			// ===== 5) CHỈ KHI QUA HẾT FILTER MỚI CHECK "có được nhặt không" =====
			if (!gMap[lpObj->Map].CheckItemGive(lpObj->Index, i))
			{
				// Đây chính là chỗ hay “báo không phải item của mình”
				// Nhưng giờ đã lọc đúng item bank rồi, vẫn fail thì chắc chắn do ownership
				gLog.Output(LOG_BANK_JEWEL,
					"[NGAN_HANG][AUTO_NHAT][BI_CHAN] TaiKhoan=%s NhanVat=%s | Item=%s | LyDo=Khong duoc nhat (khong phai cua minh / bi khoa)",
					lpObj->Account, lpObj->Name,
					gItemLevel.GetItemName(lpItem->m_Index, lpItem->m_Level));
				continue;
			}

			// ===== 6) số lượng cộng (giữ logic gốc của bạn) =====
			int SL = gBCustomItemBank.GetCountItemSlot(bankSlot, lpItem->m_Index, lpItem->m_Level);
			if (SL <= 0) continue;

			// ===== 7) cộng vào bank trước, OK mới xóa item map =====
			if (gBCustomItemBank.CongTruBank(lpObj->Index, lpItem->m_Index, lpItem->m_Level, SL))
			{
				// Giữ nguyên flow cũ
				gMap[lpObj->Map].ItemGive(lpObj->Index, i);
				::GCPartyItemInfoSend(lpObj->Index, lpItem);
				IGMU_DropNotice.PickUpNotice(lpObj, lpItem);


				gLog.Output(LOG_BANK_JEWEL,
					"[NGAN_HANG][AUTO_NHAT][THANH_CONG] TaiKhoan=%s NhanVat=%s | +%d | Item=%s",
					lpObj->Account, lpObj->Name, SL,
					gItemLevel.GetItemName(lpItem->m_Index, lpItem->m_Level));
				lpItem->Clear();

			}
			else
			{
				gLog.Output(LOG_BANK_JEWEL,
					"[NGAN_HANG][AUTO_NHAT][THAT_BAI] TaiKhoan=%s NhanVat=%s | Item=%s | LyDo=Bank day/khong hop le",
					lpObj->Account, lpObj->Name,
					gItemLevel.GetItemName(lpItem->m_Index, lpItem->m_Level));
			}
		}

		gTransaction[lpObj->Index].AutoPickProcessing = false;
	}
}


#endif
