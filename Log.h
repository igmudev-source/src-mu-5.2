// Log.h: interface for the CLog class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#define MAX_LOG 50

enum eLogType
{
	LOG_GENERAL = 0,
	LOG_CHAT = 1,
	LOG_COMMAND = 2,
	LOG_TRADE = 3,
	LOG_CONNECT = 4,
	LOG_HACK = 5,
	LOG_CASH_SHOP = 6,
	LOG_CHAOS_MIX = 7,
	LOG_PLAYER_ITEM,
	LOG_BANK_JEWEL,
	LOG_CongHuong,
	LOG_QUYDOI,
	LOG_DiemDanh,
	LOG_DameBoss,
	LOG_WC_MONTER,
	LOG_ITEMBAG,
	LOG_USE_JEWEL,
	LOG_SELL_EXL,
	LOG_Coin,
	LOG_SELL_SHOP,
	LOG_BUY_SHOP,
	LOG_DROP,
	LOG_GRAND_RESET,
	LOG_SMITHITEM,
	LOG_CreateItem,
	LOG_InsertItem,
	LOG_ChoTroi,
	LOG_DanhHieu,
	LOG_QuanHam,
	LOG_Quest,
	LOG_IPBONUS,
	LOG_GET_ITEM,
	LOG_CustomShop,
	LOG_GuildUpgrade,
};

struct LOG_INFO
{
	BOOL Active;
	char Directory[256];
	int Day;
	int Month;
	int Year;
	char Filename[256];
	HANDLE File;
};

class CLog
{
public:
	CLog();
	virtual ~CLog();
	void AddLog(BOOL active,char* directory);
	void Output(eLogType type,char* text,...);
private:
	LOG_INFO m_LogInfo[MAX_LOG];
	int m_count;
};

extern CLog gLog;
