#include "StdAfx.h"
#include "IGMU_LorenWar.h"
#include "DSProtocol.h"
#include "GuildClass.h"
#include "Map.h"
#include "MapServerManager.h"
#include "MemScript.h"
#include "Message.h"
#include "ServerInfo.h"
#include "SkillManager.h"
#include "ScheduleManager.h"
#include "Notice.h"
#include "Util.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Guild.h"
#include "CashShop.h"
#include "Monster.h"
#include "ItemBagManager.h"
#include "Gate.h"
#include "Union.h"
#include "ObjectManager.h"
#if(XT_EventGuildPvP)
XTGuildPvP gXTGuildPvP;

static int   s_LWRoundId = 0;
static DWORD s_LWLastStateTick = 0;

// team index tối đa bạn dùng 0..3 (ActiveTeam <= 4)
static DWORD s_TeamAliveLostTick[8] = { 0 };

XTGuildPvP::XTGuildPvP()
{
	this->aIndexNPC = -1;
	this->mBoss_Bonus.clear();
}


XTGuildPvP::~XTGuildPvP()
{
}
void XTGuildPvP::Init()
{
	if (this->m_Enable == 0)
	{
		this->SetState(EVENT_STATE_BLANK);
		gEventName.GlobalRemainTime(LOREN_WAR_TIME,-1);
	}
	else
	{
		this->SetState(EVENT_STATE_EMPTY);
	}
}

void XTGuildPvP::ClearBossBonus()
{
	if (this->mBoss_Bonus.empty()) return;
	for (int i = 0; i < this->mBoss_Bonus.size(); i++)
	{
		int aIndex = this->mBoss_Bonus[i].aIndex;
		if (gObjIsConnected(aIndex) == 1)
		{
			gObjDel(aIndex);
			this->mBoss_Bonus[i].aIndex = -1;
		}
	}
}
void XTGuildPvP::ClearConfigCache()
{
	this->m_TickCount = GetTickCount();
	this->m_State = 0;
	this->m_RemainTime = 0;
	this->m_StandTime = 0;
	this->m_CloseTime = 0;
	this->m_TickCount = 0;
	this->m_WarningTime = 0;
	this->m_EventTime = 0;
	//===Mess Clear
	this->m_MessageInfo.clear();
	this->m_StartTime.clear();
	this->m_Enable = 0;

	if (this->aIndexNPC != -1)
	{
		if (gObjIsConnected(this->aIndexNPC) == 1) //Neu Da Co NPC thi del
		{
			gObjDel(this->aIndexNPC);
		}
	}
	this->aIndexNPC = -1;
	this->m_NPC = 0;
	this->m_NPCMap = 0;
	this->m_NPCX = 0;
	this->m_NPCY = 0;
	this->m_NPCDir = 0;

	this->EventMap = -1;
	this->GuildMinPlayer = 0;
	this->ActiveTeam = 0;
	this->WaitingGate = 0;
	this->TeamGate[0] = -1;
	this->TeamGate[1] = -1;
	this->TeamGate[2] = -1;
	this->TeamGate[3] = -1;

	this->XoaDataEvent();
	this->mDataPostEvent.clear();
}
void XTGuildPvP::Load(char* FilePath)
{

	//Clear
	this->ClearConfigCache();
	//=============


	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}

	//--
	pugi::xml_node oEventGuildPVP = file.child("EventLorenWar");
	this->m_Enable = oEventGuildPVP.attribute("Enable").as_int();
	//--
	pugi::xml_node Message = oEventGuildPVP.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfo.insert(std::pair<int, MESSAGE_INFO>(info.Index, info));
	}

	pugi::xml_node EventPos = oEventGuildPVP.child("EventPos");
	for (pugi::xml_node Team = EventPos.child("Team"); Team; Team = Team.next_sibling())
	{
		EVENT_POS info;

		info.Team = Team.attribute("Team").as_int();
		info.PosX = Team.attribute("PosX").as_int();
		info.PosY = Team.attribute("PosY").as_int();
		info.PosTX = Team.attribute("PosTX").as_int();
		info.PosTY = Team.attribute("PosTY").as_int();

		this->mDataPostEvent.insert(std::pair<int, EVENT_POS>(info.Team, info));
	}
	//==== Load Time
	pugi::xml_node eEventTime = oEventGuildPVP.child("EventTime");
	for (pugi::xml_node rEventTime = eEventTime.child("Time"); rEventTime; rEventTime = rEventTime.next_sibling()) {
		TIME info;
		info.Year = rEventTime.attribute("Year").as_int();
		info.Month = rEventTime.attribute("Month").as_int();
		info.Day = rEventTime.attribute("Day").as_int();
		info.DayOfWeek = rEventTime.attribute("DayOfWeek").as_int();
		info.Hour = rEventTime.attribute("Hour").as_int();
		info.Minute = rEventTime.attribute("Minute").as_int();
		info.Second = rEventTime.attribute("Second").as_int();
		this->m_StartTime.push_back(info);
	}
	//-Config
	pugi::xml_node eEvenNPC = oEventGuildPVP.child("EvenNPC");
	this->m_NPC = eEvenNPC.attribute("NPCClass").as_int();
	this->m_NPCMap = eEvenNPC.attribute("NPCMap").as_int();
	this->m_NPCX = eEvenNPC.attribute("NPCX").as_int();
	this->m_NPCY = eEvenNPC.attribute("NPCY").as_int();
	this->m_NPCDir = eEvenNPC.attribute("NPCDir").as_int();

	//-Config Time
	pugi::xml_node eEventStage = oEventGuildPVP.child("EventStage");
	this->m_WarningTime = eEventStage.attribute("WarningTime").as_int();
	this->m_StandTime = eEventStage.attribute("StandTime").as_int();
	this->m_EventTime = eEventStage.attribute("EventTime").as_int();
	this->m_CloseTime = eEventStage.attribute("CloseTime").as_int();
	//-Config All
	pugi::xml_node eEvenConfigAll = oEventGuildPVP.child("EventConfig");
	this->EventMap = eEvenConfigAll.attribute("EventMap").as_int();
	this->GuildMinPlayer = eEvenConfigAll.attribute("GuildMinPlayer").as_int();
	this->ActiveTeam = eEvenConfigAll.attribute("ActiveTeam").as_int();
	this->WaitingGate = eEvenConfigAll.attribute("WaitingGate").as_int();
	this->TeamGate[0] = eEvenConfigAll.attribute("TeamGate1").as_int();
	this->TeamGate[1] = eEvenConfigAll.attribute("TeamGate2").as_int();
	this->TeamGate[2] = eEvenConfigAll.attribute("TeamGate3").as_int();
	this->TeamGate[3] = eEvenConfigAll.attribute("TeamGate4").as_int();

	//-Config Yeu Cau
	pugi::xml_node eEventYeuCau = oEventGuildPVP.child("EventYeuCau");
	this->ReqZen = eEventYeuCau.attribute("ReqZen").as_int();
	this->ReqWC = eEventYeuCau.attribute("ReqWC").as_int();
	this->ReqWP = eEventYeuCau.attribute("ReqWP").as_int();
	this->ReqGP = eEventYeuCau.attribute("ReqGP").as_int();
	this->ReqItemIndex = eEventYeuCau.attribute("ReqItemIndex").as_int();
	this->ReqItemLevel = eEventYeuCau.attribute("ReqItemLevel").as_int();
	this->ReqItemCount = eEventYeuCau.attribute("ReqItemCount").as_int();
	this->MinLevel = eEventYeuCau.attribute("MinLevel").as_int();
	this->MaxLevel = eEventYeuCau.attribute("MaxLevel").as_int();
	this->MinReset = eEventYeuCau.attribute("MinReset").as_int();
	this->MaxReset = eEventYeuCau.attribute("MaxReset").as_int();
	this->MinMasterReset = eEventYeuCau.attribute("MinMasterReset").as_int();
	this->MaxMasterReset = eEventYeuCau.attribute("MaxMasterReset").as_int();

	//-Config Phan Thuong Khi Kill
	pugi::xml_node eEventRewardKill = oEventGuildPVP.child("EventRewardKill");
	this->BonusKill[0] = eEventRewardKill.attribute("WC").as_int();
	this->BonusKill[1] = eEventRewardKill.attribute("WP").as_int();
	this->BonusKill[2] = eEventRewardKill.attribute("GP").as_int();
	this->BonusEventItemBag = eEventRewardKill.attribute("EventItemBag").as_int();
	//-Config Phan Thuong Khi Team WIn
	pugi::xml_node eEventRewardTeam = oEventGuildPVP.child("EventRewardTeamWin");
	this->MinSkill = eEventRewardTeam.attribute("MinKill").as_int();
	this->Coin1 = eEventRewardTeam.attribute("WC").as_int();
	this->Coin2 = eEventRewardTeam.attribute("WP").as_int();
	this->Coin3 = eEventRewardTeam.attribute("GP").as_int();
	this->EventItemBag = eEventRewardTeam.attribute("EventItemBag").as_int();
	//-Config Phan Thuong Khi Team Lose
	pugi::xml_node eEventRewardTeamL = oEventGuildPVP.child("EventRewardTeamLose");
	this->MinSkillL = eEventRewardTeamL.attribute("MinKill").as_int();
	this->Coin1L = eEventRewardTeamL.attribute("WC").as_int();
	this->Coin2L = eEventRewardTeamL.attribute("WP").as_int();
	this->Coin3L = eEventRewardTeamL.attribute("GP").as_int();
	this->EventItemBagL = eEventRewardTeamL.attribute("EventItemBag").as_int();
	//============
	this->ClearBossBonus();
	this->mBoss_Bonus.clear();
	pugi::xml_node eBossBonus = oEventGuildPVP.child("BossBonus");
	for (pugi::xml_node rMob = eBossBonus.child("Mob"); rMob; rMob = rMob.next_sibling()) {
		DATA_BOSS_BONUS info;
		info.MonterID = rMob.attribute("MonterID").as_int();
		info.PosX = rMob.attribute("PosX").as_int();
		info.PosY = rMob.attribute("PosY").as_int();
		info.Range = rMob.attribute("Range").as_int();
		info.BonusKill = rMob.attribute("BonusKill").as_int();
		info.WC = rMob.attribute("WC").as_int();
		info.WP = rMob.attribute("WP").as_int();
		info.GP = rMob.attribute("GP").as_int();
		info.EventItemBag = rMob.attribute("EventItemBag").as_int();
		info.aIndex = -1; //Cache aIndex;
		this->mBoss_Bonus.push_back(info);
	}

	pugi::xml_node eCenter = oEventGuildPVP.child("CenterControl");

	this->CenterEnable = eCenter.attribute("Enable").as_int();
	this->CenterPosX = eCenter.attribute("PosX").as_int();
	this->CenterPosY = eCenter.attribute("PosY").as_int();
	this->CenterPosTX = eCenter.attribute("PosTX").as_int();
	this->CenterPosTY = eCenter.attribute("PosTY").as_int();
	this->CenterPointPerPlayer = eCenter.attribute("PointPerPlayer").as_int();
	this->CenterMaxPlayerCount = eCenter.attribute("MaxPlayerCount").as_int();

	this->Init();
	this->aIndexNPC = gObjAddMonster(this->m_NPCMap);

	LogAdd(LOG_BLUE, "[LorenWarEvent] %d Load OK Pos (%d) BonusBoss (%d)", this->m_Enable, this->mDataPostEvent.size(), this->mBoss_Bonus.size());
}
char* XTGuildPvP::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO>::iterator it = this->m_MessageInfo.find(index);

	if (it == this->m_MessageInfo.end())
	{
		char Error[256];
		wsprintf(Error, "Could not find message %d!", index);
		return Error;
	}
	else
	{
		return it->second.Message;
	}
}


