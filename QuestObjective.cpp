// QuestObjective.cpp: implementation of the CQuestObjective class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "QuestObjective.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "MemScript.h"
#include "Monster.h"
#include "Notice.h"
#include "Party.h"
#include "Quest.h"
#include "Util.h"

#define QUEST_DROP_DEBUG 0 // =0 để tắt log, =1 để bật log chi tiết


CQuestObjective gQuestObjective;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CQuestObjective::CQuestObjective() // OK
{
	this->m_count = 0;
}

CQuestObjective::~CQuestObjective() // OK
{

}

void CQuestObjective::Load(char* path) // OK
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

	this->m_count = 0;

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

			QUEST_OBJECTIVE_INFO info;

			memset(&info,0,sizeof(info));

			info.Number = lpMemScript->GetNumber();

			info.Type = lpMemScript->GetAsNumber();

			info.Index = lpMemScript->GetAsNumber();

			info.Value = lpMemScript->GetAsNumber();

			info.Level = lpMemScript->GetAsNumber();

			info.Option1 = lpMemScript->GetAsNumber();

			info.Option2 = lpMemScript->GetAsNumber();

			info.Option3 = lpMemScript->GetAsNumber();

			info.NewOption = lpMemScript->GetAsNumber();

			info.DropMinLevel = lpMemScript->GetAsNumber();

			info.DropMaxLevel = lpMemScript->GetAsNumber();

			info.ItemDropRate = lpMemScript->GetAsNumber();

			info.RequireIndex = lpMemScript->GetAsNumber();

			info.RequireState = lpMemScript->GetAsNumber();

			for(int n=0;n < MAX_CLASS;n++){info.RequireClass[n] = lpMemScript->GetAsNumber();}

			this->SetInfo(info);
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CQuestObjective::SetInfo(QUEST_OBJECTIVE_INFO info) // OK
{
	if(this->m_count < 0 || this->m_count >= MAX_QUEST_OBJECTIVE)
	{
		return;
	}

	this->m_QuestObjectiveInfo[this->m_count++] = info;
}

QUEST_OBJECTIVE_INFO* CQuestObjective::GetInfo(int index) // OK
{
	if(index < 0 || index >= this->m_count)
	{
		return 0;
	}

	return &this->m_QuestObjectiveInfo[index];
}

int CQuestObjective::GetQuestObjectiveCount(LPOBJ lpObj,QUEST_OBJECTIVE_INFO* lpInfo) // OK
{
	if(lpInfo->Type == QUEST_OBJECTIVE_NONE)
	{
		return 0;
	}

	if(lpInfo->Type == QUEST_OBJECTIVE_ITEM)
	{
		return gItemManager.GetInventoryItemCount(lpObj,lpInfo->Index,lpInfo->Level);
	}

	if(lpInfo->Type == QUEST_OBJECTIVE_MONEY)
	{
		return lpObj->Money;
	}

	if(lpInfo->Type == QUEST_OBJECTIVE_MONSTER)
	{
		return this->GetQuestObjectiveKillCount(lpObj,lpInfo);
	}

	return 0;
}

int CQuestObjective::GetQuestObjectiveKillCount(LPOBJ lpObj,QUEST_OBJECTIVE_INFO* lpInfo) // OK
{
	if(lpObj->QuestKillCountIndex != lpInfo->RequireIndex)
	{
		return 0;
	}

	if(lpObj->QuestKillCount[lpInfo->Number].MonsterClass != lpInfo->Index)
	{
		return 0;
	}

	return lpObj->QuestKillCount[lpInfo->Number].KillCount;
}

bool CQuestObjective::CheckQuestObjectiveRequisite(LPOBJ lpObj,QUEST_OBJECTIVE_INFO* lpInfo) // OK
{
	if(lpInfo->RequireIndex != -1 && gQuest.CheckQuestListState(lpObj,lpInfo->RequireIndex,lpInfo->RequireState) == 0)
	{
		return 0;
	}

	if(lpInfo->RequireClass[lpObj->Class] == 0 || lpInfo->RequireClass[lpObj->Class] > (lpObj->ChangeUp+1))
	{
		return 0;
	}

	return 1;
}

bool CQuestObjective::CheckQuestObjective(LPOBJ lpObj,int QuestIndex) // OK
{
	for(int n=0;n < this->m_count;n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if(lpInfo == 0)
		{
			continue;
		}

		if(lpInfo->RequireIndex != QuestIndex)
		{
			continue;
		}

		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
		{
			continue;
		}

		if(this->GetQuestObjectiveCount(lpObj,lpInfo) < lpInfo->Value)
		{
			return 0;
		}
	}

	return 1;
}

