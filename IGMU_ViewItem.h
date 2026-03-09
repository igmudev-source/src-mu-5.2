#pragma once

#include "Protocol.h"


struct DATA_VIEWCHAR
{
	PSWMSG_HEAD header;
	char NameChar[11];
	char GuildName[11];
	BYTE GuildMark[32];
	DWORD Point[5];
	BYTE Class;
	BYTE Item[MAX_EQUIPMENT_INDEX][16];
	BYTE Lock[MAX_EQUIPMENT_INDEX];
	bool ShowStats;
};


struct REQUESTINFO_VIEWCHAR
{
	PSBMSG_HEAD header; // C3:F3:03
	char NameChar[11];
};


class cViewCharItems
{
public:
	cViewCharItems();
	~cViewCharItems();

	void NhanThongTinViewChar(REQUESTINFO_VIEWCHAR* lpMsg, int aIndex);
private:
	bool enabled;
	bool showHarmonyOpt;
	bool showSocketOpt;
	int  zenCost;
	int  WcoinCost;
	bool ShowStats;
};

extern cViewCharItems ViewCharItems;
