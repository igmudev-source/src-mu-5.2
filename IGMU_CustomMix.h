#pragma once

#include "User.h"
#include "Protocol.h"
#if(IGMU_CUSTOMMIXV1)
//**********************************************//
//************ GameServer -> Client ************//
//**********************************************//



struct REQITEMMIX_DATA
{
	int SubMix;
	int IndexItemMin;
	int IndexItemMax;
	int Count;
	char Name[128];
	int MinLevel;
	int MaxLevel;
	int Dur;
	int MinOpt;
	int NeedLuck;
	int NeedSkill;
	int NeedExl;
	int NeedAnc;
	int Need380;
	int NeedHarmory;
	int	ItemChinh;
	
};


struct MESSAGE_MIX
{
	int Index;
	char Message[256];
};

struct SUCCESSMIX_DATA
{
	int SubMix;
	int IndexItem;
	int Dur;
	int Time;
	int RateLevel;
	int RateSkill;
	int RateLuck;
	int RateOpt;
	int RateExc;
	int RateSet;
	int IntRanomExl;
	int SuccessRate;
};



struct ListMixItem_Send
{
	short m_sTypeMin;
	short m_sTypeMax;
	int m_iLevelMin;
	int m_iLevelMax;
	int m_iOptionMin;
	int m_iOptionMax;
	int m_iDurabilityMin;
	int m_iDurabilityMax;
	int m_iCountMin;
	int m_iCountMax;
	DWORD m_dwSpecialItem;
};

enum _SPECIAL_ITEM_RECIPE_
{
	RCP_SP_EXCELLENT = 1,   // 00001
	RCP_SP_ADD380ITEM = 2,   // 00010
	RCP_SP_SETITEM = 4,   // 00100
	RCP_SP_HARMONY = 8,   // 01000
	RCP_SP_SOCKETITEM = 16   // 10000
};


struct MIXGROUP_DATA
{
	int Index;
	int MixIndex;
	char Name[128];
	int FakeRate;
	WORD Rate[MAX_ACCOUNT_LEVEL];
	int ZenMix;
	int m_iMixName[3];
	int m_iMixDesc[3];
	int m_iMixAdvice[3];
	int FailType;
	int KeepOption;
	
	std::vector<REQITEMMIX_DATA> mReqItemMix;
	std::vector<SUCCESSMIX_DATA> mSuccessItemMix;
};

struct COUNTLIST_MIX
{
	PSWMSG_HEAD header;
	int Count;
	int m_iMixID;
	int m_iMixName[3];
	int m_iMixDesc[3];
	int m_iMixAdvice[3];
	DWORD m_dwRequiredZen;
	int m_iSuccessRate;
	int m_iNumMixSoruces;
	
};



class CIGMUCustomMix
{
public:
	CIGMUCustomMix();
	virtual ~CIGMUCustomMix();
	void Load(char* path);
	void CheckItemIsChaosBox(int aIndex);
	int getNumberOfExcOptions(int checksum);
	void ClearIndex(LPOBJ lpObj);
	void SendListGroupMix(int aIndex);
	void CustomItemMix(LPOBJ lpObj, int HeadCode);
	int GetChaosBoxItemCount(LPOBJ lpObj, int MinIndex,int MaxIndex, int MinLevel, int MaxLevel, int Dur, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl, int NeedAnc,int Need380 , int NeedHarmory);
private:
	std::map<int, MIXGROUP_DATA> mMixGroupData;
	char* GetMessage(int index);
	std::map<int, MESSAGE_MIX> m_MessageInfo;
};

extern CIGMUCustomMix gIGMU_CustomMix;
#endif