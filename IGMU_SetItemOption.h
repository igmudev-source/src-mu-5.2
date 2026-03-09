#pragma once
#include "User.h"
#include "Protocol.h"

class XTSetItemOption
{
	struct ITEM_OPT_DATA
	{
		int IndexMin;
		int IndexMax;
		int ItemLevel;
		//int ItemLevelMax;
		int ItemLuck;
		int ItemOption;
		int Excellent;

		BYTE	TypeOp[6];
		DWORD  ValueOp[6];

	};

	struct PMSG_CUSTOM_SETITEMOPTION
	{
		PSBMSG_HEAD h;
		short IconBuff;
		int BonusLevel;

		BYTE	TypeOp[6];
		DWORD  ValueOp[6];
		char NameBuff[69];
	
	};
	struct PMSG_CUSTOM_SLOTITEMOPTION
	{
		PSBMSG_HEAD h;
		BYTE SlotType;
		short IconBuff;
		int BonusLevel;

		BYTE	TypeOp[6];
		DWORD  ValueOp[6];
		char NameBuff[69];

	};
	struct DATA_CONFIG
	{
		int ShowIcon;
		int Notice;
		char Msg[90];
		std::vector<ITEM_OPT_DATA> m_ItemOptData;
		void Clear()
		{
			ShowIcon = 0;
			Notice = 0;
			ZeroMemory(Msg, sizeof(Msg));
			m_ItemOptData.clear();
		}
	};
	enum DATA_SLOT_TYPE
	{
		VuKhi_1,
		VuKhi_2,
		DayChuyen,
		Ring_1,
		Ring_2,
		Pet,
		Wing,
		Ring_3,
		Ring_4,
		Pet_2,
		Pet_3,
		None,
		MaxSlot,
	};


public:
	XTSetItemOption();
	~XTSetItemOption();
	void LoadXML(char* FilePath);

	int Enable;

	int GetExlCount(int checksum);
	bool CheckItemSlotEx(LPOBJ lpObj, int IndexItem, int Level, int Luck, int Option, int Exc);

	void XTSetItemOption::CalcItemCommonOption(LPOBJ lpObj, bool flag, bool ShowMess = 0);
	int XTSetItemOption::CheckSetItemEffect(CItem* lpItem);
	void XTSetItemOption::ShowNotice(int SlotItem, LPOBJ lpObj);
	int XTSetItemOption::CheckSlotItemEffect(CItem* lpItem, int TypeSlot);
	int XTSetItemOption::GetTypeSlot(int SlotInv);
	int XTSetItemOption::GetSlotType(int SlotInv);
	char* XTSetItemOption::GetTextNameBuff(LPOBJ lpObj, int SlotInv);

	void XTSetItemOption::AddBonusSlotType(LPOBJ lpObj, int TypeSlot);

	DATA_CONFIG m_SetItemData;
	DATA_CONFIG m_SlotItemData[MaxSlot];
};

extern XTSetItemOption gXTSetItemOption;