bool XTGuildPvP::CheckInCenter(int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
		return false;

	LPOBJ lpObj = &gObj[aIndex];

	/*LogAdd(LOG_RED,
		"[CENTER][CFG] Enable=%d Map=%d Zone=(%d,%d)-(%d,%d) Point=%d Max=%d",
		this->CenterEnable,
		this->EventMap,
		this->CenterPosX,
		this->CenterPosY,
		this->CenterPosTX,
		this->CenterPosTY,
		this->CenterPointPerPlayer,
		this->CenterMaxPlayerCount);*/

	if (lpObj->Map != this->EventMap)
		return false;

	if (lpObj->X >= this->CenterPosX &&
		lpObj->X <= this->CenterPosTX &&
		lpObj->Y >= this->CenterPosY &&
		lpObj->Y <= this->CenterPosTY)
	{
		return true;
	}

	return false;
}

void XTGuildPvP::XoaDataEvent() // OK
{
	this->CountTeam = 0;

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (gObjIsConnected(it->second.Index))
		{
			gObjMoveGate(it->second.Index, 17);
		}

	}
	this->ClearBossBonus();
	this->mDataUserGuildPvP.clear();
	this->mDataGuildPvP.clear();
}

bool XTGuildPvP::CheckEnteredUser(int aIndex) // OK
{
	return ((this->GetUser(aIndex) == 0) ? 0 : 1);
}
bool XTGuildPvP::CheckPlayerJoined(LPOBJ lpObj, LPOBJ lpTarget)
{
	if (lpObj->Index == lpTarget->Index)
	{
		return 0;
	}
	if (this->GetState() != EVENT_STATE_START)
	{
		return 0;
	}
	if (this->EventMap == lpObj->Map)
	{
		//LogAdd(LOG_RED, "Get Target PK lpObj %s lpTarget %s",lpObj->Name, lpTarget->Name);
		std::map<int, EVENT_USER>::iterator TeamA = this->mDataUserGuildPvP.find(lpObj->Index);
		std::map<int, EVENT_USER>::iterator TeamB = this->mDataUserGuildPvP.find(lpTarget->Index);

		if (TeamA != this->mDataUserGuildPvP.end() && TeamB != this->mDataUserGuildPvP.end())
		{
			if (TeamA->second.Team != TeamB->second.Team)
			{
				return 1;
			}
		}
	}
	return 0;
}

