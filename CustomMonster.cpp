// CustomMonster.cpp: implementation of the CCustomMonster class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CustomMonster.h"
#include "DSProtocol.h"
#include "MemScript.h"
#include "Message.h"
#include "Monster.h"
#include "Notice.h"
#include "Util.h"
#include "Log.h"

CCustomMonster gCustomMonster;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCustomMonster::CCustomMonster() // OK
{
	this->m_CustomMonsterInfo.clear();
}

CCustomMonster::~CCustomMonster() // OK
{

}

void CCustomMonster::Load(char* path) // OK
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	this->m_CustomMonsterInfo.clear();

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			CUSTOM_MONSTER_INFO info;

			info.Index = lpMemScript->GetNumber();

			info.MapNumber = lpMemScript->GetAsNumber();

			info.MaxLife = lpMemScript->GetAsNumber();

			info.DamageMin = lpMemScript->GetAsNumber();

			info.DamageMax = lpMemScript->GetAsNumber();

			info.Defense = lpMemScript->GetAsNumber();

			info.AttackRate = lpMemScript->GetAsNumber();

			info.DefenseRate = lpMemScript->GetAsNumber();

			info.ExperienceRate = lpMemScript->GetAsNumber();

			info.KillMessage = lpMemScript->GetAsNumber();

			info.InfoMessage = lpMemScript->GetAsNumber();

			info.RewardValue1 = lpMemScript->GetAsNumber();

			info.RewardValue2 = lpMemScript->GetAsNumber();

			info.RewardValue3 = lpMemScript->GetAsNumber();

			info.RewardRateTop1 = lpMemScript->GetAsNumber();

			info.RewardRateTop2 = lpMemScript->GetAsNumber();

			info.RewardRateTop3 = lpMemScript->GetAsNumber();

			info.SummonMonster = lpMemScript->GetAsNumber();

			info.SummonMonsterCount = lpMemScript->GetAsNumber();

			info.SummonMonsterRate = lpMemScript->GetAsNumber();
#if(FIXDAME)
			info.DrawClient = lpMemScript->GetAsNumber();
#endif
			this->m_CustomMonsterInfo.push_back(info);
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CCustomMonster::SetCustomMonsterInfo(LPOBJ lpObj) // OK
{
	CUSTOM_MONSTER_INFO CustomMonsterInfo;

	if(this->GetCustomMonsterInfo(lpObj->Class,lpObj->Map,&CustomMonsterInfo) == 0)
	{
		return;
	}

	lpObj->Life = (float)((__int64)lpObj->Life*((CustomMonsterInfo.MaxLife==-1)?100:CustomMonsterInfo.MaxLife))/100;

	lpObj->MaxLife = (float)((__int64)lpObj->MaxLife*((CustomMonsterInfo.MaxLife==-1)?100:CustomMonsterInfo.MaxLife))/100;

	lpObj->ScriptMaxLife = (float)((__int64)lpObj->ScriptMaxLife*((CustomMonsterInfo.MaxLife==-1)?100:CustomMonsterInfo.MaxLife))/100;

	lpObj->PhysiDamageMin = ((__int64)lpObj->PhysiDamageMin*((CustomMonsterInfo.DamageMin==-1)?100:CustomMonsterInfo.DamageMin))/100;

	lpObj->PhysiDamageMax = ((__int64)lpObj->PhysiDamageMax*((CustomMonsterInfo.DamageMax==-1)?100:CustomMonsterInfo.DamageMax))/100;

	lpObj->Defense = ((__int64)lpObj->Defense*((CustomMonsterInfo.Defense==-1)?100:CustomMonsterInfo.Defense))/100;

	lpObj->AttackSuccessRate = ((__int64)lpObj->AttackSuccessRate*((CustomMonsterInfo.AttackRate==-1)?100:CustomMonsterInfo.AttackRate))/100;

	lpObj->DefenseSuccessRate = ((__int64)lpObj->DefenseSuccessRate*((CustomMonsterInfo.DefenseRate==-1)?100:CustomMonsterInfo.DefenseRate))/100;

	#if(GAMESERVER_UPDATE>=701)

	lpObj->ElementalDefense = ((__int64)lpObj->ElementalDefense*((CustomMonsterInfo.Defense==-1)?100:CustomMonsterInfo.Defense))/100;

	lpObj->ElementalDamageMin = ((__int64)lpObj->ElementalDamageMin*((CustomMonsterInfo.DamageMin==-1)?100:CustomMonsterInfo.DamageMin))/100;

	lpObj->ElementalDamageMax = ((__int64)lpObj->ElementalDamageMax*((CustomMonsterInfo.DamageMax==-1)?100:CustomMonsterInfo.DamageMax))/100;

	lpObj->ElementalAttackSuccessRate = ((__int64)lpObj->ElementalAttackSuccessRate*((CustomMonsterInfo.AttackRate==-1)?100:CustomMonsterInfo.AttackRate))/100;

	lpObj->ElementalDefenseSuccessRate = ((__int64)lpObj->ElementalDefenseSuccessRate*((CustomMonsterInfo.DefenseRate==-1)?100:CustomMonsterInfo.DefenseRate))/100;

	#endif
}
#if FIXDAME
inline int RoundFloatToInt(float value)
{
	return static_cast<int>(value + 0.5f); // Làm tròn về số nguyên gần nhất
}


