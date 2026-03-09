#include "user.h"
#include "Protocol.h"
#pragma once


// -------------------------------------------------------------------------------
struct BUY_QUAN_HAM_REQ
{
	PSBMSG_HEAD h;
	int			Number;
};
#if(QUAN_HAM_NEW == 1)
struct QUAN_HAM_INFO
{
	int	QH_minlv;
	int	QH_maxlv;
	int QH_Level;
	int QH_AddPower;

	BYTE IndexNguyenLieu;
	BYTE	TypeOp[5];
	DWORD  ValueOp[5];
};


// -------------------------------------------------------------------------------

void RegDataSendQH(int aIndex, int TargetRank = -1);

class QuanHam
{
public:
	// ----
	QuanHam();
	virtual ~QuanHam();
	// ----
	void		BUY_QUAN_HAM(LPOBJ lpObj, BUY_QUAN_HAM_REQ* aRecv);
	// ----
	void		QUAN_HAM_OPTION(LPOBJ lpObj, bool flag);
	// ----
	void	    Load();
	void	Init();

	int MONSTER_ID_01;

	int GetCoint(LPOBJ lpObj, int TypeCoin = 1);


	int GetPower(LPOBJ lpObj);
	int GetCH(LPOBJ lpObj);
	int GetAddPower(LPOBJ lpObj);


	int GetMinLv(LPOBJ lpObj);
	int GetMaxLv(LPOBJ lpObj);


	int Level(LPOBJ lpObj);
	// ----
	char TitleCheck[64];
	char TitleCheck1[64];
	char TitleCheck2[64];
	char TitleCheck3[64];

	void GC_CongHienRecv(LPOBJ lpObj, PMSG_CONG_HIEN_REQ* lpMsg);

	int m_ActiveExchange;
	QUAN_HAM_INFO m_QuanHam;
	void QuanHam::LoadXML(char* FilePath); // OK
	CACHE_DATA_NGUYEN_LIEU* GetNhomNguyenLieu(int index);
	int GetIndexNguyenLieu(LPOBJ lpObj);
	int GetNumbInfoQuanHam(int LvDanhHieu);
	QUAN_HAM_INFO* GetInfoQuanHam(int LvDanhHieu);
	bool CheckItemNguyenLieu(LPOBJ lpObj, std::vector<CACHE_NGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem);
private:
	std::vector<QUAN_HAM_INFO> m_QuanHamInfo;
	std::map<int, CACHE_DATA_NGUYEN_LIEU> m_DataNguyenLieu;
}; 
extern QuanHam gQuanHam;
#endif

// -------------------------------------------------------------------------------