void XTGuildPvP::CongDiemTeam(int TeamNumber, int Point)
{
	for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin();
		it != this->mDataGuildPvP.end(); ++it)
	{
		if (it->second.Team == TeamNumber)
		{
			it->second.DiemKill += Point;

		/*	LogAdd(LOG_RED,
				"[POINT ADD] Guild=%s Team=%d Add=%d NewTotal=%d",
				it->second.GuildName,
				TeamNumber,
				Point,
				it->second.DiemKill);*/
		}
	}
}


XTGuildPvP::DataTeamThamGia* XTGuildPvP::GetTopTeamWin()
{
	DataTeamThamGia* GetTop = nullptr;
	int maxDiemKill = 0;
	for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin(); it != this->mDataGuildPvP.end(); ++it)
	{
		if (it->second.DiemKill > maxDiemKill)
		{
			maxDiemKill = it->second.DiemKill;
			GetTop = &it->second;
		}
	}

	return GetTop;
}

void XTGuildPvP::CalcUserRank() // OK
{
	this->mDataTop10Kill.clear();
	for (std::map<int, EVENT_USER>::iterator itA = this->mDataUserGuildPvP.begin(); itA != this->mDataUserGuildPvP.end(); ++itA)
	{
		if (OBJECT_RANGE(itA->second.Index) == 0)
		{
			continue;
		}

		int rank = this->mDataUserGuildPvP.size();
		int CountA = std::distance(this->mDataUserGuildPvP.begin(), itA);

		std::map<int, EVENT_USER>::iterator itB = this->mDataUserGuildPvP.begin();
		while (itB != this->mDataUserGuildPvP.end())
		{
			if (OBJECT_RANGE(itB->second.Index) == 0 || itA == itB)
			{
				--rank;
				++itB;
				continue;
			}

			if (itA->second.Kills > itB->second.Kills || (itA->second.Kills == itB->second.Kills && CountA < std::distance(this->mDataUserGuildPvP.begin(), itB)))
			{
				--rank;
			}

			++itB;
		}

		itA->second.Rank = (rank + 1);
		if (itA->second.Rank >= 1 && itA->second.Rank <= 10)
		{
			this->mDataTop10Kill.push_back(itA->second);
			//LogAdd(LOG_RED, "GETRANK %d [%s]", itA->second.Rank, gObj[itA->second.Index].Name);
		}
	}

}
bool XTGuildPvP::GetUserRespawnLocation(LPOBJ lpObj, int* gate, int* map, int* x, int* y, int* dir, int* level) // OK
{
	if (this->m_Enable == 0)
	{
		return 0;
	}

	if (this->GetState() != EVENT_STATE_START)
	{
		return 0;
	}

	EVENT_USER* lpUser = this->GetUser(lpObj->Index);

	if (lpUser == 0)
	{
		return 0;
	}

	if (gGate.GetGate(lpUser->Gate, gate, map, x, y, dir, level) != 0)
	{
		return 1;
	}

	return 0;
}
void XTGuildPvP::UserDieProc(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (this->m_Enable == 0)
	{
		return;
	}

	if (this->GetState() != EVENT_STATE_START)
	{
		return;
	}
	std::map<int, EVENT_USER>::iterator TeamA = this->mDataUserGuildPvP.find(lpObj->Index);
	std::map<int, EVENT_USER>::iterator TeamB = this->mDataUserGuildPvP.find(lpTarget->Index); //Nguoi Kill
	if (TeamA == this->mDataUserGuildPvP.end() || TeamB == this->mDataUserGuildPvP.end())
	{
		return;
	}

	//==Cong Diem Team
	this->CongDiemTeam(TeamB->second.Team);
	TeamA->second.Deaths++;
	TeamB->second.Kills++;
	//=== Cong Coin Kill
	if (this->BonusKill[0] > 0 || this->BonusKill[1] > 0 || this->BonusKill[2] > 0)
	{
		GDSetCoinSend(TeamB->second.Index, this->BonusKill[0], this->BonusKill[1], this->BonusKill[2], "GuildPVPCongCoinKill");
	}
	if (this->BonusEventItemBag != -1)
	{
		gItemBagManager.DropItemByIndexItemBag(this->BonusEventItemBag, lpTarget); //Gui Item cho NV
	}
	//== Tinh Toan Rank
	this->CalcUserRank();
	this->SendBXHVeClient();
	this->SendInfoKillUser(TeamA->second.Index);
	this->SendInfoKillUser(TeamB->second.Index);
	this->SendInfoTeamPvP();
}
XTGuildPvP::EVENT_USER* XTGuildPvP::GetUser(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}
	std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.find(aIndex);

	if (it != this->mDataUserGuildPvP.end())
	{
		return &it->second;
	}

	return 0;
}
void XTGuildPvP::NoticeSendToAll(int type, char* message, ...) // OK
{
	char buff[256];

	va_list arg;
	va_start(arg, message);
	vsprintf_s(buff, message, arg);
	va_end(arg);

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index) != 0)
		{
			gNotice.GCNoticeSend(it->second.Index, type, 0, 0, 0, 0, 0, buff);
		}

	}

}
bool XTGuildPvP::CheckXYTeam(int TeamNumber, int aIndex) // OK
{

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Map != this->EventMap)
	{
		return 0;
	}

	std::map<int, EVENT_POS>::iterator it = this->mDataPostEvent.find(TeamNumber);

	if (it != this->mDataPostEvent.end())
	{
		if (lpObj->X >= it->second.PosX && lpObj->X <= it->second.PosTX && lpObj->Y >= it->second.PosY && lpObj->Y <= it->second.PosTY)
		{
			//LogAdd(LOG_RED, "%s vào khu vuc team %d", lpObj->Name, TeamNumber);
			return 1;
		}
	}
	return 0;
}
bool XTGuildPvP::CheckViTriTeam(int TeamNumber, int aIndex)
{

	switch (TeamNumber)
	{
	case 0:
	{
		if (this->CheckXYTeam(2, aIndex) || this->CheckXYTeam(3, aIndex) || this->CheckXYTeam(4, aIndex))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(16));
			return 1;
		}
	}
	break;
	case 1:
	{
		if (this->CheckXYTeam(1, aIndex) || this->CheckXYTeam(3, aIndex) || this->CheckXYTeam(4, aIndex))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(16));
			return 1;
		}
	}
	break;
	case 2:
	{
		if (this->CheckXYTeam(1, aIndex) || this->CheckXYTeam(2, aIndex) || this->CheckXYTeam(4, aIndex))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(16));
			return 1;
		}
	}
	break;
	case 3:
	{
		if (this->CheckXYTeam(1, aIndex) || this->CheckXYTeam(2, aIndex) || this->CheckXYTeam(3, aIndex))
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(16));
			return 1;
		}
	}
	break;
	default:
		break;
	}
	return 0;
}
void XTGuildPvP::CheckUser() // OK
{
	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index) == 0)
		{
			continue;
		}

		if (gObjIsConnected(it->second.Index) == 0)
		{
			this->DelUser(it->second.Index);
			continue;
		}

		if (CheckViTriTeam(it->second.Team, it->second.Index) == 1 && this->GetState() == EVENT_STATE_START)//
		{
			if (gObjIsConnected(it->second.Index))
			{
				gObjMoveGate(it->second.Index, it->second.Gate);
			}
		}

		if (gObj[it->second.Index].Map != this->EventMap && this->GetState() > EVENT_STATE_STAND)
		{
			this->DelUser(it->second.Index);
			continue;
		}
	}
}
bool XTGuildPvP::AddUser(int aIndex, int TeamNumber) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	if (this->GetUser(aIndex) != 0)
	{
		return 0;
	}
	EVENT_USER info;
	info.Index = aIndex;
	info.Available = 1;
	info.Team = TeamNumber;
	info.Kills = 0;
	info.Deaths = 0;
	info.Rank = 0;
	info.Gate = this->TeamGate[TeamNumber];
	this->mDataUserGuildPvP.insert(std::pair<int, EVENT_USER>(info.Index, info));
	gObjMoveGate(aIndex, this->WaitingGate);
	return 1;
}
bool XTGuildPvP::DelUser(int aIndex) // OK
{
	std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.find(aIndex);

	if (it != this->mDataUserGuildPvP.end())
	{
		gObjMoveGate(aIndex, 17);
		this->mDataUserGuildPvP.erase(it);
		return 1;
	}
	return 0;
}
bool XTGuildPvP::AddMob(int aIndex, int Class, int Map, int PosX, int PosY, int Dir)
{

	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	LPOBJ lpMonster = &gObj[aIndex];

	int px = PosX;
	int py = PosY;

	lpMonster->PosNum = -1;
	lpMonster->X = px;
	lpMonster->Y = py;
	lpMonster->TX = px;
	lpMonster->TY = py;
	lpMonster->OldX = px;
	lpMonster->OldY = py;
	lpMonster->StartX = px;
	lpMonster->StartY = py;
	lpMonster->MaxRegenTime = 0;
	lpMonster->RegenTime = GetTickCount();
	lpMonster->ActionState.Emotion = 1;
	lpMonster->ActionState.EmotionCount = 15;
	lpMonster->Dir = (Dir == 99) ? rand() % 8 : Dir;
	lpMonster->Map = Map;
	if (Dir == 99)
	{
		lpMonster->MonsterDeleteTime = GetTickCount() + (this->m_RemainTime * 1000);
	}
	if (gObjSetMonster(aIndex, Class) == 0)
	{
		gObjDel(aIndex);
		return 0;
	}
	return 1;
}
void XTGuildPvP::MoveToGateStart()
{
	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index) != 0)
		{
			gObjMoveGate(it->second.Index, it->second.Gate);
		}

	}
}
void XTGuildPvP::MainProc()
{
	if (!this->m_Enable) return;

	if ((GetTickCount() - this->m_TickCount) >= 1000)
	{
		//=== Tao NPC
		if (this->aIndexNPC != -1)
		{
			if (gObjIsConnected(this->aIndexNPC) == 0) //Chua Co NPC
			{
				if (!this->AddMob(this->aIndexNPC, this->m_NPC, this->m_NPCMap, this->m_NPCX, this->m_NPCY, this->m_NPCDir))
				{
					LogAdd(LOG_RED, "[XTGuildPvP] Ko tao duoc NPC");
					this->aIndexNPC = -1;
				}
				//gObjDel(bIndex);
			}
		}
		this->m_TickCount = GetTickCount();

		this->m_RemainTime = (int)difftime(this->TargetTime, time(0));

		if (this->m_Enable == 0)
		{
			if (gEventName.GlobalRemainTime(LOREN_WAR_TIME) != -1)
			{
				gEventName.GlobalRemainTime(LOREN_WAR_TIME,-1);
			}
		}
		else
		{
			if (this->m_State == EVENT_STATE_EMPTY)
			{
				gEventName.GlobalRemainTime(LOREN_WAR_TIME, this->m_RemainTime);
			}
			else
			{
				if (gEventName.GlobalRemainTime(LOREN_WAR_TIME) != 0)
				{
					gEventName.GlobalRemainTime(LOREN_WAR_TIME,0);
				}
			}
		}

		switch (this->m_State)
		{
		case EVENT_STATE_EMPTY:
			this->ProcState_EMPTY();
			break;
		case EVENT_STATE_STAND:
			this->ProcState_STAND();
			break;
		case EVENT_STATE_START:
			this->ProcState_START();
			break;
		case EVENT_STATE_CLEAN:
			this->ProcState_CLEAN();
			break;
		}
	}
}

