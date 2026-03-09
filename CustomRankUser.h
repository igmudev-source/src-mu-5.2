#ifndef _CUSTOM_RANK_USER_H
#define _CUSTOM_RANK_USER_H
// ---
#include "Protocol.h"
// ---
#define MAX_RANK_USER  50
// ---
struct CUSTOM_RANK_USER_DATA
{
	void Clear() // OK
	{
		memset(this->m_Name, 0, sizeof(this->m_Name));
		this->m_iResetMin = 0;
		this->m_iResetMax = 0;
		this->m_Coin1 = 0;
		this->m_Coin2 = 0;
		this->m_Coin3 = 0;
	}
	char m_Name[32];
	int  m_iResetMin;
	int  m_iResetMax;
	int  m_Coin1;
	int  m_Coin2;
	int  m_Coin3;
};
// ---
struct PMSG_CUSTOM_RANKUSER
{
#if(FIX_CUSTOMRANKUSER)
	PSWMSG_HEAD h;
#else
	PSBMSG_HEAD h;
#endif
	char szName[20];
	int iIndex;
	int iLevel;
	int iReset;
	int iMReset;
	int iKills;
	int iDeads;
	int iFor;
	int iEne;
	int iAgi;
	int iVit;
	int iCom;
	int iClasse;
	int  TeamTM;
	int  PointTM;
#if(BUOCCHAN)
	int HoaVan;
#endif
#if(DANH_HIEU_NEW)
	int iDanhHieu;
#endif
#if(QUAN_HAM_NEW)
	int iQuanHam;
#endif
#if (IPBONUS)
	int iIPBonus;
	char iIPNOTE[50];
#endif
#if (XT_VIP_CHAR)
	WORD mLvVIPChar;
#endif
	int iVip;
	int iRank;
	
};
// ---
class CCustomRankUser
{
public:
	void Load(char* path);
	void GCReqRankLevelUser(int aIndex, int aTargetIndex);
	// ---
	int GetRankIndex(int aIndex);
	void CheckUpdate(LPOBJ lpObj);

private:
	int m_count;
	// ---
	CUSTOM_RANK_USER_DATA m_Data[MAX_RANK_USER];
};
extern CCustomRankUser gCustomRankUser;
// ---
#endif