bool CQuestObjective::CheckQuestObjectiveItemCount(LPOBJ lpObj,int ItemIndex,int ItemLevel) // OK
{
	for(int n=0;n < this->m_count;n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if(lpInfo == 0)
		{
			continue;
		}

		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
		{
			continue;
		}

		if(lpInfo->Type != QUEST_OBJECTIVE_ITEM)
		{
			continue;
		}

		if(lpInfo->Index == ItemIndex && lpInfo->Level == ItemLevel && lpInfo->Value <= this->GetQuestObjectiveCount(lpObj,lpInfo))
		{
			return 0;
		}
	}

	return 1;
}

void CQuestObjective::AddQuestObjectiveKillCount(LPOBJ lpObj,QUEST_OBJECTIVE_INFO* lpInfo) // OK
{
	if(lpObj->QuestKillCountIndex != lpInfo->RequireIndex)
	{
		return;
	}

	if(lpObj->QuestKillCount[lpInfo->Number].MonsterClass != lpInfo->Index)
	{
		return;
	}

	lpObj->QuestKillCount[lpInfo->Number].KillCount++;
}

void CQuestObjective::InitQuestObjectiveKillCount(LPOBJ lpObj,int QuestIndex) // OK
{
	for(int n=0;n < this->m_count;n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if(lpInfo == 0)
		{
			continue;
		}

		if(lpInfo->RequireIndex != QuestIndex)
		{
			continue;
		}

		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
		{
			continue;
		}

		if(lpInfo->Type != QUEST_OBJECTIVE_MONSTER)
		{
			continue;
		}

		lpObj->QuestKillCountIndex = QuestIndex;

		lpObj->QuestKillCount[lpInfo->Number].MonsterClass = lpInfo->Index;

		lpObj->QuestKillCount[lpInfo->Number].KillCount = 0;
	}
}

void CQuestObjective::RemoveQuestObjective(LPOBJ lpObj,int QuestIndex) // OK
{
	for(int n=0;n < this->m_count;n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if(lpInfo == 0)
		{
			continue;
		}

		if(lpInfo->RequireIndex != QuestIndex)
		{
			continue;
		}

		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
		{
			continue;
		}

		if(lpInfo->Type == QUEST_OBJECTIVE_NONE)
		{
			continue;
		}

		if(lpInfo->Type == QUEST_OBJECTIVE_ITEM)
		{
			gItemManager.DeleteInventoryItemCount(lpObj,lpInfo->Index,lpInfo->Level,lpInfo->Value);
			continue;
		}

		if(lpInfo->Type == QUEST_OBJECTIVE_MONEY)
		{
			lpObj->Money = (((lpObj->Money-lpInfo->Value)<0)?0:(lpObj->Money-lpInfo->Value));
			GCMoneySend(lpObj->Index,lpObj->Money);
			continue;
		}

		if(lpInfo->Type == QUEST_OBJECTIVE_MONSTER)
		{
			lpObj->QuestKillCountIndex = -1;
			lpObj->QuestKillCount[lpInfo->Number].MonsterClass = -1;
			lpObj->QuestKillCount[lpInfo->Number].KillCount = 0;
			continue;
		}
	}
}

//bool CQuestObjective::MonsterItemDrop(LPOBJ lpMonster) // OK
//{
//	int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpMonster);
//
//	if(OBJECT_RANGE(aIndex) == 0)
//	{
//		return 0;
//	}
//
//	LPOBJ lpObj = &gObj[aIndex];
//
//	if(OBJECT_RANGE(lpObj->PartyNumber) != 0)
//	{
//		return this->MonsterItemDropParty(lpMonster,lpObj->PartyNumber);
//	}
//
//	for(int n=0;n < this->m_count;n++)
//	{
//		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);
//
//		if(lpInfo == 0)
//		{
//			continue;
//		}
//
//		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
//		{
//			continue;
//		}
//
//		if(lpInfo->Type != QUEST_OBJECTIVE_ITEM)
//		{
//			continue;
//		}
//
//		if((lpInfo->DropMinLevel == -1 && lpInfo->DropMaxLevel != lpMonster->Class) || (lpInfo->DropMinLevel != -1 && (lpInfo->DropMinLevel > lpMonster->Level || lpInfo->DropMaxLevel < lpMonster->Level)))
//		{
//			continue;
//		}
//
//		if(lpInfo->ItemDropRate > (GetLargeRand()%10000) && lpInfo->Value > this->GetQuestObjectiveCount(lpObj,lpInfo))
//		{
//			GDCreateItemSendLock(aIndex,lpMonster->Map,(BYTE)lpMonster->X,(BYTE)lpMonster->Y,lpInfo->Index,lpInfo->Level,0,lpInfo->Option1,lpInfo->Option2,lpInfo->Option3,aIndex,lpInfo->NewOption,0,0,0,0,0xFF,0);
//			return 1;
//		}
//	}
//
//	return 0;
//}