void XTGuildPvP::ProcState_EMPTY() // Cacl Time
{
	//this->CheckUser();
	if (this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime * 60))
	{


		if ((this->AlarmMinSave = (((this->m_RemainTime % 60) == 0) ? ((this->m_RemainTime / 60) - 1) : (this->m_RemainTime / 60))) != this->AlarmMinLeft)
		{
			this->AlarmMinLeft = this->AlarmMinSave;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(8), (this->AlarmMinLeft + 1));
			//gNotice.GCNoticeSendToAll(0,0,0,0,0,0,gMessage.GlobalText(826));
		}
	}

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(10));
		this->NoticeSendToAll(1, this->GetMessage(11), this->m_StandTime);
		this->SetState(EVENT_STATE_STAND);
	}
}
void XTGuildPvP::ProcState_STAND() // Reg Wait
{
	//this->CheckUser();

	if (this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime * 60))
	{


		if ((this->AlarmMinSave = (((this->m_RemainTime % 60) == 0) ? ((this->m_RemainTime / 60) - 1) : (this->m_RemainTime / 60))) != this->AlarmMinLeft)
		{
			this->AlarmMinLeft = this->AlarmMinSave;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(14), (this->AlarmMinLeft + 1));
			//gNotice.GCNoticeSendToAll(0,0,0,0,0,0,gMessage.GlobalText(826));
		}
	}
	if (this->m_RemainTime <= 0)
	{
		if (this->mDataGuildPvP.size() >= 2)
		{
			this->MoveToGateStart();
			this->NoticeSendToAll(0, this->GetMessage(12));
			this->SetState(EVENT_STATE_START);
		}
		else
		{
			LogAdd(LOG_RED, "Guild THam Gia Size %d Count(%d)", this->mDataGuildPvP.size(), this->CountTeam);
			this->NoticeSendToAll(0, this->GetMessage(9));
			this->SetState(EVENT_STATE_EMPTY);
		}
	}
}
void XTGuildPvP::ProcState_START() // Action Event
{
	/*LogAdd(LOG_RED,
		"[CENTER][TICK] State=%d Remain=%d UserSize=%d",
		this->m_State,
		this->m_RemainTime,
		this->mDataUserGuildPvP.size());*/


	this->CheckUser();

	// ====== NEW CENTER CONTROL LOGIC ======
	if (this->CenterEnable && this->GetState() == EVENT_STATE_START)
	{
		/*LogAdd(LOG_RED,
			"[CENTER][TICK] Remain=%d UserSize=%d",
			this->m_RemainTime,
			this->mDataUserGuildPvP.size());

		LogAdd(LOG_RED,
			"[CENTER][CFG] Map=%d Zone=(%d,%d)-(%d,%d)",
			this->EventMap,
			this->CenterPosX,
			this->CenterPosY,
			this->CenterPosTX,
			this->CenterPosTY);*/

		std::map<int, int> TeamCount;

		for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin();
			it != this->mDataUserGuildPvP.end(); ++it)
		{
			if (!OBJECT_RANGE(it->second.Index))
				continue;

			if (!gObjIsConnected(it->second.Index))
				continue;

			LPOBJ lpObj = &gObj[it->second.Index];

			// Chỉ tính player còn sống
			if (lpObj->Live == 0)
				continue;

			/*LogAdd(LOG_RED,
				"[CENTER][CHECK] %s Map=%d X=%d Y=%d Team=%d",
				lpObj->Name,
				lpObj->Map,
				lpObj->X,
				lpObj->Y,
				it->second.Team);*/

			if (this->CheckInCenter(it->second.Index))
			{
				/*LogAdd(LOG_RED,
					"[CENTER][INSIDE] %s Team=%d",
					lpObj->Name,
					it->second.Team);*/

				TeamCount[it->second.Team]++;
			}
		}

		for (std::map<int, int>::iterator it = TeamCount.begin();
			it != TeamCount.end(); ++it)
		{
			int team = it->first;
			int count = it->second;

			if (count > this->CenterMaxPlayerCount)
				count = this->CenterMaxPlayerCount;

			int point = count * this->CenterPointPerPlayer;

			/*LogAdd(LOG_RED,
				"[CENTER][ADDPOINT] Team=%d Count=%d AddPoint=%d",
				team,
				count,
				point);*/

			if (point > 0)
			{
				this->CongDiemTeam(team, point);
			}
		}

		this->SendInfoTeamPvP();
	}

	// ====== END CENTER CONTROL ======

	/*if (this->mDataUserGuildPvP.empty())
	{
		this->SetState(EVENT_STATE_EMPTY);
		return;
	}*/

	// Nếu số team còn lại < 2 thì kết thúc
	/*if (this->mDataGuildPvP.size() < 2)
	{
		LogAdd(LOG_RED, "[LorenWar] Only 1 team left -> CLEAN");
		this->SetState(EVENT_STATE_CLEAN);
		return;
	}*/


	/*if (this->mDataUserGuildPvP.size() == 1)
	{
		this->SetState(EVENT_STATE_CLEAN);
		return;
	}*/

	std::map<int, int> teamAlive;

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin();
		it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (!OBJECT_RANGE(it->second.Index))
			continue;

		if (!gObjIsConnected(it->second.Index))
			continue;

		teamAlive[it->second.Team]++;
	}

	// LOG team alive mỗi tick (có thể comment nếu spam)
	/*{
		LogAdd(LOG_RED,
			"[LorenWar][ALIVE] Round=%d TeamAliveCount=%d UserSize=%d GuildSize=%d",
			s_LWRoundId, (int)teamAlive.size(),
			(int)this->mDataUserGuildPvP.size(), (int)this->mDataGuildPvP.size());
	}*/

	// Grace time: nếu chỉ còn 1 team alive liên tục > 8s mới CLEAN
	if (teamAlive.size() <= 1)
	{
		DWORD now = GetTickCount();

		if (s_TeamAliveLostTick[0] == 0)
		{
			s_TeamAliveLostTick[0] = now;
		}
		else if (now - s_TeamAliveLostTick[0] > 8000)
		{
			LogAdd(LOG_RED,
				"[LorenWar][FIX] Only 1 or 0 team alive >8s -> CLEAN");

			this->SetState(EVENT_STATE_CLEAN);
			s_TeamAliveLostTick[0] = 0;
			return;
		}
	}
	else
	{
		s_TeamAliveLostTick[0] = 0;
	}


	if (this->m_RemainTime <= 0)
	{
		this->NoticeSendToAll(0, this->GetMessage(13));
		this->SetState(EVENT_STATE_CLEAN);
	}
}
void XTGuildPvP::ProcState_CLEAN() // Clear
{
	this->CheckUser();

	if (this->m_RemainTime <= 0)
	{
		this->SetState(EVENT_STATE_EMPTY);
	}
}
void XTGuildPvP::SetState(int state) // OK
{
	switch ((this->m_State = state))
	{
	case EVENT_STATE_EMPTY:
		this->SetState_EMPTY();
		break;
	case EVENT_STATE_STAND:
		this->SetState_STAND();
		break;
	case EVENT_STATE_START:
		this->SetState_START();
		break;
	case EVENT_STATE_CLEAN:
		this->SetState_CLEAN();
		break;
	}
}
void XTGuildPvP::SetState_EMPTY() // Set CaclTime
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->CheckSync();
	this->XoaDataEvent();
}
void XTGuildPvP::SetState_STAND()
{
	this->EnterEnabled = 1;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	// ===== RESET TEAM DATA FOR NEW ROUND =====
	//LogAdd(LOG_RED, "[LorenWar] RESET TEAM POINTS FOR NEW ROUND");

	// Chỉ reset điểm – KHÔNG clear team
	for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin();
		it != this->mDataGuildPvP.end(); ++it)
	{
		it->second.DiemKill = 0;
	}

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin();
		it != this->mDataUserGuildPvP.end(); ++it)
	{
		it->second.Kills = 0;
		it->second.Deaths = 0;
		it->second.Rank = 0;
	}

	this->m_RemainTime = this->m_StandTime * 60;

	this->SendInfoTeamPvP();

	this->SendTimeEventAll(this->m_RemainTime, this->m_State);

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}
void XTGuildPvP::SetState_START()
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->m_RemainTime = this->m_EventTime * 60;
	this->AddBossBonus();
	this->SendInfoTeamPvP();
	this->SendTimeEventAll(this->m_RemainTime, this->m_State);

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}
void XTGuildPvP::SetState_CLEAN() //==Trao Thuong
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	//===Lay Data Team Win
	DataTeamThamGia* GTop1 = this->GetTopTeamWin();

	if (GTop1 == nullptr)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(17));
		return;
	}
	//==Thuong Top 1
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(15), GTop1->GuildName, GTop1->DiemKill);
	//this->NoticeSendToAll(0, this->GetMessage(15), GTop1->GuildName, GTop1->DiemKill);
	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index) != 0)
		{
			gObjViewportListProtocolCreate(&gObj[it->second.Index]);
			gObjectManager.CharacterUpdateMapEffect(&gObj[it->second.Index]);
			LPOBJ lpObj = &gObj[it->second.Index];

			if (it->second.Team == GTop1->Team)
			{
				if (it->second.Kills >= this->MinSkill)
				{
					if (this->Coin1 > 0 || this->Coin2 > 0 || this->Coin3 > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1, this->Coin2, this->Coin3, "GuildPVPTeamWIN");
					}
					if (this->EventItemBag != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->EventItemBag, lpObj); //Gui Item cho NV
					}
				}

			}
			else //Lose
			{
				if (it->second.Kills >= this->MinSkillL)
				{
					if (this->Coin1L > 0 || this->Coin2L > 0 || this->Coin3L > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1L, this->Coin2L, this->Coin3L, "ThanMaChienTeamLOSE");
					}
					if (this->EventItemBagL != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->EventItemBagL, lpObj); //Gui Item cho NV
					}
				}
			}
			//GDRankingThanMaChienSaveSend(lpObj->Index, this->User[n].Kills, this->User[n].Deaths); //Update Ranking DB

		}
	}



	this->m_RemainTime = this->m_CloseTime * 60;

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
	this->SendInfoTeamPvP();
	this->SendTimeEventAll(this->m_RemainTime, this->m_State);
}
void XTGuildPvP::SendTimeEventAll(int time, int State, int aIndex)
{

	BYTE send[4096];

	PMSG_COUNTLIST_GUILDPVP pMsg;

	pMsg.header.set(0xD3, 0x1D, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;
	pMsg.TypeSend = eSendTime;

	//===
	DATA_TIME_SEND info;
	info.Map = this->EventMap;
	info.TimeCount = time;
	info.State = State;

	pMsg.Count++;
	memcpy(&send[size], &info, sizeof(info));
	size += sizeof(info);
	//=====


	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));


	if (aIndex != -1)
	{
		if (OBJECT_RANGE(aIndex) != 0)
		{
			DataSend(aIndex, send, size);
		}
	}
	else
	{
		for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
		{
			if (OBJECT_RANGE(it->second.Index) != 0)
			{
				DataSend(it->second.Index, send, size);
			}

		}
	}
}

