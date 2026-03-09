#pragma once
#include "User.h"
#include "Protocol.h"
#if (JEWELBANKVER2)
struct DATA_LIST_ITEMBANK
{
	int Active;
	int AutoLoot;
	int ItemIndex;
	int ItemLevel;
	int Cum10Index;
	int Cum10Level;
	int Cum20Index;
	int Cum20Level;
	int Cum30Index;
	int Cum30Level;
	int MaxCountType[4];
};

struct MESSAGE_INFO_ITEMBANK
{
	int Index;
	char Message[256];
};

//**********************************************//
//********** GameServer -> DataServer **********//
//**********************************************//
struct GSSENDDS_COUNT_ITEMBANK
{
	PSWMSG_HEAD header;
	char AccountID[11];
	int aIndex;
	int Count;
};
enum TypeRutGuiBank
{
	eRut1,
	eRut10,
	eRut20,
	eRut30,
	eRutAll,
	eGuiAll,
	eAutoPick,
};
//==== Packer Rut Gui Ngoc
struct REQUEST_RUTGUIBANK
{
	PSBMSG_HEAD header; // C3:F3:03
	BYTE TypeSend;
	short IndexList;
};

struct PSBMSG_JEWELBANK_RECV1
{
	PSBMSG_HEAD header; // C1:F3:F4
	int slot;
};

class BCustomItemBank;  // forward declaration trước

struct JewelBankTransactionData
{
	int aIndex;
	int TypeRQ;
	int n;
	BCustomItemBank* pThis;
	char NoticeMessage[256];
};

struct BANK_PENDING_WD
{
	int Active;
	int BankSlot;        // n (0..99)
	int MakeItemIndex;
	int MakeItemLevel;
	int CreateCount;     // số item sẽ tạo (1 hoặc N)
	int ExpectRemain;    // count mong đợi sau khi save
	DWORD Tick;          // timeout control
	int SoLuong;         // 1/10/20/30/ALL (debug)
	int CreatedOK;		 //  số item tạo thành công
};

// Trong BCustomItemBank.h
typedef bool (*TransactionCallbackFunc)(void*);


class BCustomItemBank
{
public:
	void OnCreateItemResult(int aIndex, int itemIndex, int itemLevel, BYTE invSlot);
	int Bank_GetUnitsPerItem(const BANK_PENDING_WD& wd);
	int BankPending_Exists(int aIndex);
	bool SafeTransaction(int aIndex, TransactionCallbackFunc func, void* pContext);
	bool ProcessDepositAll(int aIndex, int n);
	bool ProcessWithdrawAll(int aIndex, int n);
	bool ProcessWithdraw(int aIndex, int n, int quantity);
	int ConvertItemToJewelCount(int ItemIndex, int ItemLevel);
	void BankPending_Clear(int aIndex);
	void ForceResetOnLogout(int aIndex);
	BCustomItemBank();
	~BCustomItemBank();
	int Enable;
	int WithdrawAll;
	int DepositAlert;
	void Load(char* FilePath);
	std::vector<DATA_LIST_ITEMBANK> mListItemBank;
	void GSSendDSGetData(int aIndex);
	void DSSetInfoUserBankItem(GSSENDDS_COUNT_ITEMBANK* lpMsg);
	int  CheckInfoListItemBank(int ItemIndex, int ItemLevel);
	int  CheckInfoListItemBank2(int ItemIndex, int ItemLevel);
	void GSSendDSSaveDataUser(int aIndex, int Type = 0);
	void UserSendClientInfo(int aIndex);
	bool CongTruBank(int aIndex, int ItemIndex, int ItemLevel, int Vaule);
	int  CheckCountItemBank(int aIndex, int ItemIndex, int ItemLevel);
	bool ClientSendRutOrGui(REQUEST_RUTGUIBANK* lpMsg, int aIndex);
	int GetInventoryItemCountBank(LPOBJ lpObj, int index, int level);
	void JewelBankRecv(PSBMSG_JEWELBANK_RECV1* lpMsg, int aIndex);
	void DeleteInventoryItemCountBank(LPOBJ lpObj, int index, int level, int count);
	void ReloadInfoChar();
	bool CheckItemBankAutoPick(int aIndex, int ItemIndex, int ItemLevel);
	bool BeginBankTransaction(int aIndex);
	void EndBankTransaction(int aIndex);
	int GetCountItemSlot(int mSlot, int ItemIndex, int ItemLevel);
	int GetSlotIsItem(int ItemIndex, int ItemLevel);

	void ProcAutoPic();
	char* GetMessage(int index);

private:
	// ====== NEW: bảo vệ truy cập HolyInventory ======
	CRITICAL_SECTION m_cs;

	inline void Lock() { EnterCriticalSection(&m_cs); }
	inline void Unlock() { LeaveCriticalSection(&m_cs); }
	//===Mess
	std::map<int, MESSAGE_INFO_ITEMBANK> m_MessageInfoBP;
};

extern BCustomItemBank gBCustomItemBank;
#endif