bool CQuestObjective::MonsterItemDrop(LPOBJ lpMonster) // OK + DEBUG
{
	// Lấy danh sách Top 3
	std::vector<std::pair<int, float>> topPlayers = gObjMonsterGetTopHitDamageUser(lpMonster);

	if (topPlayers.empty()) // Không có người chơi nào
	{
		LogAdd(LOG_EVENT, "gObjMonsterDieGiveItem topPlayers.empty");
		return 0 ;
	}

	// Chỉ chọn Top 1 nếu cần
	int aIndex = topPlayers[0].first;
	//int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpMonster);

#if QUEST_DROP_DEBUG
	LogAdd(LOG_RED, "[QuestDrop] MonsterItemDrop: Monster '%s' (Class:%d Lv:%d Map:%d X:%d Y:%d) -> TopUserIndex:%d",
		lpMonster->Name, lpMonster->Class, lpMonster->Level, lpMonster->Map, lpMonster->X, lpMonster->Y, aIndex);
#endif

	if (OBJECT_RANGE(aIndex) == 0)
	{
#if QUEST_DROP_DEBUG
		LogAdd(LOG_RED, "[QuestDrop]  -> Không tìm được người chơi top damage hợp lệ, bỏ qua drop.");
#endif
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (OBJECT_RANGE(lpObj->PartyNumber) != 0)
	{
#if QUEST_DROP_DEBUG
		LogAdd(LOG_RED, "[QuestDrop]  -> Người chơi '%s' đang trong party (%d), chuyển sang MonsterItemDropParty.",
			lpObj->Name, lpObj->PartyNumber);
#endif
		return this->MonsterItemDropParty(lpMonster, lpObj->PartyNumber);
	}

	bool bDropped = false;

	for (int n = 0; n < this->m_count; n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if (lpInfo == 0)
		{
			continue;
		}

#if QUEST_DROP_DEBUG
		LogAdd(LOG_RED,
			"[QuestDrop]   Obj[%d]: Num:%d Type:%d Index:%d Value:%d DropMin:%d DropMax:%d Rate:%d ReqIdx:%d ReqState:%d",
			n, lpInfo->Number, lpInfo->Type, lpInfo->Index, lpInfo->Value,
			lpInfo->DropMinLevel, lpInfo->DropMaxLevel, lpInfo->ItemDropRate,
			lpInfo->RequireIndex, lpInfo->RequireState);
#endif

		// Kiểm tra điều kiện quest (quest trước, class, reset...).
		if (this->CheckQuestObjectiveRequisite(lpObj, lpInfo) == 0)
		{
#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> Requisite KHÔNG đạt cho user '%s', bỏ qua objective này.",
				lpObj->Name);
#endif
			continue;
		}

		// Chỉ xử lý loại quest ITEM
		if (lpInfo->Type != QUEST_OBJECTIVE_ITEM)
		{
#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> Type != QUEST_OBJECTIVE_ITEM, bỏ qua.");
#endif
			continue;
		}

		// Check quái có nằm trong khoảng Level/Class cho phép không
		if ((lpInfo->DropMinLevel == -1 && lpInfo->DropMaxLevel != lpMonster->Class) ||
			(lpInfo->DropMinLevel != -1 && (lpInfo->DropMinLevel > lpMonster->Level || lpInfo->DropMaxLevel < lpMonster->Level)))
		{
#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> Quái không nằm trong khoảng Drop (MonsterLv:%d Class:%d).",
				lpMonster->Level, lpMonster->Class);
#endif
			continue;
		}

		// Số lượng item hiện có
		int haveCount = this->GetQuestObjectiveCount(lpObj, lpInfo);

#if QUEST_DROP_DEBUG
		LogAdd(LOG_RED, "[QuestDrop]   -> User '%s' đang có %d/%d item Index:%d Level:%d.",
			lpObj->Name, haveCount, lpInfo->Value, lpInfo->Index, lpInfo->Level);
#endif

		// Đã đủ số lượng yêu cầu, không drop nữa
		if (lpInfo->Value <= haveCount)
		{
#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> ĐÃ ĐỦ ITEM, không drop thêm.");
#endif
			continue;
		}

		// Random tỉ lệ drop (0-9999)
		int randValue = GetLargeRand() % 10000;

#if QUEST_DROP_DEBUG
		LogAdd(LOG_RED, "[QuestDrop]   -> Random:%d so với Rate:%d.",
			randValue, lpInfo->ItemDropRate);
#endif

		if (lpInfo->ItemDropRate > randValue)
		{
			GDCreateItemSendLock(aIndex, lpMonster->Map, (BYTE)lpMonster->X, (BYTE)lpMonster->Y,
				lpInfo->Index, lpInfo->Level, 0, lpInfo->Option1, lpInfo->Option2, lpInfo->Option3,
				aIndex, lpInfo->NewOption, 0, 0, 0, 0, 0xFF, 0);

#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> DROP THÀNH CÔNG item (Index:%d Level:%d) cho '%s' tại (%d,%d).",
				lpInfo->Index, lpInfo->Level, lpObj->Name, lpMonster->X, lpMonster->Y);
#endif
			bDropped = true;
			return 1;
		}
		else
		{
#if QUEST_DROP_DEBUG
			LogAdd(LOG_RED, "[QuestDrop]   -> Trượt do random (không drop).");
#endif
		}
	}