//void XTGuildPvP::SendInfoTeamPvP(int aIndex)
//{
//
//	BYTE send[4096];
//
//	PMSG_COUNTLIST_GUILDPVP pMsg;
//
//	pMsg.header.set(0xD3, 0x1D, 0);
//
//	int size = sizeof(pMsg);
//
//	pMsg.Count = 0;
//	pMsg.TypeSend = eSendInfoTeamPvP;
//
//
//
//	//for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin(); it != this->mDataGuildPvP.end(); ++it)
//	//{
//	//	GUILD_INFO_STRUCT* InfoGuild = gGuildClass.SearchGuild_Number(it->second.GuildNumber);
//	//	if (InfoGuild == 0)
//	//	{
//	//		continue;
//	//	}
//	//	//===
//	//	DATA_INFOTEAMPVP_SEND info;
//	//	info.TongPoint = it->second.DiemKill;
//	//	memcpy(&info.GuildMark, InfoGuild->Mark, sizeof(info.GuildMark));
//	//	memcpy(&info.GuildName, InfoGuild->Name, sizeof(info.GuildName));
//
//	//	pMsg.Count++;
//	//	memcpy(&send[size], &info, sizeof(info));
//	//	size += sizeof(info);
//	//	//=====
//	//}
//
//
//	for (int team = 0; team < this->ActiveTeam; team++)
//	{
//
//		for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin();
//			it != this->mDataGuildPvP.end(); ++it)
//		{
//			if (it->second.Team != team)
//				continue;
//
//			GUILD_INFO_STRUCT* InfoGuild = gGuildClass.SearchGuild_Number(it->second.GuildNumber);
//			if (InfoGuild == 0)
//				continue;
//
//		
//
//			DATA_INFOTEAMPVP_SEND info;
//			info.TongPoint = it->second.DiemKill;
//			memcpy(&info.GuildMark, InfoGuild->Mark, sizeof(info.GuildMark));
//			memcpy(&info.GuildName, InfoGuild->Name, sizeof(info.GuildName));
//
//			pMsg.Count++;
//			memcpy(&send[size], &info, sizeof(info));
//			size += sizeof(info);
//
//			break;
//		}
//	}
//
//	pMsg.header.size[0] = SET_NUMBERHB(size);
//	pMsg.header.size[1] = SET_NUMBERLB(size);
//	// ---
//	memcpy(send, &pMsg, sizeof(pMsg));
//
//
//	if (aIndex != -1)
//	{
//		if (OBJECT_RANGE(aIndex) != 0)
//		{
//			DataSend(aIndex, send, size);
//		}
//	}
//	else
//	{
//		for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
//		{
//			if (OBJECT_RANGE(it->second.Index) != 0)
//			{
//				DataSend(it->second.Index, send, size);
//			}
//
//		}
//	}
//}

