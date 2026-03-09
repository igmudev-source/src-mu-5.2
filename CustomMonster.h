// CustomMonster.h: interface for the CCustomMonster class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"

struct CUSTOM_MONSTER_INFO
{
	int Index;
	int MapNumber;
	int MaxLife;
	int DamageMin;
	int DamageMax;
	int Defense;
	int AttackRate;
	int DefenseRate;
	int ExperienceRate;
	int KillMessage;
	int InfoMessage;
	int RewardValue1;
	int RewardValue2;
	int RewardValue3;
	int SummonMonster;
	int SummonMonsterCount;
	int SummonMonsterRate;
#if(FIXDAME)
	int DrawClient;
#endif
	int RewardRateTop1;
	int RewardRateTop2;
	int RewardRateTop3;
};

class CCustomMonster
{
public:
	CCustomMonster();
	virtual ~CCustomMonster();
	void Load(char* path);
	void SetCustomMonsterInfo(LPOBJ lpObj);
	void MonsterDieProc(LPOBJ lpObj,LPOBJ lpTarget);
	long GetCustomMonsterExperienceRate(int index,int map);
	long GetCustomMonsterMasterExperienceRate(int index,int map);
	bool GetCustomMonsterInfo(int index,int map,CUSTOM_MONSTER_INFO* lpInfo);
	int GetCoin(int Type, int Boss);
#if(FIXDAME)
	bool GetCustomMonsterInfo2(int index, int map, CUSTOM_MONSTER_INFO* lpInfo);
#endif
private:
	std::vector<CUSTOM_MONSTER_INFO> m_CustomMonsterInfo;
};

extern CCustomMonster gCustomMonster;
