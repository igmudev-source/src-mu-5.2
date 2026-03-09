#include "StdAfx.h"
#if (WINDOWSQUEST == 1)
#include "IGMU_WindowsQuest.h"
#include "user.h"
#include "GameMain.h"
#include "DSProtocol.h"
#include "Path.h"
#include "Log.h"
#include "MemScript.h"
#include "Util.h"
#include "ItemManager.h"
#include "Item.h"
#include "Map.h"
#include "Monster.h"
#include "ItemOptionRate.h"
#include "Notice.h"
#include "CommandManager.h"
#include "CashShop.h"
#include "ObjectManager.h"
#include "Party.h"
#include "User.h"
#include "ServerInfo.h"
#include "Message.h"
#include "MapManager.h"
#include "MapServerManager.h"
#include "ItemBagManager.h"
#include "UserPanel.h"
// ----------------------------------------------------------------------------------------------

ExWinQuestSystem g_ExWinQuestSystem;
// ----------------------------------------------------------------------------------------------

ExWinQuestSystem::ExWinQuestSystem()
{
	this->Init();
}
// ----------------------------------------------------------------------------------------------

ExWinQuestSystem::~ExWinQuestSystem()
{
	// ----
}
// ----------------------------------------------------------------------------------------------

void ExWinQuestSystem::Init()
{
	ZeroMemory(&this->ewdata, sizeof(this->ewdata));

	this->Enable = true;
	this->NPC_Class = 0;
	this->NPC_Map = 0;
	this->NPC_X = 0;
	this->NPC_Y = 0;
	this->iDropLoaded = 0;
}
// ----------------------------------------------------------------------------------------------

void ExWinQuestSystem::Load()
{
	this->Init();
	this->ReadQuest(0, gPath.GetFullPath("Custom\\IGMU\\Quest\\IGMU_NhiemVu.xml"));

}
// ----------------------------------------------------------------------------------------------

void ExWinQuestSystem::Read(char* File)
{
	this->Enable = GetPrivateProfileInt("Common", "Enable", 1, File);
	this->NPC_Class = GetPrivateProfileInt("Common", "NPC_Class", 0, File);
	this->NPC_Map = GetPrivateProfileInt("Common", "NPC_Map", 0, File);
	this->NPC_X = GetPrivateProfileInt("Common", "NPC_X", 0, File);
	this->NPC_Y = GetPrivateProfileInt("Common", "NPC_Y", 0, File);
}
// ----------------------------------------------------------------------------------------------
void ExWinQuestSystem::ReadQuest(int a, char* File)
{
	pugi::xml_document Document;
	pugi::xml_parse_result Result = Document.load_file(File);

	if (Result.status != pugi::status_ok)
	{
		ErrorMessageBox("[ExWinQuestSystem] File %s not found!", File);
		return;
	}
	this->CountQuest = 0;
	pugi::xml_node Recipe = Document.child("recipe");
	strncpy_s(this->QuestName, Recipe.attribute("name").as_string(), sizeof(this->QuestName));
	this->SkipNhiemVu = Recipe.attribute("SkipNhiemVu").as_int(0);
	this->NhanLaiItem = Recipe.attribute("NhanLaiItem").as_int(0);
	this->PhiSkipWC = Recipe.attribute("PhiSkipWC").as_int(0);
	this->PhiSkipWP = Recipe.attribute("PhiSkipWP").as_int(0);
	this->PhiSkipGP = Recipe.attribute("PhiSkipGP").as_int(0);
	this->AllowParty = Recipe.attribute("AllowParty").as_int(0);

	for (pugi::xml_node CombinationNode = Recipe.child("combination"); CombinationNode; CombinationNode = CombinationNode.next_sibling())
	{
		if (this->CountQuest == EW_MAX_QUEST) break;

		this->ewdata[a][this->CountQuest].NeedLevel = CombinationNode.child("level").text().as_int(0);

		this->ewdata[a][this->CountQuest].NeedReset = CombinationNode.child("reset").text().as_int(0);

		this->ewdata[a][this->CountQuest].NeedGrand = CombinationNode.child("relife").text().as_int(0);

		strncpy_s(this->ewdata[a][this->CountQuest].NameQuest, CombinationNode.attribute("name").as_string(), sizeof(this->ewdata[a][this->CountQuest].NameQuest));

		this->ewdata[a][this->CountQuest].TBAllSub = CombinationNode.attribute("TBAllSub").as_int(0);
		this->ewdata[a][this->CountQuest].MauThongBao = CombinationNode.attribute("MauThongBao").as_int(0);

		strncpy_s(this->ewdata[a][this->CountQuest].Msg, CombinationNode.child("Msg").text().as_string(), sizeof(this->ewdata[a][this->CountQuest].Msg));

		this->CountMission = 0;

		for (pugi::xml_node mission = CombinationNode.child("mission").child("item"); mission; mission = mission.next_sibling())
		{
			if (this->CountMission == EW_MAX_MISSION) break;
			this->ewdata[a][this->CountQuest].MissionType[this->CountMission] = mission.attribute("type").as_int(0);
			this->ewdata[a][this->CountQuest].MissionID[this->CountMission] = mission.attribute("id").as_int(0);
			this->ewdata[a][this->CountQuest].MissionIndex[this->CountMission] = mission.attribute("index").as_int(0);
			this->ewdata[a][this->CountQuest].MissionLevel[this->CountMission] = mission.attribute("level").as_int(0);
			this->ewdata[a][this->CountQuest].MissionLuck[this->CountMission] = mission.attribute("map").as_int(0);
			this->ewdata[a][this->CountQuest].MissionOpt[this->CountMission] = mission.attribute("mobmin").as_int(0);
			this->ewdata[a][this->CountQuest].MissionExl[this->CountMission] = mission.attribute("mobmax").as_int(0);
			this->ewdata[a][this->CountQuest].MissionProcent[this->CountMission] = mission.attribute("procent").as_int(0);
			this->ewdata[a][this->CountQuest].MissionCount[this->CountMission] = mission.attribute("count").as_int(0);
#if(EW_DEBUG==TRUE)
			LogAdd(LOG_RED, "[mission %d]  [%d] [%d] [%d] [%d] [%d] [%d] [%d] [%d] [%d]", this->CountQuest, this->ewdata[a][this->CountQuest].MissionType[this->CountMission],
				this->ewdata[a][this->CountQuest].MissionID[this->CountMission], this->ewdata[a][this->CountQuest].MissionIndex[this->CountMission], this->ewdata[a][this->CountQuest].MissionLevel[this->CountMission],
				this->ewdata[a][this->CountQuest].MissionLuck[this->CountMission], this->ewdata[a][this->CountQuest].MissionOpt[this->CountMission], this->ewdata[a][this->CountQuest].MissionExl[this->CountMission],
				this->ewdata[a][this->CountQuest].MissionProcent[this->CountMission], this->ewdata[a][this->CountQuest].MissionCount[this->CountMission]);
#endif
			this->CountMission++;

		}
		this->CountReward = 0;
		for (pugi::xml_node reward = CombinationNode.child("reward").child("item"); reward; reward = reward.next_sibling())
		{
			if (this->CountReward == EW_MAX_REWARD) break;
			this->ewdata[a][this->CountQuest].RewardType[this->CountReward] = reward.attribute("type").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemType[this->CountReward] = reward.attribute("typeitem").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemIndex[this->CountReward] = reward.attribute("index").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemLevel[this->CountReward] = reward.attribute("level").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemSkilll[this->CountReward] = reward.attribute("skill").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemLuck[this->CountReward] = reward.attribute("luck").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemOpt[this->CountReward] = reward.attribute("opt").as_int(0);
			this->ewdata[a][this->CountQuest].RewardItemExl[this->CountReward] = reward.attribute("exl").as_int(0);
			this->ewdata[a][this->CountQuest].RewardCount[this->CountReward] = reward.attribute("count").as_int(0);
#if(EW_DEBUG==TRUE)
			LogAdd(LOG_RED, "[reward %d]  [%d] [%d] [%d] [%d] [%d]", this->CountQuest, this->ewdata[a][this->CountQuest].RewardType[this->CountReward], this->ewdata[a][this->CountQuest].RewardItemType[this->CountReward],
				this->ewdata[a][this->CountQuest].RewardItemIndex[this->CountReward], this->ewdata[a][this->CountQuest].RewardItemLevel[this->CountReward], this->ewdata[a][this->CountQuest].RewardCount[this->CountReward]);
#endif
			this->CountReward++;

		}
#if(EW_DEBUG==TRUE)
		LogAdd(LOG_RED, "[combination %d]  [%d] [%d] [%d] [%s]", this->CountQuest, this->ewdata[a][this->CountQuest].NeedLevel, this->ewdata[a][this->CountQuest].NeedReset,
			this->ewdata[a][this->CountQuest].NeedGrand, this->ewdata[a][this->CountQuest].NameQuest);
#endif
		this->CountQuest++;
	}
	this->iLoaded[a] = this->CountQuest;
}
// ----------------------------------------------------------------------------------------------

