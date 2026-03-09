// ResetTableVIP.h: interface for the CAutoRelifeInfo class.
//
//////////////////////////////////////////////////////////////////////
#define CB_AUTORESETINFO			1
#pragma once
#if(CB_AUTORESETINFO)

//struct VNGUYENLIEUITEM_DATA
//{
//	int Nhom;
//	int SL;
//	int Type;
//	int IndexItem;
//	int Level;
//	int Skill;
//	int Luck;
//	int Option;
//	int ExlOp;
//};

//struct MESSAGE_INFO_RSVIP
//{
//	int Index;
//	char Message[256];
//};



struct AutoRelifeInfo
{
	int MinReset;
	int MaxReset;
	int ResetRelifes[MAX_ACCOUNT_LEVEL];
	int PointRelifes[MAX_ACCOUNT_LEVEL];
	int PointRelifesDL[MAX_ACCOUNT_LEVEL];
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
class CAutoRelifeInfo
{
public:
	CAutoRelifeInfo();
	virtual ~CAutoRelifeInfo();
	void Load(char* path);
	int GetResetLevel(LPOBJ lpObj);
	int GetResetMoney(LPOBJ lpObj);
	int GetResetPoint(LPOBJ lpObj);
	int GetRelifePointAdd(LPOBJ lpObj);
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
	bool AutoRelifeEnable;
	bool AutoRelifeType;
	AutoRelifeInfo* GetInfoAutoReset(LPOBJ lpObj);
	std::vector<AutoRelifeInfo> m_AutoRelifeInfo;
	bool KiemTraDieuKienReset(LPOBJ lpObj, bool ClearNguyenLieu = 0);
};

extern CAutoRelifeInfo gRelifes;
#endif