void XTGuildPvP::SendInfoTeamPvP(int aIndex)
{
	BYTE send[4096];

	PMSG_COUNTLIST_GUILDPVP pMsg;
	pMsg.header.set(0xD3, 0x1D, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;
	pMsg.TypeSend = eSendInfoTeamPvP;

	// Gửi theo team index 0 → ActiveTeam-1
	for (int team = 0; team < this->ActiveTeam; team++)
	{
		for (std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.begin();
			it != this->mDataGuildPvP.end(); ++it)
		{
			if (it->second.Team != team)
				continue;

			GUILD_INFO_STRUCT* InfoGuild = gGuildClass.SearchGuild_Number(it->second.GuildNumber);
			if (!InfoGuild)
				break;

			DATA_INFOTEAMPVP_SEND info;
			memset(&info, 0, sizeof(info));
			info.TongPoint = (DWORD)it->second.DiemKill;
			info.Team = (BYTE)it->second.Team;

			memcpy(&info.GuildMark, InfoGuild->Mark, sizeof(info.GuildMark));
			memcpy(&info.GuildName, InfoGuild->Name, sizeof(info.GuildName));

			// chống tràn buffer
			if (size + (int)sizeof(info) > (int)sizeof(send))
				break;

			pMsg.Count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);

			break;
		}

	}

	/*LogAdd(LOG_RED, "[SEND] size=%d struct=%d count=%d",
		sizeof(DATA_INFOTEAMPVP_SEND),
		pMsg.header.size,
		pMsg.Count);*/

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));

	if (aIndex != -1)
	{
		if (OBJECT_RANGE(aIndex))
			DataSend(aIndex, send, size);
		return;
	}

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin();
		it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index))
			DataSend(it->second.Index, send, size);
	}
}


