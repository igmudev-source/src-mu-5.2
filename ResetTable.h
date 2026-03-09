// ResetTable.h: interface for the CResetTable class.
//
//////////////////////////////////////////////////////////////////////
#pragma once

#include "User.h"
#if(CB_AUTORESETINFO)

struct NGUYENLIEUITEM_DATA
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

struct MESSAGE_INFO_RS
{
	int Index;
	char Message[256];
};



struct AutoResetThuongInfo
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
	std::vector<NGUYENLIEUITEM_DATA> m_ItemCheck;

	// ====== THÊM MỚI: Thưởng mốc reset ======
	int BonusZen;  // thưởng Zen
	int BonusWC;   // thưởng WC (Coin1)
	int BonusWP;   // thưởng WP (Coin2)
	int BonusGP;   // thưởng GP (Coin3)
	int BonusBag;   // thưởng GP (Coin3)
};
class CResetTable
{
public:
	CResetTable();
	virtual ~CResetTable();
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
	std::map<int, MESSAGE_INFO_RS> m_MessageInfoBP;
	char* GetMessage(int index);
	bool CheckItemNguyenLieu(LPOBJ lpObj, std::vector<NGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem = 0);
	bool AutoResetThuongEnable;
	bool AutoResetThuongType;
	AutoResetThuongInfo* GetInfoAutoReset(LPOBJ lpObj);
	std::vector<AutoResetThuongInfo> m_AutoResetThuongInfo;
	bool KiemTraDieuKienReset(LPOBJ lpObj, bool ClearNguyenLieu = 0);
};

extern CResetTable gResetTable;
#endif
