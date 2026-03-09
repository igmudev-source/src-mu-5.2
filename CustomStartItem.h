// CustomStartItem.h: interface for the CustomStartItem class.
//
//////////////////////////////////////////////////////////////////////

#pragma once
#include "Protocol.h"
#include "ObjectManager.h"

#define MAX_CLASS 15


struct CUSTOM_START_ITEM_INFO
{
	int ItemIndex;
	int ItemLevel;
	int ItemDurability;
	int ItemSkill;
	int ItemLuck;
	int ItemOption;
	int ItemExcellent;
	int ItemAncient;
	int ItemJOH;
	int ItemOpEx;
	int ItemSocket1;
	int ItemSocket2;
	int ItemSocket3;
	int ItemSocket4;
	int ItemSocket5;
	int	ItemTime;
	int	lock;
};

struct CustomStartItem_INFO
{
	int Class;
	std::vector<CUSTOM_START_ITEM_INFO> ItemStart;
};

struct CUSTOM_START_BUFF_INFO
{
	int Type;
	int Effect;
	int Power1;
	int Power2;
	int Time;
};

struct CustomStartBuff_INFO
{
	int Class;
	std::vector<CUSTOM_START_BUFF_INFO> BuffStart;
};

struct SDHP_STARTITEM_SAVE_SEND
{
	PSBMSG_HEAD header; // C1:42
	WORD index;
	char name[11];
	int GiftItem;
};

class CCustomStartItem
{

public:
	CCustomStartItem();
	virtual ~CCustomStartItem();
	void Init();
	void Load(char* path);
	void SetBuffs(CustomStartBuff_INFO buffs);
	bool CheckSkillEffect(int m_index);
	void GiftItem(LPOBJ lpObj);
	void DGStartItemSaveSend(int aIndex);
public:
	CustomStartItem_INFO m_CustomStartItemInfo[MAX_CLASS];
	CustomStartBuff_INFO m_CustomStartBuffInfo[MAX_CLASS];
};

extern CCustomStartItem gCustomStartItem;