void CCustomMonster::MonsterDieProc(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (!OBJECT_RANGE(lpObj->Index) || !OBJECT_RANGE(lpTarget->Index))
	{
		return;
	}

	CUSTOM_MONSTER_INFO CustomMonsterInfo;

	if (this->GetCustomMonsterInfo(lpObj->Class, lpObj->Map, &CustomMonsterInfo) == 0)
	{
		return;
	}

	// Lấy danh sách Top 3
	std::vector<std::pair<int, float>> topPlayers = gObjMonsterGetTopHitDamageUser(lpObj);

	if (topPlayers.empty()) // Không có người chơi nào
	{
		return;
	}

	if (CustomMonsterInfo.SummonMonster > 0)
	{
		int qtd = (CustomMonsterInfo.SummonMonsterCount > 0) ? CustomMonsterInfo.SummonMonsterCount : 1;

		for (int n = 0; n < qtd; n++)
		{
			int index = gObjAddMonster(lpObj->Map);

			if (OBJECT_RANGE(index) == 0)
			{
				return;
			}

			LPOBJ lpMonster = &gObj[index];

			int px = lpObj->X;
			int py = lpObj->Y;

			if (gObjGetRandomFreeLocation(lpObj->Map, &px, &py, 3, 3, 50) == 0)
			{
				return;
			}

			lpMonster->PosNum = -1;
			lpMonster->X = px;
			lpMonster->Y = py;
			lpMonster->TX = px;
			lpMonster->TY = py;
			lpMonster->OldX = px;
			lpMonster->OldY = py;
			lpMonster->StartX = px;
			lpMonster->StartY = py;
			lpMonster->Dir = 1;
			lpMonster->Map = lpObj->Map;
			lpMonster->MonsterDeleteTime = GetTickCount() + 1800000;

			if (gObjSetMonster(index, CustomMonsterInfo.SummonMonster) == 0)
			{
				gObjDel(index);
			}
		}
	}

	// Nếu không bật tính năng top damage, chỉ trao thưởng cho người kết liễu
	if (!CustomMonsterInfo.DrawClient)
	{
		//int aIndex = topPlayers[0].first;

		// Lấy theo cơ chế mặc định (không tính bảng topPlayers client gửi)
		int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpObj);

		if (OBJECT_RANGE(aIndex))
		{
			lpTarget = &gObj[aIndex];
		}

		char tmp[255];
		char tmp2[255];


		if (CustomMonsterInfo.InfoMessage != -1)
		{
			if (CustomMonsterInfo.RewardValue1 > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpTarget->Name, CustomMonsterInfo.RewardValue1);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardWC);
			}
			else if (CustomMonsterInfo.RewardValue2 > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpTarget->Name, CustomMonsterInfo.RewardValue2);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardWP);
			}
			else if (CustomMonsterInfo.RewardValue3 > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpTarget->Name, CustomMonsterInfo.RewardValue3);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardGP);
			}
			
		}

		if (CustomMonsterInfo.Index != 0 || CustomMonsterInfo.RewardValue1 != 0 || CustomMonsterInfo.RewardValue2 != 0 || CustomMonsterInfo.RewardValue3 != 0 )
		{
			GDSetCoinSend(lpTarget->Index, CustomMonsterInfo.RewardValue1, CustomMonsterInfo.RewardValue2, CustomMonsterInfo.RewardValue3, "CustomMonster");

			GDCustomMonsterRewardSaveSend(lpTarget->Index, lpObj->Class, lpObj->Map, 0, 0, 0);

			gLog.Output(LOG_WC_MONTER, "MONSTER CUSTOM, %s, %s, Monster %d, WC %d, WP %d, GP %d", lpTarget->Account, lpTarget->Name, CustomMonsterInfo.Index, CustomMonsterInfo.RewardValue1, CustomMonsterInfo.RewardValue2, CustomMonsterInfo.RewardValue3);
		}

		//GDSetCoinSend(lpTarget->Index, CustomMonsterInfo.RewardValue1, CustomMonsterInfo.RewardValue2, CustomMonsterInfo.RewardValue3, CustomMonsterInfo.RewardValue4, "CustomMonster");
		return;
	}


	for (size_t i = 0; i < topPlayers.size() && i < 3; ++i)
	{
		int aIndex = topPlayers[i].first;

		if (!OBJECT_RANGE(aIndex))
		{
			continue;
		}

		LPOBJ lpRewardTarget = &gObj[aIndex];

		float rateTop = (i == 0) ? CustomMonsterInfo.RewardRateTop1 :
			(i == 1) ? CustomMonsterInfo.RewardRateTop2 :
			CustomMonsterInfo.RewardRateTop3;

		// Chỉ fallback 100% khi *không cấu hình* (dùng -1 làm sentinel)
		// =0 nghĩa là *không thưởng*
		if (rateTop < 0) rateTop = 100;

		// (Tuỳ chọn) Clamp trên 100 để tránh nhập nhầm
		if (rateTop > 100) rateTop = 100;

		const int rewardWC = (CustomMonsterInfo.RewardValue1 > 0)
			? RoundFloatToInt((CustomMonsterInfo.RewardValue1 * (float)rateTop) / 100.0f) : 0;
		const int rewardWP = (CustomMonsterInfo.RewardValue2 > 0)
			? RoundFloatToInt((CustomMonsterInfo.RewardValue2 * (float)rateTop) / 100.0f) : 0;
		const int rewardGP = (CustomMonsterInfo.RewardValue3 > 0)
			? RoundFloatToInt((CustomMonsterInfo.RewardValue3 * (float)rateTop) / 100.0f) : 0;

		/*gLog.Output(LOG_WC_MONTER, "DEBUG: TOP %d - %s nhận WC: %d, WP: %d, GP: %d, RUUD: %d",
			i + 1, lpRewardTarget->Name, rewardWC, rewardWP, rewardGP, rewardRUUD);*/


		char tmp[255];
		char tmp2[255];


		if (CustomMonsterInfo.InfoMessage != -1)
		{
			if (rewardWC > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpRewardTarget->Name, rewardWC);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardWC);
			}
			else if (rewardWP > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpRewardTarget->Name, rewardWP);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardWP);
			}
			else if (rewardGP > 0 && CustomMonsterInfo.KillMessage != -1)
			{
				wsprintf(tmp, gMessage.GlobalText(CustomMonsterInfo.KillMessage), lpRewardTarget->Name, rewardGP);
				//GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, tmp);
				//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(CustomMonsterInfo.KillMessage), i + 1, lpRewardTarget->Name, rewardGP);
			}
			
		}

		if (CustomMonsterInfo.Index != 0 || rewardWC != 0 || rewardWP != 0 || rewardGP != 0 )
		{
			GDSetCoinSend(lpRewardTarget->Index, rewardWC, rewardWP, rewardGP, "CustomMonster");

			GDCustomMonsterRewardSaveSend(lpRewardTarget->Index, lpObj->Class, lpObj->Map, 0, 0, 0);

			gLog.Output(LOG_WC_MONTER, "MONSTER CUSTOM, %s, %s,[TOP %d] Monster %d, WC %d, WP %d, GP %d", lpRewardTarget->Account, lpRewardTarget->Name, CustomMonsterInfo.Index, rewardWC, rewardWP, rewardGP);
		}
	}


}
#else
void CCustomMonster::MonsterDieProc(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	CUSTOM_MONSTER_INFO CustomMonsterInfo;

	if(this->GetCustomMonsterInfo(lpObj->Class,lpObj->Map,&CustomMonsterInfo) == 0)
	{
		return;
	}

	int aIndex = gObjMonsterGetTopHitDamageUser(lpObj);

	if(OBJECT_RANGE(aIndex) != 0)
	{
		lpTarget = &gObj[aIndex];
	}

	if(CustomMonsterInfo.KillMessage != -1)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0,gMessage.GlobalText(CustomMonsterInfo.KillMessage),lpTarget->Name);
	}

	if(CustomMonsterInfo.InfoMessage != -1)
	{
		gNotice.GCNoticeSend(lpTarget->Index,1,0,0,0,0,0,gMessage.GlobalText(CustomMonsterInfo.InfoMessage),CustomMonsterInfo.RewardValue1,CustomMonsterInfo.RewardValue2);
	}

	if(CustomMonsterInfo.RewardValue1 != -1 && CustomMonsterInfo.RewardValue2 != -1)
	{
		GDCustomMonsterRewardSaveSend(lpTarget->Index,lpObj->Class,lpObj->Map,CustomMonsterInfo.RewardValue1,CustomMonsterInfo.RewardValue2);
	}

	if(CustomMonsterInfo.SummonMonster > 0 && (GetLargeRand()%100) < CustomMonsterInfo.SummonMonsterRate)
	{
		int qtd = (CustomMonsterInfo.SummonMonsterCount > 0) ? CustomMonsterInfo.SummonMonsterCount : 1;

		for(int n=0;n < qtd;n++)
		{
			int index = gObjAddMonster(lpObj->Map);

			if(OBJECT_RANGE(index) == 0)
			{
				return;
			}

			LPOBJ lpMonster = &gObj[index];

			int px = lpObj->X;
			int py = lpObj->Y;

			if(gObjGetRandomFreeLocation(lpObj->Map,&px,&py,3,3,50) == 0)
			{
				return;
			}

			lpMonster->PosNum = -1;
			lpMonster->X = px;
			lpMonster->Y = py;
			lpMonster->TX = px;
			lpMonster->TY = py;
			lpMonster->OldX = px;
			lpMonster->OldY = py;
			lpMonster->StartX = px;
			lpMonster->StartY = py;
			lpMonster->Dir = 1;
			lpMonster->Map = lpObj->Map;
			lpMonster->MonsterDeleteTime = GetTickCount()+1800000;

			if(gObjSetMonster(index,CustomMonsterInfo.SummonMonster) == 0)
			{
				gObjDel(index);
			}
		}
	}
}
#endif
long CCustomMonster::GetCustomMonsterExperienceRate(int index,int map) // OK
{
	CUSTOM_MONSTER_INFO CustomMonsterInfo;

	if(this->GetCustomMonsterInfo(index,map,&CustomMonsterInfo) == 0)
	{
		return 100;
	}
	else
	{
		return ((CustomMonsterInfo.ExperienceRate==-1)?100:CustomMonsterInfo.ExperienceRate);
	}
}

