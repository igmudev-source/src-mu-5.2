#pragma once

#include "Item.h"
#include "User.h"
#include <vector>
#include <map>
#include "Notice.h"

// ============================================================
// COMPAT OLD TXT STRUCT (để các module cũ vẫn compile)
// ============================================================
#define MAX_BAG_ITEM 500

struct ITEM_BAG_INFO
{
	int Index;
	int MinLevel;
	int MaxLevel;
	int Option1;
	int Option2;
	int Option3;
	int NewOption;
	int SetOption;
	int SocketOption;
};

// ============================================================
// XML ADVANCED STRUCTS
// ============================================================
struct ITEM_BAG_XML_ITEM
{
	int Group;
	int Index;
	int ExcOp;   // dòng EXL cố định

	int Level;        // level item cố định
	int Duration;     // độ bền (-1 = auto)

	int LevelOption;   // index rate (ItemOptionRate) hoặc -1
	int SkillOption;   // index rate hoặc -1
	int LuckOption;    // index rate hoặc -1
	int JoLOption;     // index rate hoặc -1
	int ExcOption;     // index rate hoặc -1
	int SetOption;     // index rate hoặc -1
	int SocketOption;  // index rate hoặc -1

	int Time;
	int Lock;
	int Class[7];
};

struct ITEM_BAG_XML_DROP_GROUP
{
	int Rate;   // n/10000
	int Count;
	std::vector<ITEM_BAG_XML_ITEM> Items;
};

struct ITEM_BAG_XML_ALLOW
{
	int BagUseRate; // n/10000
	int MapNumber;

	int DW, DK, FE, MG, DL, SUM, RF;

	std::vector<ITEM_BAG_XML_DROP_GROUP> Drops;
};

struct ITEM_BAG_XML_REWARD
{
	int Type;
	int WCoinC;
	int WCoinP;
	int GoblinPoint;
};

// ============================================================
// MAIN
// ============================================================
class CItemBag
{
public:
	CItemBag();
	virtual ~CItemBag();

	// ===== XML MAIN =====
	void Init();
	void Load(char* path); // XML ONLY
	bool DropItem(LPOBJ lpObj, int map, int x, int y);
	bool DropInventoryItem(LPOBJ lpObj, int map, int x, int y);
	bool GetRandomItemDropLocation(int map, int* ox, int* oy, int tx, int ty, int count);

	// ===== XML DATA (EventTime cần đọc preview) =====
	std::vector<ITEM_BAG_XML_ALLOW> m_Allows;

	// ===== COMPAT OLD TXT API (ChaosBox/EventTime/old code) =====
	void SetInfo(ITEM_BAG_INFO info);
	ITEM_BAG_INFO* GetInfo(int index);
	int GetItemLevel(ITEM_BAG_INFO* lpInfo);
	int GetItemNewOption(ITEM_BAG_INFO* lpInfo);
	int GetItemNewOption_Mix(int index);
	int GetItemSetOption(ITEM_BAG_INFO* lpInfo);
	bool GetItem(LPOBJ lpObj, CItem* lpItem);

	int m_count; // old code uses this

private:
	// BagConfig
	char m_EventName[32];
	int  m_ItemRate;
	int  m_MoneyDrop;
	int  m_BagUseEffect;

	ITEM_BAG_XML_REWARD m_Reward;

	// compat old list
	ITEM_BAG_INFO m_BagInfo[MAX_BAG_ITEM];

private:
	// helpers
	bool CheckAllowForObj(const ITEM_BAG_XML_ALLOW& a, LPOBJ lpObj, int map) const;
	bool RollRate10000(int rate) const;
	int  RandRange(int minv, int maxv) const;

	bool DropByAllow(LPOBJ lpObj, const ITEM_BAG_XML_ALLOW& allow, int map, int x, int y);
	bool MakeItemFromXml(LPOBJ lpObj, const ITEM_BAG_XML_ITEM& xi, CItem& outItem);
	void SendCreateItem(LPOBJ lpObj, int map, int x, int y, CItem& item, int timeSeconds, int lock);

	bool GiveRewardCoins(LPOBJ lpObj);



private:
	int MakeExcellentOption_ByCount(int excCount);
	int MakeSetOption_LogicOld(int itemIndex, int setMode);
	void MakeSocketOptions(int itemIndex, int socketCount, BYTE SocketOption[MAX_SOCKET_OPTION]);

};

extern CItemBag gItemBag;