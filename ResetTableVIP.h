// ResetTableVIP.h: interface for the CResetTableVIP class.
//
//////////////////////////////////////////////////////////////////////
#define CB_AUTORESETINFO			1
#pragma once

#include "User.h"
#define RESET_THUONG_FLAG 0x01  // 1
#define RESET_VIP_FLAG    0x02  // 2
#define RELIFE_FLAG       0x04  // 4
#if(CB_AUTORESETINFO)

struct VNGUYENLIEUITEM_DATA
{
	int Nhom;
	int SL;
	int Type;
	int IndexItem;
	int Level;
	int Skill;
	int Luck;
	int Option;
	int ExlOp;
};

struct MESSAGE_INFO_RSVIP
{
	int Index;
	char Message[256];
};



struct AutoResetVIPInfo
{
	int MinReset;
	int MaxReset;
	int LevelReset[MAX_ACCOUNT_LEVEL];
	int PointReset[MAX_ACCOUNT_LEVEL];
	int PointResetDL[MAX_ACCOUNT_LEVEL];
	int Zen;
	int WC;
	int WP;
	int GP;
	int CheckCode;
	std::vector<VNGUYENLIEUITEM_DATA> m_ItemCheck;

	// ====== THÊM MỚI: Thưởng mốc reset ======
	int BonusZen;  // thưởng Zen
	int BonusWC;   // thưởng WC (Coin1)
	int BonusWP;   // thưởng WP (Coin2)
	int BonusGP;   // thưởng GP (Coin3)
	int BonusBag;   // thưởng GP (Coin3)
};
class CResetTableVIP
{
public:
	CResetTableVIP();
	virtual ~CResetTableVIP();
	void Load(char* path);
	int GetResetLevel(LPOBJ lpObj);
	int GetResetMoney(LPOBJ lpObj);
	int GetResetPoint(LPOBJ lpObj);
	int GetResetPointDL(LPOBJ lpObj);
	int GetResetPointKeep(LPOBJ lpObj);
	int GetResetPointKeepDL(LPOBJ lpObj);
	//
	int GetStatusCheckCode(LPOBJ lpObj);
	void SendInfoReset(LPOBJ lpObj);
	//
	std::map<int, MESSAGE_INFO_RSVIP> m_MessageInfoBP;
	char* GetMessage(int index);
	bool CheckItemNguyenLieu(LPOBJ lpObj, std::vector<VNGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem = 0);
	bool AutoResetVIPEnable;
	bool AutoResetVIPType;
	AutoResetVIPInfo* GetInfoAutoReset(LPOBJ lpObj);
	std::vector<AutoResetVIPInfo> m_AutoResetVIPInfo;
	bool KiemTraDieuKienReset(LPOBJ lpObj, bool ClearNguyenLieu = 0);
};

extern CResetTableVIP gResetTableVip;
#endif