long CCustomMonster::GetCustomMonsterMasterExperienceRate(int index,int map) // OK
{
	CUSTOM_MONSTER_INFO CustomMonsterInfo;

	if(this->GetCustomMonsterInfo(index,map,&CustomMonsterInfo) == 0)
	{
		return 100;
	}
	else
	{
		return ((CustomMonsterInfo.ExperienceRate==-1)?100:CustomMonsterInfo.ExperienceRate);
	}
}

bool CCustomMonster::GetCustomMonsterInfo(int index,int map,CUSTOM_MONSTER_INFO* lpInfo) // OK
{
	for(std::vector<CUSTOM_MONSTER_INFO>::iterator it=this->m_CustomMonsterInfo.begin();it != this->m_CustomMonsterInfo.end();it++)
	{
		if(it->Index == index && (it->MapNumber == -1 || it->MapNumber == map))
		{
			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}


int CCustomMonster::GetCoin(int Type, int Boss)
{
	for (std::vector<CUSTOM_MONSTER_INFO>::iterator it = this->m_CustomMonsterInfo.begin(); it != this->m_CustomMonsterInfo.end(); it++)
	{
		if (it->Index == Boss)
		{
			int reward = 0;
			switch (Type)
			{
			case 0:
				reward = it->RewardValue1;
				break;
			case 1:
				reward = it->RewardValue2;
				break;
			case 2:
				reward = it->RewardValue3;
				break;
			default:
				return 0;
			}
			return (reward > 0) ? reward : 0;
		}
	}

	return 0;
}
#if(FIXDAME)

bool CCustomMonster::GetCustomMonsterInfo2(int index, int map, CUSTOM_MONSTER_INFO* lpInfo) // OK
{
	for (std::vector<CUSTOM_MONSTER_INFO>::iterator it = this->m_CustomMonsterInfo.begin(); it != this->m_CustomMonsterInfo.end(); it++)
	{
		if (it->Index == index && (it->MapNumber == -1 || it->MapNumber == map) && it->DrawClient == 1)
		{

			(*lpInfo) = (*it);
			return 1;
		}
	}

	return 0;
}
#endif