void XTGuildPvP::SendInfoKillUser(int aIndex)
{

	BYTE send[4096];

	PMSG_COUNTLIST_GUILDPVP pMsg;

	pMsg.header.set(0xD3, 0x1D, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;
	pMsg.TypeSend = eSendInfoUser;

	EVENT_USER* lpUser = this->GetUser(aIndex);

	if (lpUser == 0)
	{
		return;
	}
	//===
	DATA_INFOUSER_SEND info;
	info.Team = lpUser->Team;
	info.Kills = lpUser->Kills;
	info.Deaths = lpUser->Deaths;
	info.Rank = lpUser->Rank;

	pMsg.Count++;
	memcpy(&send[size], &info, sizeof(info));
	size += sizeof(info);
	//=====


	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));


	if (OBJECT_RANGE(aIndex) != 0)
	{
		DataSend(aIndex, send, size);
	}
}
void XTGuildPvP::SendBXHVeClient()
{

	BYTE send[4096];

	PMSG_COUNTLIST_GUILDPVP pMsg;

	pMsg.header.set(0xD3, 0x1D, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	pMsg.TypeSend = eSendBXHKill;

	DATA_BXH_KILL info;

	for (int n = 0; n < this->mDataTop10Kill.size(); n++)
	{


		if (OBJECT_RANGE(this->mDataTop10Kill[n].Index) == 0)
		{
			continue;
		}

		memcpy(info.Name, gObj[this->mDataTop10Kill[n].Index].Name, sizeof(info.Name));
		info.Kill = this->mDataTop10Kill[n].Kills;
		info.Team = this->mDataTop10Kill[n].Team;
		pMsg.Count++;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	for (std::map<int, EVENT_USER>::iterator it = this->mDataUserGuildPvP.begin(); it != this->mDataUserGuildPvP.end(); ++it)
	{
		if (OBJECT_RANGE(it->second.Index) != 0)
		{
			DataSend(it->second.Index, send, size);
		}

	}
}
void XTGuildPvP::CheckSync() // OK
{
	if (this->m_StartTime.empty() != 0)
	{
		this->SetState(EVENT_STATE_BLANK);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for (std::vector<TIME>::iterator it = this->m_StartTime.begin(); it != this->m_StartTime.end(); it++)
	{
		ScheduleManager.AddSchedule(it->Year, it->Month, it->Day, it->Hour, it->Minute, it->Second, it->DayOfWeek);
	}

	if (ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(EVENT_STATE_BLANK);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(), time(0));

	this->TargetTime = (int)ScheduleTime.GetTime();
}

int XTGuildPvP::GetState() // OK
{
	return this->m_State;
}

bool XTGuildPvP::CheckEnterEnabled(LPOBJ lpObj)
{
	if (this->m_Enable == 0 || !this->EnterEnabled)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0));
		return 0;
	}
	if (OBJECT_RANGE(lpObj->PartyNumber) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(5));
		return 0;
	}

	if (lpObj->Guild != 0 && lpObj->Guild->WarState == 1)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(5));
		return 0;
	}

	if (OBJECT_RANGE(lpObj->DuelUser) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(5));
		return 0;
	}

	if (lpObj->PShopOpen != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(5));
		return 0;
	}


	if (this->MinLevel != -1 && this->MinLevel > lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(224), this->MinLevel);
		return 0;
	}

	if (this->MaxLevel != -1 && this->MaxLevel < lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(230), this->MaxLevel);
		return 0;
	}

	if (this->MinReset != -1 && this->MinReset > lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(231), this->MinReset);
		return 0;
	}

	if (this->MaxReset != -1 && this->MaxReset < lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(232), this->MaxReset);
		return 0;
	}

	if (this->MinMasterReset != -1 && this->MinMasterReset > lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(818), this->MinMasterReset);
		return 0;
	}

	if (this->MaxMasterReset != -1 && this->MaxMasterReset < lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(819), this->MaxMasterReset);
		return 0;
	}

	if (this->GetUser(lpObj->Index))
	{
		gObjMoveGate(lpObj->Index, this->WaitingGate);
		return 1;
	}
	if (this->CheckReqItems(lpObj) == 0)
	{
		return 0;
	}

	gEffectManager.ClearAllEffect(lpObj);


	return CheckThamGiaEvent(lpObj);
}
bool XTGuildPvP::CheckReqItems(LPOBJ lpObj)
{

	if (lpObj->Money < this->ReqZen)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(6));
		return false;
	}
	lpObj->Money -= this->ReqZen;
	GCMoneySend(lpObj->Index, lpObj->Money);

	if (lpObj->Coin1 < this->ReqWC || lpObj->Coin2 < this->ReqWP || lpObj->Coin3 < this->ReqGP)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(6));
		return false;
	}
	if (this->ReqWC > 0 || this->ReqWP > 0 || this->ReqGP > 0)
	{
		GDSetCoinSend(lpObj->Index, -(this->ReqWC), -(this->ReqWP), -(this->ReqGP), "TruCoinGuildPvP");
	}

	lpObj->ChaosLock = 1;

	int count = gItemManager.GetInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel);

	if (count < this->ReqItemCount)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(7));
		return false;
	}

	gItemManager.DeleteInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel, this->ReqItemCount);

	lpObj->ChaosLock = 0;
	return true;
}

bool XTGuildPvP::CheckThamGiaEvent(LPOBJ lpObj)
{

	//===
	GUILD_INFO_STRUCT* lpGuildInfo;

	if (gObjIsConnected(lpObj->Index) == FALSE)
	{
		return FALSE;
	}

	lpGuildInfo = lpObj->Guild;

	if (this->GetState() == EVENT_STATE_START)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(12));
		return FALSE;
	}

	if (lpGuildInfo == NULL)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1));
		return FALSE;
	}

	std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.find((lpGuildInfo->GuildUnion != 0 ? lpGuildInfo->GuildUnion : lpGuildInfo->Number));
	if (it != this->mDataGuildPvP.end())
	{
		this->AddUser(lpObj->Index, it->second.Team);
		return TRUE;
	}

	//===Neu là Chu guild hoac chu lien minh
	if (lpObj->GuildStatus == GUILD_MASTER)
	{
		if ((lpGuildInfo->Number == lpGuildInfo->GuildUnion) || (lpGuildInfo->GuildUnion == 0))
		{
			if (this->CountTeam >= this->ActiveTeam)
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(3));
				return FALSE;
			}
			std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.find(lpObj->GuildNumber);
			if (it == this->mDataGuildPvP.end())
			{
				DataTeamThamGia info;
				info.GuildNumber = lpObj->GuildNumber;
				strcpy_s(info.GuildName, lpObj->GuildName);

				info.Team = this->CountTeam++;
				info.DiemKill = 0;
				this->mDataGuildPvP.insert(std::pair<int, DataTeamThamGia>(info.GuildNumber, info));
				this->AddUser(lpObj->Index, info.Team);
				//LogAdd(LOG_RED, "Add Guild %d", info.GuildNumber);

			}
			else
			{
				gObjMoveGate(lpObj->Index, this->WaitingGate);
			}
			//LogAdd(LOG_RED, "Size Guild %d Size User %d", this->mDataGuildPvP.size(), this->mDataUserGuildPvP.size());
			return TRUE;
		}
		else
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(2));
			return FALSE;
		}
	}
	else
	{
		std::map<int, DataTeamThamGia>::iterator it = this->mDataGuildPvP.find((lpGuildInfo->GuildUnion != 0 ? lpGuildInfo->GuildUnion : lpGuildInfo->Number));
		if (it == this->mDataGuildPvP.end())
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(4));
			return FALSE;
		}

		this->AddUser(lpObj->Index, it->second.Team);
		return TRUE;
	}
	return FALSE;
}
bool XTGuildPvP::CheckAttackEvent(int aIndex)
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 1;
	}

	if (gObj[aIndex].Type != OBJECT_USER || (gObj[aIndex].Connected != OBJECT_ONLINE))
	{
		return 1;
	}

	if (this->m_Enable == 0)
	{
		return 1;
	}

	EVENT_USER* lpUser = this->GetUser(aIndex);

	if (lpUser == 0)
	{
		return 1;
	}

	if (this->GetState() != EVENT_STATE_START)
	{
		return 0;
	}

	return 1;
}