void ExWinQuestSystem::ReadDrop(char* File)
{
	CMemScript* lpMemScript = new CMemScript;

	if (lpMemScript == 0)
	{
		printf(MEM_SCRIPT_ALLOC_ERROR, File);
		return;
	}

	if (lpMemScript->SetBuffer(File) == 0)
	{
		printf(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	try
	{
		while (true)
		{
			if (lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if (strcmp("end", lpMemScript->GetString()) == 0)
			{
				break;
			}

			this->m_Drop[this->iDropLoaded].iAct = lpMemScript->GetNumber();
			this->m_Drop[this->iDropLoaded].iNeedQuest = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemType = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemIndex = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemMinLevel = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemMaxLevel = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemMaxOption = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemLuck = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemSkill = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemExcellent = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemDur = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].ItemDropRate = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].MonsterMinLevel = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].MonsterMaxLevel = lpMemScript->GetAsNumber();
			this->m_Drop[this->iDropLoaded].MonsterMap = lpMemScript->GetAsNumber();

		}
	}
	catch (...)
	{
		printf(lpMemScript->GetLastError());
	}

	LogAdd(LOG_RED, "[QuestSystem][ReadDrop]Item loaded from list");

	delete lpMemScript;
}
// ----------------------------------------------------------------------------------------------
BOOL gObjIsConnectedEx(int aIndex)
{
	if (aIndex < 0 || aIndex > MAX_OBJECT - 1)
	{
		return FALSE;
	}

	OBJECTSTRUCT* lpObj = (OBJECTSTRUCT*)&gObj[aIndex];

	if (lpObj->Type != OBJECT_USER)
	{
		return FALSE;
	}

	if (lpObj->Connected < OBJECT_ONLINE)
	{
		return FALSE;
	}

	if (lpObj->CloseCount >= 0)
	{
		return FALSE;
	}

	return TRUE;
}

bool CheckOptionItem(int Item1, int Item2, int iType)
{
	if (iType)
	{
		if (Item1 == Item2)
		{
			return true;
		}
		else
		{
			return false;
		}
	}
	else
	{
		if (Item1 && Item2)
		{
			return true;
		}
		else if (!Item1 && !Item2)
		{
			return true;
		}
		else
		{
			return false;
		}
	}
}