#if QUEST_DROP_DEBUG
	if (bDropped == false)
	{
		LogAdd(LOG_RED, "[QuestDrop] MonsterItemDrop -> Không objective nào phù hợp, không rơi item nhiệm vụ.");
	}
#endif

	return 0;
}

bool CQuestObjective::MonsterItemDropParty(LPOBJ lpMonster,int PartyNumber) // OK
{
	for(int n=0;n < MAX_PARTY_USER;n++)
	{
		int aIndex = gParty.m_PartyInfo[PartyNumber].Index[n];

		if(OBJECT_RANGE(aIndex) == 0)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[aIndex];

		for(int i=0;i < this->m_count;i++)
		{
			QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(i);

			if(lpInfo == 0)
			{
				continue;
			}

			if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
			{
				continue;
			}

			if(lpInfo->Type != QUEST_OBJECTIVE_ITEM)
			{
				continue;
			}

			if((lpInfo->DropMinLevel == -1 && lpInfo->DropMaxLevel != lpMonster->Class) || (lpInfo->DropMinLevel != -1 && (lpInfo->DropMinLevel > lpMonster->Level || lpInfo->DropMaxLevel < lpMonster->Level)))
			{
				continue;
			}

			if(lpInfo->ItemDropRate > (GetLargeRand()%10000) && lpInfo->Value > this->GetQuestObjectiveCount(lpObj,lpInfo))
			{
				GDCreateItemSendLock(aIndex,lpMonster->Map,(BYTE)lpMonster->X,(BYTE)lpMonster->Y,lpInfo->Index,lpInfo->Level,0,lpInfo->Option1,lpInfo->Option2,lpInfo->Option3,aIndex,lpInfo->NewOption,0,0,0,0,0xFF,0);
				return 1;
			}
		}
	}

	return 0;
}

void CQuestObjective::MonsterKill(LPOBJ lpMonster) // OK
{
	int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpMonster);

	if(OBJECT_RANGE(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(OBJECT_RANGE(lpObj->PartyNumber) != 0)
	{
		return this->MonsterKillParty(lpMonster,lpObj->PartyNumber);
	}

	for(int n=0;n < this->m_count;n++)
	{
		QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(n);

		if(lpInfo == 0)
		{
			continue;
		}

		if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
		{
			continue;
		}

		if(lpInfo->Type != QUEST_OBJECTIVE_MONSTER)
		{
			continue;
		}

		if(lpInfo->Index == lpMonster->Class && lpInfo->Value > this->GetQuestObjectiveCount(lpObj,lpInfo))
		{
			this->AddQuestObjectiveKillCount(lpObj,lpInfo);
			gNotice.GCNoticeSend(aIndex,1,0,0,0,0,0,"%s %d/%d",lpMonster->Name,this->GetQuestObjectiveCount(lpObj,lpInfo),lpInfo->Value);
			return;
		}
	}
}

void CQuestObjective::MonsterKillParty(LPOBJ lpMonster,int PartyNumber) // OK
{
	for(int n=0;n < MAX_PARTY_USER;n++)
	{
		int aIndex = gParty.m_PartyInfo[PartyNumber].Index[n];

		if(OBJECT_RANGE(aIndex) == 0)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[aIndex];

		for(int i=0;i < this->m_count;i++)
		{
			QUEST_OBJECTIVE_INFO* lpInfo = this->GetInfo(i);

			if(lpInfo == 0)
			{
				continue;
			}

			if(this->CheckQuestObjectiveRequisite(lpObj,lpInfo) == 0)
			{
				continue;
			}

			if(lpInfo->Type != QUEST_OBJECTIVE_MONSTER)
			{
				continue;
			}

			if(lpInfo->Index == lpMonster->Class && lpInfo->Value > this->GetQuestObjectiveCount(lpObj,lpInfo))
			{
				this->AddQuestObjectiveKillCount(lpObj,lpInfo);
				gNotice.GCNoticeSend(aIndex,1,0,0,0,0,0,"%s %d/%d",lpMonster->Name,this->GetQuestObjectiveCount(lpObj,lpInfo),lpInfo->Value);
				return;
			}
		}
	}
}