void XTGuildPvP::CGOpenWindowNPC(BYTE* aRecv, int aIndex)
{
	if (!aRecv) return;
	XULY_CGPACKET* lpMsg = (XULY_CGPACKET*)aRecv;
	if (!lpMsg->ThaoTac) return;

	if (!this->m_Enable)
	{
		return;
	}
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ((GetTickCount() - lpObj->ClickClientSend) < 2000)
	{
		return;
	}
	//=== Send Client Open Windows
	if (!this->CheckEnterEnabled(lpObj))
	{
		return;
	}
	this->SendInfoTeamPvP(aIndex);
	this->SendTimeEventAll(this->m_RemainTime, this->m_State, aIndex);

	lpObj->ClickClientSend = GetTickCount();
	return;
}



bool XTGuildPvP::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	if (!this->m_Enable) return false;

	if (lpNpc->Class == this->m_NPC &&
		lpNpc->Map == this->m_NPCMap &&
		lpNpc->X == this->m_NPCX &&
		lpNpc->Y == this->m_NPCY)
	{
		BYTE send[4096];

		PMSG_COUNTLIST_GUILDPVP pMsg;

		pMsg.header.set(0xD3, 0x1D, 0);

		int size = sizeof(pMsg);

		pMsg.Count = 0;
		pMsg.TypeSend = eSendInfoNPCJoin;


		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		// ---
		memcpy(send, &pMsg, sizeof(pMsg));

		DataSend(lpObj->Index, send, size);


		return 1;
	}

	return false;
}
void XTGuildPvP::AddBossBonus()
{
	if (this->m_State != EVENT_STATE_START)
	{
		return;
	}

	if (this->mBoss_Bonus.empty()) return;

	for (int i = 0; i < this->mBoss_Bonus.size(); i++)
	{
		int aIndex = gObjAddMonster(this->EventMap);

		if (OBJECT_RANGE(aIndex) == 0)
		{
			continue;
		}
		if (!this->AddMob(aIndex, this->mBoss_Bonus[i].MonterID, this->EventMap, this->mBoss_Bonus[i].PosX, this->mBoss_Bonus[i].PosY))
		{
			continue;
		}
		this->mBoss_Bonus[i].aIndex = aIndex;
		LPOBJ lpSummon = &gObj[aIndex];
		lpSummon->MoveRange = this->mBoss_Bonus[i].Range;
		lpSummon->MoveSpeed = 400;
		lpSummon->NextActionTime = 5000;
		lpSummon->ActionState.Rest = 0;
		lpSummon->ActionState.Attack = 0;
		lpSummon->ActionState.Move = 0;
		lpSummon->ActionState.Escape = 0;
		lpSummon->ActionState.Emotion = 0;
		lpSummon->ActionState.EmotionCount = 0;
		lpSummon->PathCount = 0;

		LogAdd(LOG_BLUE, "[LorenWar] AddBoss [%d] Class %d (%d/%d) Range %d", this->mBoss_Bonus[i].aIndex, this->mBoss_Bonus[i].MonterID, this->mBoss_Bonus[i].PosX, this->mBoss_Bonus[i].PosY, this->mBoss_Bonus[i].Range);
	}
}

bool XTGuildPvP::MonsterKill(int aIndexMonster, int aIndexUser)
{
	bool Result = false;

	if (!this->m_Enable)
	{
		return Result;
	}

	LPOBJ lpUser = &gObj[aIndexUser];
	LPOBJ lpMonster = &gObj[aIndexMonster];

	for (std::vector<DATA_BOSS_BONUS>::iterator it = this->mBoss_Bonus.begin(); it != this->mBoss_Bonus.end(); it++)
	{
		if (it->aIndex == aIndexMonster)
		{

			std::map<int, EVENT_USER>::iterator TeamB = this->mDataUserGuildPvP.find(aIndexUser); //Nguoi Kill
			if (TeamB == this->mDataUserGuildPvP.end())
			{
				continue;
			}

			//==Cong Diem Team
			this->CongDiemTeam(TeamB->second.Team, it->BonusKill);
			TeamB->second.Kills += it->BonusKill;
			//=== Cong Coin Kill
			if (it->WC > 0 || it->WP > 0 || it->GP > 0)
			{
				GDSetCoinSend(TeamB->second.Index, it->WC, it->WP, it->GP, "GuildPVPCongBossBonus");
			}
			if (it->EventItemBag != -1)
			{
				gItemBagManager.DropItemByIndexItemBag(it->EventItemBag, lpUser); //Gui Item cho NV
			}
			//== Tinh Toan Rank
			this->CalcUserRank();
			this->SendBXHVeClient();
			this->SendInfoKillUser(TeamB->second.Index);
			this->SendInfoTeamPvP();
			return 1;
		}
	}
	return Result;
}
void XTGuildPvP::StartEvent()
{
	time_t theTime = time(NULL);
	struct tm* aTime = localtime(&theTime);

	//int day = aTime->tm_mday;
	//int month = aTime->tm_mon + 1;
	//int year = aTime->tm_year + 1900;

	int hour = aTime->tm_hour;
	int minute = aTime->tm_min + 1;


	if (minute >= 60)
	{
		hour++;
		minute = minute - 60;
	}

	TIME info;

	info.Year = -1;

	info.Month = -1;

	info.Day = -1;

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_StartTime.push_back(info);

	LogAdd(LOG_EVENT, "[Set EventGuildPVP] At %2d:%2d:00", hour, minute);

	this->Init();
}

#endif