bool ExWinQuestSystem::Dialog(int aIndex, int aNpcIndex)
{
	if (!this->Enable || !gObjIsConnectedEx(aIndex)) return false;

	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpNpc = &gObj[aNpcIndex];

	if (lpNpc->Class == this->NPC_Class
		&& lpNpc->Map == this->NPC_Map
		&& lpNpc->X == this->NPC_X
		&& lpNpc->Y == this->NPC_Y)
	{
		this->GC_OpenWindow(aIndex);
		return true;
	}
	// ----
	return false;
}
//// ----------------------------------------------------------------------------------------------
void ExWinQuestSystem::GC_MainInfo(int aIndex, bool isOpenWindow)
{
	LPOBJ lpUser = &gObj[aIndex];

	int n = 0;

	GC_MainPacket pReq;

	pReq.h.set(0xFB, 0x15, sizeof(pReq));

	pReq.isOpenWindow = isOpenWindow;

	for (int a = 0; a < 1; a++)
	{
		bool sb_accept = true;
		bool sb_done = true;

		bool sb_level = true;
		bool sb_reset = true;
		bool sb_grand = true;

		bool b_mission[EW_MAX_MISSION];

		for (int i = 0; i < EW_MAX_MISSION; i++)
		{
			b_mission[i] = true;
		}

		n = lpUser->ExWQuestNum[a];

		if (n >= this->iLoaded[a])
		{
			pReq.exQuest[a].b_End = true;
		}
		else
		{
			pReq.exQuest[a].b_End = false;
		}
		// -> user send
		strncpy(pReq.exQuest[a].NameQuest, this->ewdata[a][n].NameQuest, 25);
		pReq.exQuest[a].Start = lpUser->ExWQuestStart[a];
		pReq.exQuest[a].Number = lpUser->ExWQuestNum[a];

		for (int m = 0; m < EW_MAX_MISSION; m++)
		{
			if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
			{
				pReq.exQuest[a].Count[m] = this->SearchItem(aIndex, a, m);
			}
			else
			{
				if (lpUser->ExWQuestCount[a][m] > this->ewdata[a][n].MissionCount[m])
				{
					lpUser->ExWQuestCount[a][m] = this->ewdata[a][n].MissionCount[m];
				}

				pReq.exQuest[a].Count[m] = lpUser->ExWQuestCount[a][m];
			}
		}
		// -> need send
		if (this->ewdata[a][n].NeedLevel > lpUser->Level)
		{
			sb_level = false;
		}

		pReq.exQuest[a].NeedLevel = this->ewdata[a][n].NeedLevel;

		if (this->ewdata[a][n].NeedReset > lpUser->Reset) //-> Reset
		{
			sb_reset = false;
		}

		pReq.exQuest[a].NeedReset = this->ewdata[a][n].NeedReset;

		if (this->ewdata[a][n].NeedGrand > lpUser->MasterReset)
		{
			sb_grand = false;
		}
		pReq.exQuest[a].NeedGrand = this->ewdata[a][n].NeedGrand;
		// -> mission send
		for (int m = 0; m < EW_MAX_MISSION; m++)
		{
			if (this->ewdata[a][n].MissionType[m] == Hunting || this->ewdata[a][n].MissionType[m] == Droping || this->ewdata[a][n].MissionType[m] == TimNPC || this->ewdata[a][n].MissionType[m] == HoanThanhSuKien)
			{
				if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
				{
					b_mission[m] = false;
					sb_done = false;
				}
			}
			else if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
			{
				if (!this->SearchItem(aIndex, a, m))
				{
					b_mission[m] = false;
					sb_done = false;
				}
			}

			pReq.exQuest[a].b_Mission[m] = b_mission[m];

			pReq.exQuest[a].MissionType[m] = this->ewdata[a][n].MissionType[m];
			pReq.exQuest[a].MissionID[m] = this->ewdata[a][n].MissionID[m];
			pReq.exQuest[a].MissionIndex[m] = this->ewdata[a][n].MissionIndex[m];
			pReq.exQuest[a].MissionLevel[m] = this->ewdata[a][n].MissionLevel[m];
			pReq.exQuest[a].MissionLuck[m] = this->ewdata[a][n].MissionLuck[m];
			pReq.exQuest[a].MissionOpt[m] = this->ewdata[a][n].MissionOpt[m];
			pReq.exQuest[a].MissionExl[m] = this->ewdata[a][n].MissionExl[m];
			pReq.exQuest[a].MissionCount[m] = this->ewdata[a][n].MissionCount[m];
			pReq.exQuest[a].MissionProcent[m] = this->ewdata[a][n].MissionProcent[m];
		}
		// -> reward send
		for (int r = 0; r < EW_MAX_REWARD; r++)
		{
			pReq.exQuest[a].RewardType[r] = this->ewdata[a][n].RewardType[r];
			pReq.exQuest[a].RewardCount[r] = this->ewdata[a][n].RewardCount[r];
			pReq.exQuest[a].RewardItemType[r] = this->ewdata[a][n].RewardItemType[r];
			pReq.exQuest[a].RewardItemIndex[r] = this->ewdata[a][n].RewardItemIndex[r];
			pReq.exQuest[a].RewardItemLevel[r] = this->ewdata[a][n].RewardItemLevel[r];
			pReq.exQuest[a].RewardItemSkilll[r] = this->ewdata[a][n].RewardItemSkilll[r];
			pReq.exQuest[a].RewardItemLuck[r] = this->ewdata[a][n].RewardItemLuck[r];
			pReq.exQuest[a].RewardItemOpt[r] = this->ewdata[a][n].RewardItemOpt[r];
			pReq.exQuest[a].RewardItemExl[r] = this->ewdata[a][n].RewardItemExl[r];
		}

		if (lpUser->ExWQuestStart[a] == FALSE)
		{
			if (sb_level == false || sb_reset == false || sb_grand == false)
			{
				sb_accept = false;
			}
		}

		pReq.exQuest[a].b_done = sb_done;
		pReq.exQuest[a].b_accept = sb_accept;

		pReq.exQuest[a].b_Level = sb_level;
		pReq.exQuest[a].b_Reset = sb_reset;
		pReq.exQuest[a].b_Grand = sb_grand;
	}

	DataSend(aIndex, (LPBYTE)&pReq, sizeof(pReq));
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::GC_OpenWindow(int aIndex)
{
	if (!gObjIsConnectedEx(aIndex))
	{
		return;
	}

	this->GC_MainInfo(aIndex, true);
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::GC_MiniInfo(int aIndex)
{
	LPOBJ lpUser = &gObj[aIndex];

	GC_ExWinMiniInfo pReq = { 0 };

	pReq.h.set(0xFB, 0x13, sizeof(pReq));

	int n = 0;

	for (int a = 0; a < 1; a++)
	{
		n = lpUser->ExWQuestNum[a];
		strncpy(pReq.exQuest[a].NameQuest, this->ewdata[a][n].NameQuest, 25);
		pReq.exQuest[a].Start = lpUser->ExWQuestStart[a];

		for (int m = 0; m < EW_MAX_MISSION; m++)
		{
			if (this->ewdata[a][n].MissionType[m] == Hunting || this->ewdata[a][n].MissionType[m] == Droping || this->ewdata[a][n].MissionType[m] == TimNPC || this->ewdata[a][n].MissionType[m] == HoanThanhSuKien)
			{
				pReq.exQuest[a].ExWQuestCount[m] = lpUser->ExWQuestCount[a][m];
			}
			else if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
			{
				pReq.exQuest[a].ExWQuestCount[m] = this->SearchItem(aIndex, a, m);
			}

			pReq.exQuest[a].MissionType[m] = this->ewdata[a][n].MissionType[m];
			pReq.exQuest[a].MissionID[m] = this->ewdata[a][n].MissionID[m];
			pReq.exQuest[a].MissionIndex[m] = this->ewdata[a][n].MissionIndex[m];
			pReq.exQuest[a].MissionLevel[m] = this->ewdata[a][n].MissionLevel[m];
			pReq.exQuest[a].MissionLuck[m] = this->ewdata[a][n].MissionLuck[m];
			pReq.exQuest[a].MissionOpt[m] = this->ewdata[a][n].MissionOpt[m];
			pReq.exQuest[a].MissionExl[m] = this->ewdata[a][n].MissionExl[m];
			pReq.exQuest[a].MissionCount[m] = this->ewdata[a][n].MissionCount[m];
		}
	}

	DataSend(aIndex, (LPBYTE)&pReq, sizeof(pReq));
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::GC_MiniInfoEx(int aIndex, int a, int m)
{
	if (!gObjIsConnectedEx(aIndex))
	{
		return;
	}

	GC_ExWinMiniInfoEx exSend = { 0 };
	exSend.h.set(0xFB, 0x10, sizeof(exSend));

	exSend.a = a;
	exSend.m = m;

	DataSend(aIndex, (LPBYTE)&exSend, exSend.h.size);
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::CG_AcceptQuest(int aIndex, CG_Accept_Done* aRecv)
{
	if (!gObjIsConnectedEx(aIndex))
	{
		return;
	}

	if (aRecv->Result != 0 && aRecv->Result != 1 && aRecv->Result != 2)
	{
		return;
	}

	LPOBJ lpUser = &gObj[aIndex];

	int a = aRecv->Result;
	int n = lpUser->ExWQuestNum[a];

	if (!lpUser->ExWQuestStart[a])
	{
		if (this->ewdata[a][n].NeedLevel > lpUser->Level ||
			this->ewdata[a][n].NeedReset > lpUser->Reset ||
			this->ewdata[a][n].NeedGrand > lpUser->MasterReset)
		{
			LogAdd(LOG_RED, "[WinQuestSystem] Error CG_AcceptQuest Result");
			return;
		}

		lpUser->ExWQuestStart[a] = true;
		//LogAdd(LOG_RED, "[WinQuestSystem] %d (%d)", a, lpUser->ExWQuestStart[a]);
		this->GC_Start(aIndex, a, true);
	}
	else
	{
		this->RewardQuest(aIndex, a);
	}
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::GC_Start(int aIndex, int a, int s)
{
	GC_ExWinStart pReq = { 0 };
	pReq.h.set(0xFB, 0x11, sizeof(pReq));
	pReq.Act = a;
	pReq.Start = s;
	DataSend(aIndex, (LPBYTE)&pReq, pReq.h.size);

}
//// ----------------------------------------------------------------------------------------------
//

bool ExWinQuestSystem::MonsterKiller(int aIndexMonster, int aIndexUser)
{
	bool Result = false;

	if (!this->Enable)
	{
		return Result;
	}

	LPOBJ lpUser = &gObj[aIndexUser];
	LPOBJ lpMonster = &gObj[aIndexMonster];

	int n = 0;

	for (int a = 0; a < 1; a++)
	{
		n = lpUser->ExWQuestNum[a];

		if (lpUser->ExWQuestStart[a] == TRUE)
		{
			for (int m = 0; m < EW_MAX_MISSION; m++)
			{
				// -> Monsterr Mission
				if (this->ewdata[a][n].MissionType[m] == Hunting)
				{
					if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
					{
						if (this->ewdata[a][n].MissionLuck[m] == lpMonster->Map || this->ewdata[a][n].MissionLuck[m] == -1)
						{
							if (this->ewdata[a][n].MissionID[m] == lpMonster->Class)	// Tinh quai theo class monter
							{
								lpUser->ExWQuestCount[a][m]++;
								this->GC_MiniInfoEx(aIndexUser, a, m);

							}
							else if (this->ewdata[a][n].MissionID[m] == -1)	// neu monter class = -1 thi tinh theo cap do tu monter
							{
								if (lpMonster->Level >= this->ewdata[a][n].MissionOpt[m] && lpMonster->Level <= this->ewdata[a][n].MissionExl[m])
								{
									lpUser->ExWQuestCount[a][m]++;
									this->GC_MiniInfoEx(aIndexUser, a, m);
								}
							}
							//LogAdd(LOG_RED, "[ExWinQuestSystem] GC_MiniInfoEx [%d] [%d]",lpUser->ExWQuestStart[a],a,m);
						}
					}
				}
				// -> Drop Mission
				if (this->ewdata[a][n].MissionType[m] == Droping)
				{
					if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
					{
						if (this->ewdata[a][n].MissionLuck[m] == lpMonster->Map || this->ewdata[a][n].MissionLuck[m] == -1)
						{
							if (lpMonster->Level >= this->ewdata[a][n].MissionOpt[m] && lpMonster->Level <= this->ewdata[a][n].MissionExl[m])
							{
								if ((rand() % 100) < this->ewdata[a][n].MissionProcent[m])
								{
									int ItemType = SafeGetItem(GET_ITEM(this->ewdata[a][n].MissionID[m], this->ewdata[a][n].MissionIndex[m]));
									GDCreateItemSendLock(aIndexUser, lpMonster->Map, lpMonster->X, lpMonster->Y, ItemType, 0, 0, 0, 0, 0, aIndexUser, 0, 0, 0, 0, 0, 0xFF, 0);
									//ItemSerialCreateSend(aIndexUser,lpMonster->MapNumber,lpMonster->X,lpMonster->Y,ItemType,0,0,0,0,0,aIndexUser,0,0);
									Result = true;
								}
							}
						}
					}
				}
			}
		}
	}
	//Cong Kill Quai Cho Party
	if (OBJECT_RANGE(lpUser->PartyNumber) != 0 && this->AllowParty) // Kiem tra xem co patyy ko
	{
		PARTY_INFO* lpParty = &gParty.m_PartyInfo[lpUser->PartyNumber];
		for (int n = 0; n < MAX_PARTY_USER; n++) //get danh sach thanh vien party
		{
			if (OBJECT_RANGE(lpParty->Index[n]) != 0) // neu la thanh vien trong party
			{
				LPOBJ ThanhVienParty = &gObj[lpParty->Index[n]];
				int nPT = 0;

				for (int a = 0; a < 1; a++)
				{
					nPT = ThanhVienParty->ExWQuestNum[a];

					if (ThanhVienParty->ExWQuestStart[a] == TRUE)
					{
						for (int m = 0; m < EW_MAX_MISSION; m++)
						{
							// -> Monsterr Mission
							if (this->ewdata[a][nPT].MissionType[m] == Hunting)
							{
								if (this->ewdata[a][nPT].MissionCount[m] > ThanhVienParty->ExWQuestCount[a][m])
								{
									if (this->ewdata[a][nPT].MissionLuck[m] == lpMonster->Map || this->ewdata[a][nPT].MissionLuck[m] == -1)
									{
										if (this->ewdata[a][nPT].MissionID[m] == lpMonster->Class)	// Îõîòà íà ìîíàñòðîâ ïî êëàññó
										{
											ThanhVienParty->ExWQuestCount[a][m]++;
											this->GC_MiniInfoEx(ThanhVienParty->Index, a, m);

										}
										else if (this->ewdata[a][nPT].MissionID[m] == -1)	// Îõîòà íà ìîíàñòðîâ ïî óðîâíþ
										{
											if (lpMonster->Level >= this->ewdata[a][nPT].MissionOpt[m] && lpMonster->Level <= this->ewdata[a][nPT].MissionExl[m])
											{
												ThanhVienParty->ExWQuestCount[a][m]++;
												this->GC_MiniInfoEx(ThanhVienParty->Index, a, m);
											}
										}
									}
								}
							}
							// -> Drop Mission
							if (this->ewdata[a][nPT].MissionType[m] == Droping)
							{
								if (this->ewdata[a][nPT].MissionCount[m] > ThanhVienParty->ExWQuestCount[a][m])
								{
									if (this->ewdata[a][nPT].MissionLuck[m] == lpMonster->Map || this->ewdata[a][nPT].MissionLuck[m] == -1)
									{
										if (lpMonster->Level >= this->ewdata[a][nPT].MissionOpt[m] && lpMonster->Level <= this->ewdata[a][nPT].MissionExl[m])
										{
											if ((rand() % 100) < this->ewdata[a][nPT].MissionProcent[m])
											{
												int ItemType = SafeGetItem(GET_ITEM(this->ewdata[a][nPT].MissionID[m], this->ewdata[a][nPT].MissionIndex[m]));
												GDCreateItemSendLock(ThanhVienParty->Index, lpMonster->Map, lpMonster->X, lpMonster->Y, ItemType, 0, 0, 0, 0, 0, ThanhVienParty->Index, 0, 0, 0, 0, 0, 0xFF, 0);
												//ItemSerialCreateSend(aIndexUser,lpMonster->MapNumber,lpMonster->X,lpMonster->Y,ItemType,0,0,0,0,0,aIndexUser,0,0);
												Result = true;
											}
										}
									}
								}
							}
						}
					}
				}
			}
		}
	}


#if(EW_NEW_DROP==TRUE)
	if (this->NewDrop(aIndexUser, aIndexMonster))
	{
		Result = true;
	}
#endif

	return Result;
}
//// ----------------------------------------------------------------------------------------------
void ExWinQuestSystem::NVHoanThanhSuKien(int aIndex, int IDSuKien)
{
	if (!this->Enable)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 1");
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 2");
	LPOBJ lpUser = &gObj[aIndex];
	int n = 0;

	for (int a = 0; a < 1; a++)
	{
		n = lpUser->ExWQuestNum[a];

		if (lpUser->ExWQuestStart[a] == TRUE)
		{
			for (int m = 0; m < EW_MAX_MISSION; m++)
			{
				// -> Monsterr Mission
				if (this->ewdata[a][n].MissionType[m] == HoanThanhSuKien)
				{
					if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
					{
						if (this->ewdata[a][n].MissionID[m] == IDSuKien)
						{
							lpUser->ExWQuestCount[a][m]++;
							this->GC_MiniInfoEx(aIndex, a, m);
						}
						/*
						if(lpUser->ExWQuestCount[a][m] >= this->ewdata[a][n].MissionCount[m])
						{
							//GCFireworksSend(lpUser,lpUser->X,lpUser->Y);
							gNotice.MessageSendEx_USER(2,aIndex,"[Quest]",gMessage.GlobalTextA(662));
						}*/
					}
				}
			}
		}
	}
}
//// ----------------------------------------------------------------------------------------------
//
int ExWinQuestSystem::PickUpItem(int aIndex, int ItemType)
{
	if (!this->Enable)
	{
		return 0;
	}

	int n = 0;
	LPOBJ lpUser = &gObj[aIndex];

	for (int a = 0; a < 1; a++)
	{
		n = lpUser->ExWQuestNum[a];

		if (lpUser->ExWQuestStart[a] == TRUE)
		{
			for (int m = 0; m < EW_MAX_MISSION; m++)
			{
				if (this->ewdata[a][n].MissionType[m] == Droping &&
					GET_ITEM(this->ewdata[a][n].MissionID[m], this->ewdata[a][n].MissionIndex[m]) == ItemType)
				{
					//LogAdd(LOG_RED, "Get Item Quest Pick %d ~ %d", this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m]);
					if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
					{
						lpUser->ExWQuestCount[a][m]++;
						this->GC_MiniInfoEx(aIndex, a, m);
						return 1;
					}
					else if (lpUser->ExWQuestCount[a][m] >= this->ewdata[a][n].MissionCount[m])
					{
						return 2;
					}
				}
			}
		}
	}

	return 0;
}

// ----------------------------------------------------------------------------------------------
void ExWinQuestSystem::NVTimNPC(int aIndex, int aNpcIndex)
{
	if (!this->Enable)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 1");
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 2");
	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpNpc = &gObj[aNpcIndex];
	int n = 0;

	for (int a = 0; a < 1; a++)
	{
		n = lpUser->ExWQuestNum[a];

		if (lpUser->ExWQuestStart[a] == TRUE)
		{
			for (int m = 0; m < EW_MAX_MISSION; m++)
			{
				// -> Monsterr Mission
				if (this->ewdata[a][n].MissionType[m] == TimNPC)
				{
					if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
					{
						if (this->ewdata[a][n].MissionID[m] == lpNpc->Class
							&& this->ewdata[a][n].MissionIndex[m] == lpNpc->Map
							&& this->ewdata[a][n].MissionLevel[m] == lpNpc->X
							&& this->ewdata[a][n].MissionLuck[m] == lpNpc->Y)
						{
							lpUser->ExWQuestCount[a][m]++;
							this->GC_MiniInfoEx(aIndex, a, m);
							//LogAdd(LOG_RED, "[ExWinQuestSystem] GC_MiniInfoEx [%d] [%d]",lpUser->ExWQuestStart[a],a,m);
						}
					}
				}
			}
		}
	}

	// ----
	//return;
}
//// ----------------------------------------------------------------------------------------------
//
bool ExWinQuestSystem::SearchItem(int aIndex, int a, int m)
{
	LPOBJ lpUser = &gObj[aIndex];

	int n = lpUser->ExWQuestNum[a];

	short iType = GET_ITEM(this->ewdata[a][n].MissionID[m], this->ewdata[a][n].MissionIndex[m]);
	short iLevel = this->ewdata[a][n].MissionLevel[m];
	int iSkill = this->ewdata[a][n].MissionLuck[m];
	int iLuck = this->ewdata[a][n].MissionOpt[m];
	int iOpt = this->ewdata[a][n].MissionExl[m];
	int iExl = this->ewdata[a][n].MissionProcent[m];

	for (int i = INVENTORY_WEAR_SIZE; i < INVENTORY_SIZE; i++)
	{

		


		if (lpUser->Inventory[i].m_Index == iType &&
			lpUser->Inventory[i].m_Level >= iLevel)
		{
			//LogAdd(LOG_RED, "Get Serial:%u", lpUser->Inventory[i].m_Serial);
			if (lpUser->Inventory[i].m_Serial == lpUser->ExWQuestCount[1][m] && lpUser->Inventory[i].m_Level >= iSkill)
			{
				//LogAdd(LOG_RED, "Serial:%u Ok %d <> %d", lpUser->Inventory[i].m_Serial, lpUser->Inventory[i].m_Level , iSkill);
				return true;
			}

			if (lpUser->Inventory[i].m_Option1 != iSkill && iSkill != -1) continue;
			if (lpUser->Inventory[i].m_Option2 != iLuck && iLuck != -1) continue;
			if (lpUser->Inventory[i].m_Option3 != iOpt && iOpt != -1) continue;
			if (lpUser->Inventory[i].m_NewOption != iExl && iExl != -1) continue;


			return true;
		}
	}

	return false;
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::DeleteItem(int aIndex, int a, int m)
{
	LPOBJ lpUser = &gObj[aIndex];

	int n = lpUser->ExWQuestNum[a];

	short iType = GET_ITEM(this->ewdata[a][n].MissionID[m], this->ewdata[a][n].MissionIndex[m]);
	short iLevel = this->ewdata[a][n].MissionLevel[m];
	short iLuck = this->ewdata[a][n].MissionLuck[m];
	short iOpt = this->ewdata[a][n].MissionOpt[m];
	short iExl = this->ewdata[a][n].MissionExl[m];

	for (int i = INVENTORY_WEAR_SIZE; i < INVENTORY_SIZE; i++)
	{
		if (lpUser->Inventory[i].m_Index == iType &&
			lpUser->Inventory[i].m_Level >= iLevel &&
			CheckOptionItem(lpUser->Inventory[i].m_Option2, iLuck, FALSE) &&
			CheckOptionItem(lpUser->Inventory[i].m_Option3, iOpt, FALSE) &&
			CheckOptionItem(lpUser->Inventory[i].m_NewOption, iExl, FALSE))
		{
			gItemManager.InventoryDelItem(aIndex, i);
			gItemManager.GCItemDeleteSend(aIndex, i, 1);
		}
	}
}
//// ----------------------------------------------------------------------------------------------
//
bool ExWinQuestSystem::CheckMission(int aIndex, int a)
{
	LPOBJ lpUser = &gObj[aIndex];

	int n = lpUser->ExWQuestNum[a];

	for (int m = 0; m < EW_MAX_MISSION; m++)
	{
		if (this->ewdata[a][n].MissionType[m] == Hunting || this->ewdata[a][n].MissionType[m] == Droping || this->ewdata[a][n].MissionType[m] == TimNPC || this->ewdata[a][n].MissionType[m] == HoanThanhSuKien)
		{
			if (this->ewdata[a][n].MissionCount[m] > lpUser->ExWQuestCount[a][m])
			{
				//	LogAdd(LOG_RED, "CheckMission 1");
				return false;
			}
		}
		else if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
		{
			if (!this->SearchItem(aIndex, a, m))
			{
				//LogAdd(LOG_RED, "CheckMission 2");
				return false;
			}
		}
	}

	return true;
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::UserConnect(int aIndex)
{
	LPOBJ lpUser = &gObj[aIndex];

	

	for (int a = 0; a < 1; a++)
	{
		if (lpUser->ExWQuestNum[a] >= 0 && lpUser->ExWQuestStart[a] == TRUE)
		{
			this->GC_MiniInfo(aIndex);
			return;
		}
	}
}
//// ----------------------------------------------------------------------------------------------
void ExWinQuestSystem::RewardQuestNoCondition(int aIndex, int Act)
{
	if (!gObjIsConnectedEx(aIndex))
	{
		return;
	}

	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpObj = &gObj[aIndex];

	int a = Act;
	int n = lpUser->ExWQuestNum[a];

	int UserMap = lpUser->Map;
	int UserX = lpUser->X;
	int UserY = lpUser->Y;

	//// Log để kiểm tra
	//LogAdd(LOG_RED, "[WinQuestSystem] RewardQuestNoCondition [%d] ~ [%d]", a, n);

	//// Log kiểm tra dữ liệu nhiệm vụ
	//LogAdd(LOG_RED, "[WinQuestSystem] Checking ewdata: Act=%d, QuestNum=%d", a, n);

	//// Kiểm tra phạm vi hợp lệ
	//if (a < 0 || a >= EW_MAX_ACT || n < 0 || n >= EW_MAX_QUEST) {
	//	LogAdd(LOG_RED, "[WinQuestSystem] Invalid Act or QuestNum: Act=%d, QuestNum=%d", a, n);
	//	//return;
	//}

	//// Kiểm tra và log dữ liệu phần thưởng
	//for (int i = 0; i < EW_MAX_REWARD; i++) {
	//	LogAdd(LOG_RED, "[WinQuestSystem] Reward[%d]: Type=%d, Count=%d",
	//		i, this->ewdata[a][n].RewardType[i], this->ewdata[a][n].RewardCount[i]);
	//}

	//// Nếu RewardType không hợp lệ, gửi thông báo và thoát
	//if (!this->ewdata[a][n].RewardType[0]) {
	//	gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Reward data not ready. Please try again.");
	//	return;
	//}

	int rewCount = 0;
	int X = 0;
	int Y = 0;

	// Kiểm tra không gian item
	for (int i = 0; i < EW_MAX_REWARD; i++)
	{
		if (this->ewdata[a][n].RewardType[i] == ewItem)
		{
			int iItemIndex = this->ewdata[a][n].RewardItemIndex[i];
			int iItemType = this->ewdata[a][n].RewardItemType[i];

			ITEM_INFO TargetItem;
			if (gItemManager.GetInfo(GET_ITEM(iItemType, iItemIndex), &TargetItem))
			{
				X += TargetItem.Width;
				if (Y < TargetItem.Height)
				{
					Y = TargetItem.Height;
				}
			}
		}
	}

	if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(1122));	// de trong thung do 4x4 o
		return;
	}

	if (this->ewdata[a][n].TBAllSub == 1)
	{
		char tmp1[1024] = { '\0' };
		wsprintf(tmp1, this->ewdata[a][n].Msg, this->ewdata[a][n].NameQuest);
		char tmp2[1024] = { '\0' };
		wsprintf(tmp2, "%s", tmp1);
		GDGlobalPostSend(gMapServerManager.GetMapServerGroup(), this->ewdata[a][n].MauThongBao, lpUser->Name, tmp2);
	}

	// Trao thưởng
	for (int r = 0; r < EW_MAX_REWARD; r++)
	{
		int rType = this->ewdata[a][n].RewardType[r];
		int rItemType = this->ewdata[a][n].RewardItemType[r];
		int rItemIndex = this->ewdata[a][n].RewardItemIndex[r];
		int rItemLevel = this->ewdata[a][n].RewardItemLevel[r];
		int rItemSkill = this->ewdata[a][n].RewardItemSkilll[r];
		int rItemLuck = this->ewdata[a][n].RewardItemLuck[r];
		int rItemOpt = this->ewdata[a][n].RewardItemOpt[r];
		int rItemExcl = this->ewdata[a][n].RewardItemExl[r];
		int rCount = this->ewdata[a][n].RewardCount[r];
		int rBonus1 = 0;
		int rBonus2 = 0;

		if (rType == ewZen)
		{
			if (!MAP_RANGE(UserMap))
			{
				return;
			}

			if (lpUser->Money + rCount > MAX_MONEY)
			{
				lpUser->Money = MAX_MONEY;
			}
			else
			{
				lpUser->Money += rCount;
			}

			GCMoneySend(lpUser->Index, lpUser->Money);
		}
		if (rType == ewFreePoint)
		{
			lpUser->LevelUpPoint += rCount;
			lpUser->PointQuest += rCount;

			gObjectManager.CharacterCalcAttribute(lpUser->Index);

			GCNewCharacterInfoSend(lpUser);

			GDCharacterInfoSaveSend(lpUser->Index);
		}

		if (rType == ewItem)
		{
			int level, skill, luck, option, exc, set, socket;

			BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

			ITEM_INFO TargetItem;
			gItemManager.GetInfo(GET_ITEM(rItemType, rItemIndex), &TargetItem);

			level = rItemLevel;
			skill = (rItemSkill ? TargetItem.m_wSkillIndex : 0);
			luck = rItemLuck;
			option = rItemOpt;
			exc = rItemExcl;
			set = 0;
			socket = 0;

			for (int n = 0; n < socket && socket <= MAX_SOCKET_OPTION; n++)
			{
				ItemSocketOption[n] = 0xFF;
			}

			for (int d = 0; d < rCount; d++)
			{
				GDCreateItemSendLock(aIndex, 0xEB, 0, 0, GET_ITEM(rItemType, rItemIndex), level, 0, skill, luck, option, -1, exc, set, 0, 0, ItemSocketOption, 0xFF, 0);
			}
		}

		if (rType == ewBuff)
		{

			gEffectManager.AddEffect(lpUser, rBonus2, rItemType, (rBonus2 == 0) ? (rCount * 60) : (int)(time(0) + (rCount * 60)), rItemIndex, rItemLevel, rBonus1, 0);

		}

		if (rType == ewBonusCoin) //Cong tien te
		{
			char BonusCoinText[256] = { 0 };
			sprintf(BonusCoinText, gMessage.GlobalText(2873));

			if (rItemIndex > 0)
			{
				//lpUser->WCoinC += rItemIndex;
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, rItemIndex, 0, 0, 0);
				GDSetCoinSend(lpUser->Index, rItemIndex, 0, 0, "WindowQuest WC");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2120), rItemIndex);
				strcat(BonusCoinText, TextCat);
			}
			if (rItemLevel > 0)
			{
				//lpUser->WCoinP += rItemLevel;
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, rItemLevel, 0, 0);
				GDSetCoinSend(lpUser->Index, 0, rItemLevel, 0,  "WindowQuest WP");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2121), rItemLevel);
				strcat(BonusCoinText, TextCat);
			}
			if (rBonus1 > 0)
			{
				//lpUser->GobinPoint += rCount;
			//	gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, 0, rBonus1, 0);
				GDSetCoinSend(lpUser->Index, 0, 0, rBonus1,  "WindowQuest GP");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2122), rBonus1);
				strcat(BonusCoinText, TextCat);
			}
			//if (rItemType > 0)
			//{
			//	//lpUser->Ruud += rItemType;
			//	//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, 0, 0, rItemType);
			//	GDSetCoinSend(lpUser->Index, 0, 0, 0, rItemType, "WindowQuest RUUD");
			//	char TextCat[50] = { 0 };
			//	sprintf(TextCat, gMessage.GlobalText(2123), rItemType);
			//	strcat(BonusCoinText, TextCat);
			//}
			///
			//gCashShop.CGCashShopPointRecv(lpUser->Index);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, BonusCoinText);
		}

		if (rType == ewBagIndex) //THuong theo INdex ItembagEvent
		{
			char szTemp[255];
			for (int d = 0; d < rCount; d++)
			{
				gItemBagManager.DropItemByIndexItemBag(rItemType, lpUser); //Gui Item cho NV
			}

			//Gui Thong Bao Reset
			//ZeroMemory(szTemp, 255);
			//wsprintf(szTemp, gMessage.GlobalTextA(665),rCount); //Thuc hien Reset
			//gNotice.MessageSendEx_USER(12,aIndex,"",gMessage.GlobalTextA(663));
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2838));
		}

		if (rType == ewEXP)
		{
			GCRewardExperienceSend(lpUser->Index, rCount);
		}
	}

	// Xóa nhiệm vụ cũ
	for (int m = 0; m < EW_MAX_MISSION; m++)
	{
		lpUser->ExWQuestCount[a][m] = 0;
		if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
		{
			this->DeleteItem(aIndex, a, m);
		}
	}

	// Hoàn thành nhiệm vụ
	lpUser->ExWQuestNum[a]++;
	lpUser->ExWQuestStart[a] = false;

	// Hiệu ứng và cập nhật UI
	GCFireworksSend(lpUser, lpUser->X, lpUser->Y);
	this->GC_MainInfo(aIndex, true);

	//LogAdd(LOG_RED, "[WinQuestSystem] RewardQuestNoCondition completed for [%s][%s]", lpUser->Account, lpUser->Name);
}

