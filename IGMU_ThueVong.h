#pragma once
#if(BUOCCHAN)
#include "Protocol.h"

struct THUE_VONG_DATA
{
	int		Id;
	int		Skin;
	int		AddPower;
	int		CheckBuy;

	int		Zen;
	int		WC;
	int		WP;
	int		GP;
	int		Power;
	int		CongHien;

	BYTE IndexNguyenLieu;
	BYTE	TypeOp[4];
	DWORD  ValueOp[4];
};

struct PMSG_THUE_VONG_RECV
{
	PBMSG_HEAD2_Origin h;
	BYTE Type;
	int  Value;
};

struct PMSG_THUE_VONG_SEND
{
	PBMSG_HEAD2_Origin h;
	int				Skin;
	THUE_VONG_DATA	Data;
};

struct XTCUSTOM_LOAD_COUNT1
{
	PSWMSG_HEAD header;
	int aIndex;
	int count;
};

struct GSSENDDS_GETLISTISBUYFLAGNEW
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int aIndex;
};

struct BCUSTOM_FLAGNEW_DATA
{
	int SkinIndex;
	int StatusBuy;
};

class cThueVong
{
public:
	cThueVong();
	~cThueVong();
	void GDGetListBuy(int Index);
	bool UpdateListSkinBuy(int aIndex, int SkinIndex);
	void RecvGDGetListBuy(XTCUSTOM_LOAD_COUNT1* lpMsg);
	bool CheckSkinIsBuy(int Index, int SkinIndex);
	void GDSaveSkinBuy(int aIndex, int SkinIndex);
	void LoadXML(char* FilePath);
	void CGRequestRecv(BYTE* a, int aIndex);
	void GCInfoSend(int a, int aIndex, bool changeskin = true);
	void BuyProc(int a, int aIndex);
	void SkinState(bool state, int aIndex);
	void OnLogin(int aIndex);
	void CharacterCalc(int aIndex, bool flag);
	THUE_VONG_DATA* FindSkin(int id);
	std::vector<THUE_VONG_DATA> m_Data;
	CACHE_DATA_NGUYEN_LIEU* GetNhomNguyenLieu(int index);
	bool CheckItemNguyenLieu(LPOBJ lpObj, std::vector<CACHE_NGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem);
	int BonusPlus;
private:
	std::map<int, CACHE_DATA_NGUYEN_LIEU> m_DataNguyenLieu;
	
};

extern cThueVong ThueVong;
#endif