//
void ExWinQuestSystem::RewardQuest(int aIndex, int Act)
{
	if (!gObjIsConnectedEx(aIndex))
	{
		return;
	}

	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpObj = &gObj[aIndex];

	int a = Act;
	int n = lpUser->ExWQuestNum[a];

	if (!this->CheckMission(aIndex, a))
	{
		LogAdd(LOG_RED, "[WinQuestSystem] RewardQuest ERROR");
		return;
	}

	int rewCount = 0;
	int X = 0;
	int Y = 0;

	for (int i = 0; i < EW_MAX_REWARD; i++)
	{
		if (this->ewdata[a][n].RewardType[i] == ewItem)
		{
			int iItemIndex = this->ewdata[a][n].RewardItemIndex[i];
			int iItemType = this->ewdata[a][n].RewardItemType[i];

			ITEM_INFO ItemInfo;

			gItemManager.GetInfo(GET_ITEM(iItemType, iItemIndex), &ItemInfo);

			X += ItemInfo.Width;

			if (Y < ItemInfo.Height)
			{
				Y = ItemInfo.Height;
			}
		}
	}

	if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(1122));	// de trong thung do 4x4 o
		return;
	}

	int UserMap = lpUser->Map;
	int UserX = lpUser->X;
	int UserY = lpUser->Y;

	int rType = 0;
	int rItemType = 0;
	int rItemIndex = 0;
	int rItemLevel = 0;
	int rItemSkill = 0;
	int rItemLuck = 0;
	int rItemOpt = 0;
	int rItemExcl = 0;
	int rCount = 0;
	int rBonus1 = 0;
	int rBonus2 = 0;

	if (this->ewdata[a][n].TBAllSub == 1) 
	{
		char tmp1[1024] = { '\0' };
		wsprintf(tmp1, this->ewdata[a][n].Msg, this->ewdata[a][n].NameQuest);
		char tmp2[1024] = { '\0' };
		wsprintf(tmp2, "%s", tmp1);
		GDGlobalPostSend(gMapServerManager.GetMapServerGroup(), this->ewdata[a][n].MauThongBao, lpUser->Name, tmp2);
	}

	for (int m = 0; m < EW_MAX_MISSION; m++)
	{
		lpUser->ExWQuestCount[a][m] = 0;

		if (this->ewdata[a][n].MissionType[m] == Searching || this->ewdata[a][n].MissionType[m] == NangCapItem)
		{
			this->DeleteItem(aIndex, a, m);
		}
	}

	for (int r = 0; r < EW_MAX_REWARD; r++)
	{
		rType = this->ewdata[a][n].RewardType[r];
		rItemType = this->ewdata[a][n].RewardItemType[r];
		rItemIndex = this->ewdata[a][n].RewardItemIndex[r];
		rItemLevel = this->ewdata[a][n].RewardItemLevel[r];
		rItemSkill = this->ewdata[a][n].RewardItemSkilll[r];
		rItemLuck = this->ewdata[a][n].RewardItemLuck[r];
		rItemOpt = this->ewdata[a][n].RewardItemOpt[r];
		rItemExcl = this->ewdata[a][n].RewardItemExl[r];
		rCount = this->ewdata[a][n].RewardCount[r];

		if (rType == ewZen)
		{
			if (!MAP_RANGE(UserMap))
			{
				return;
			}

			if (lpUser->Money + rCount > MAX_MONEY)
			{
				lpUser->Money = MAX_MONEY;
			}
			else
			{
				lpUser->Money += rCount;
			}

			GCMoneySend(lpUser->Index, lpUser->Money);
		}
		if (rType == ewFreePoint)
		{
			lpUser->LevelUpPoint += rCount;
			lpUser->PointQuest += rCount;

			gObjectManager.CharacterCalcAttribute(lpUser->Index);

			GCNewCharacterInfoSend(lpUser);

			GDCharacterInfoSaveSend(lpUser->Index);
		}

		if (rType == ewItem)
		{
			int level, skill, luck, option, exc, set, socket;

			BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

			ITEM_INFO TargetItem;
			gItemManager.GetInfo(GET_ITEM(rItemType, rItemIndex), &TargetItem);

			level = rItemLevel;
			skill = (rItemSkill ?TargetItem.m_wSkillIndex :0);
			luck = rItemLuck;
			option = rItemOpt;
			exc = rItemExcl;
			set = 0;
			socket = 0;

			for (int n = 0; n < socket && socket <= MAX_SOCKET_OPTION; n++)
			{
				ItemSocketOption[n] = 0xFF;
			}

			for (int d = 0; d < rCount; d++)
			{
				GDCreateItemSendLock(aIndex, 0xEB, 0, 0, GET_ITEM(rItemType, rItemIndex), level, 0, skill, luck, option, -1, exc, set, 0, 0, ItemSocketOption, 0xFF, 0);
			}
		}

		if (rType == ewBuff)
		{
			
			gEffectManager.AddEffect(lpUser, rBonus2, rItemType, (rBonus2 == 0) ? (rCount * 60) : (int)(time(0) + (rCount * 60)), rItemIndex, rItemLevel, rBonus1, 0);

		}

		if (rType == ewBonusCoin) //Cong tien te
		{
			char BonusCoinText[256] = { 0 };
			sprintf(BonusCoinText, gMessage.GlobalText(2873));
			
			if (rItemIndex > 0) 
			{
				//lpUser->WCoinC += rItemIndex;
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, rItemIndex, 0, 0, 0);
				GDSetCoinSend(lpUser->Index, rItemIndex, 0, 0, "WindowQuest WC");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2120), rItemIndex);
				strcat(BonusCoinText, TextCat);
			}
			if (rItemLevel > 0) 
			{
				//lpUser->WCoinP += rItemLevel;
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, rItemLevel, 0, 0);
				GDSetCoinSend(lpUser->Index, 0, rItemLevel, 0, "WindowQuest WP");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2121), rItemLevel);
				strcat(BonusCoinText, TextCat);
			}
			if (rBonus1 > 0) 
			{
				//lpUser->GobinPoint += rCount;
			//	gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, 0, rBonus1, 0);
				GDSetCoinSend(lpUser->Index, 0, 0, rBonus1, "WindowQuest GP");
				char TextCat[50] = { 0 };
				sprintf(TextCat, gMessage.GlobalText(2122), rBonus1);
				strcat(BonusCoinText, TextCat);
			}
			//if (rItemType > 0)
			//{
			//	//lpUser->Ruud += rItemType;
			//	//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index, 0, 0, 0, 0, rItemType);
			//	GDSetCoinSend(lpUser->Index, 0, 0, 0, rItemType, "WindowQuest RUUD");
			//	char TextCat[50] = { 0 };
			//	sprintf(TextCat, gMessage.GlobalText(2123), rItemType);
			//	strcat(BonusCoinText, TextCat);
			//}
			///
			//gCashShop.CGCashShopPointRecv(lpUser->Index);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, BonusCoinText);
		}

		if (rType == ewBagIndex) //THuong theo INdex ItembagEvent
		{
			char szTemp[255];
			for (int d = 0; d < rCount; d++)
			{
				gItemBagManager.DropItemByIndexItemBag(rItemType, lpUser); //Gui Item cho NV
			}

			//Gui Thong Bao Reset
			//ZeroMemory(szTemp, 255);
			//wsprintf(szTemp, gMessage.GlobalTextA(665),rCount); //Thuc hien Reset
			//gNotice.MessageSendEx_USER(12,aIndex,"",gMessage.GlobalTextA(663));
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2838));
		}

		if (rType == ewEXP)
		{
			GCRewardExperienceSend(lpUser->Index, rCount);
		}
	}


	gCashShop.CGCashShopPointRecv(lpObj->Index);
	GCFireworksSend(lpObj, lpObj->X, lpObj->Y);
	lpUser->ExWQuestNum[a]++;
	lpUser->ExWQuestStart[a] = false;
	this->GC_MainInfo(aIndex, true);
}
//// ----------------------------------------------------------------------------------------------
//
bool ExWinQuestSystem::NewDrop(int aIndexMob, int aIndexUser)
{
	LPOBJ lpUser = &gObj[aIndexUser];
	LPOBJ lpMonster = &gObj[aIndexMob];

	switch (lpMonster->Class)
	{
	case 78:
	case 53:
	case 79:
	case 80:
	case 82:
	case 502:
	case 493:
	case 494:
	case 495:
	case 496:
	case 497:
	case 498:
	case 499:
	case 500:
	case 501:
	{
		return false;
	}
	break;
	}

	for (int i = 0; i < this->iDropLoaded; i++)
	{
		int a = this->m_Drop[i].iAct;

		if (a < 0 || a >= 1)
		{
			continue;
		}

		if (lpUser->ExWQuestNum[a] >= this->m_Drop[i].iNeedQuest)
		{
			if (lpMonster->Level >= this->m_Drop[i].MonsterMinLevel && lpMonster->Level <= this->m_Drop[i].MonsterMaxLevel)
			{
				if (lpMonster->Map == this->m_Drop[i].MonsterMap || this->m_Drop[i].MonsterMap == -1)
				{
					if (rand() % 10000 < this->m_Drop[i].ItemDropRate)
					{
						int iLuck = 0;
						int iSkill = 0;
						int iOption = 0;
						int iLevel = 0;

						// ----
						if (this->m_Drop[i].ItemMaxLevel == this->m_Drop[i].ItemMinLevel)
						{
							iLevel = this->m_Drop[i].ItemMinLevel;
						}
						else
						{
							iLevel = this->m_Drop[i].ItemMinLevel + (rand() % (this->m_Drop[i].ItemMaxLevel - this->m_Drop[i].ItemMinLevel + 1));
						}

						// ----
						if (this->m_Drop[i].ItemLuck == 1)
						{
							if (rand() % 100 < 50)
							{
								iLuck = 1;
							}
						}
						// ----
						if (this->m_Drop[i].ItemSkill == 1)
						{
							if (rand() % 100 < 50)
							{
								iSkill = 1;
							}
						}
						// ----
						if (this->m_Drop[i].ItemMaxOption != 0)
						{
							if (rand() % 100 < 50)
							{
								iOption = rand() % this->m_Drop[i].ItemMaxOption + 1;
							}
						}

						int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpMonster);

						GDCreateItemSendLock(lpUser->Index, lpMonster->Map, (BYTE)lpMonster->X, (BYTE)lpMonster->Y, GET_ITEM(this->m_Drop[i].ItemType, this->m_Drop[i].ItemIndex), iLevel, this->m_Drop[i].ItemDur, iOption, iLuck, iSkill, aIndex, this->m_Drop[i].ItemExcellent, 0, 0, 0, 0, 0xFF, 0);

						return true;
					}
				}
			}
		}
	}

	return false;
}
void ExWinQuestSystem::CG_Action(BYTE* aRecv, int aIndex)
{
	if (!aRecv) return;

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}
	if (!this->Enable)
	{
		return;
	}
	CGPACKET_ACTION* lpMsg = (CGPACKET_ACTION*)aRecv;

	LPOBJ lpObj = &gObj[aIndex];

	int a = 0;
	int n = lpObj->ExWQuestNum[a];
	int m = lpMsg->DataQuest;

	if (!lpObj->ExWQuestStart[0]) return;

	if (GetTickCount() - lpObj->ActiontQuestTime < 500) return;
	lpObj->ActiontQuestTime = GetTickCount();

	switch (lpMsg->Type)
	{
	case 1:
	{

		if (lpObj->DSkipNhiemVu >= this->SkipNhiemVu)
		{
			//gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, gMessage.GlobalText(2839));
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2839));
			return;
		}

		// Kiểm tra nếu không đủ coin
		if (lpObj->Coin1 < this->PhiSkipWC || lpObj->Coin2 < this->PhiSkipWP || lpObj->Coin3 < this->PhiSkipGP)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
			return;
		}

		if (lpObj->Coin1 >= this->PhiSkipWC)
		{
			GDSetCoinSend(lpObj->Index, -this->PhiSkipWC, 0, 0,  "Tru Coin1 skip");
		}
		else if (lpObj->Coin2 >= this->PhiSkipWP)
		{
			GDSetCoinSend(lpObj->Index, 0, -this->PhiSkipWP, 0, "Tru Coin2 skip");
		}
		else if (lpObj->Coin3 >= this->PhiSkipGP)
		{
			GDSetCoinSend(lpObj->Index, 0, 0, -this->PhiSkipGP,  "Tru Coin3 skip");
		}
		else
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
		}


		if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(1122));	// de trong thung do 4x4 o
			return;
		}
		else
		{
			this->RewardQuestNoCondition(aIndex, m);
		}


		//==Skip NV
		//lpObj->ExWQuestNum[0]++;
		lpObj->ExWQuestStart[0] = false;
		lpObj->DSkipNhiemVu++;
		this->GC_MainInfo(aIndex, true);
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2840));
		GDCharacterInfoSaveSend(lpObj->Index);

		LogAdd(LOG_GREEN, "[%s] [%s] Skip NV %d/%d", lpObj->Account, lpObj->Name, lpObj->DSkipNhiemVu, this->SkipNhiemVu);

		return;
	}
	break;
	case 2:
	{
		if (lpObj->DNhanItemNV >= this->NhanLaiItem)
		{
			gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(2841));
			//LogAdd(LOG_RED, " %d > %d", lpObj->DNhanItemNV, this->NhanLaiItem);
			return;
		}
		

		if (this->ewdata[a][n].MissionType[m] != NangCapItem)
		{
			gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(2842));
			//LogAdd(LOG_RED, " Type NV  %d", this->ewdata[a][n].MissionType[m]);
			return;
		}

		if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(365));
			return;
		}

		int rType = this->ewdata[a][n].MissionType[m];
		int rItemType = this->ewdata[a][n].MissionID[m];
		int rItemIndex = this->ewdata[a][n].MissionIndex[m];
		int rItemLevel = this->ewdata[a][n].MissionLevel[m];
		int rItemSkill = 0;
		int rItemLuck = 0;
		int rItemOpt = 0;
		int rItemExcl = 0;
		int rCount = this->ewdata[a][n].MissionCount[m];

		int level, skill, luck, option, exc, set, socket;

		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

		ITEM_INFO TargetItem;
		gItemManager.GetInfo(GET_ITEM(rItemType, rItemIndex), &TargetItem);

		level = rItemLevel;
		skill = (rItemSkill ? TargetItem.m_wSkillIndex : 0);
		luck = rItemLuck;
		option = rItemOpt;
		exc = rItemExcl;
		set = 0;
		socket = 0;
		time_t t = time(NULL);
		localtime(&t);
		DWORD iTime = (DWORD)t + 10080 * 60;
		for (int n = 0; n < socket && socket <= MAX_SOCKET_OPTION; n++)
		{
			ItemSocketOption[n] = 0xFF;
		}

		////for (int d = 0; d < rCount; d++)
		//{
		GDCreateItemSendLock(aIndex, 0xEB, 0, 0, GET_ITEM(rItemType, rItemIndex), level, 0, skill, luck, option, -1, exc, set, 0, 0, ItemSocketOption, 0xFF, (iTime > 0 ? iTime : 0));
		//}

		lpObj->DNhanItemNV++;
		gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(2843));
		GDCharacterInfoSaveSend(lpObj->Index);
		return;

	}
	break;
	default:
		break;
	}

}
bool ExWinQuestSystem::CheckItemIsNangCap(int aIndex, DWORD Serial)
{
	LPOBJ lpUser = &gObj[aIndex];
	for (int a = 0; a < EW_MAX_MISSION; a++)
	{
		if (lpUser->ExWQuestCount[1][a] == Serial)
		{
			return 1;
		}

	}
	return 0;
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::SaveQuest(int aIndex, LPBYTE buf)
{
	//return;
	LPOBJ lpUser = &gObj[aIndex];

	int n = 0;
	BYTE Start = 0;
	WORD Number = 0;
	WORD Count = 0;

	for (int a = 0; a < 1; a++)
	{
		Start = lpUser->ExWQuestStart[a];
		buf[n] = Start;
		n++;
		WORD Number = lpUser->ExWQuestNum[a];
		buf[n] = SET_NUMBERHB(Number);
		n++;
		buf[n] = SET_NUMBERLB(Number);
		n++;
		for (int m = 0; m < EW_MAX_MISSION; m++)
		{
			Count = lpUser->ExWQuestCount[a][m];
			buf[n] = SET_NUMBERHB(Count);
			n++;
			buf[n] = SET_NUMBERLB(Count);
			n++;
		}
	}
}
//// ----------------------------------------------------------------------------------------------
//
void ExWinQuestSystem::LoadQuest(int aIndex, LPBYTE buf)
{
	//return;
	LPOBJ lpUser = &gObj[aIndex];
	int n = 0;

	for (int a = 0; a < 1; a++)
	{
		lpUser->ExWQuestStart[a] = buf[n];
		n++;
		lpUser->ExWQuestNum[a] = MAKE_NUMBERW(buf[n], buf[n + 1]);
		n += 2;
		for (int m = 0; m < EW_MAX_MISSION; m++)
		{
			lpUser->ExWQuestCount[a][m] = MAKE_NUMBERW(buf[n], buf[n + 1]);
			n += 2;
		}
	}

}
#endif
