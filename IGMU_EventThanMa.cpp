#include "stdafx.h"
#if(THANMA)
#include "IGMU_EventThanMa.h"
#include "Guild.h"
#include "EffectManager.h"
#include "Notice.h"
#include "ObjectManager.h"
#include "CashShop.h"
#include "Gate.h"
#include "ScheduleManager.h"
#include "MemScript.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "Message.h"
#include "ServerInfo.h"
#include "Util.h"
#include "MonsterSetBase.h"
#include "Monster.h"
#include "CustomRankUser.h"
#include "ItemBagManager.h"
#include "Log.h"
#include "CustomGHRS.h"



CThanMaChien gThanMaChien;

CThanMaChien::CThanMaChien()
{
	this->m_TickCount = GetTickCount();
	this->m_State = 0;
	this->m_RemainTime = 0;
	this->m_StandTime = 0;
	this->m_CloseTime = 0;
	this->m_TickCount = 0;
	this->m_WarningTime = 0;
	this->m_EventTime = 0;
	this->ScoreBlue = 0;
	this->ScoreRed = 0;
	this->TotalPlayer = 0;
	this->Coin1 = 0;
	this->Coin2 = 0;
	this->Coin3 = 0;

	this->CleanUser();
}

CThanMaChien::~CThanMaChien()
{
	
}

void CThanMaChien::Init()
{
	if(this->m_ThanMaChienEnable == 0)
	{
		this->SetState(TM_EVENT_STATE_BLANK);
	}
	else
	{
		this->SetState(TM_EVENT_STATE_EMPTY);
	}
}
void CThanMaChien::ClearConfigCache()
{
	this->m_TickCount = GetTickCount();
	this->m_State = 0;
	this->m_RemainTime = 0;
	this->m_StandTime = 0;
	this->m_CloseTime = 0;
	this->m_TickCount = 0;
	this->m_WarningTime = 0;
	this->m_EventTime = 0;
	this->mRewardDB.clear();

	this->ScoreBlue = 0;
	this->ScoreRed = 0;
	this->TotalPlayer = 0;

	this->Coin1 = 0;
	this->Coin2 = 0;
	this->Coin3 = 0;

	this->CleanUser();

	//===Mess Clear
	this->m_MessageInfoBP.clear();
	this->m_TMStartTime.clear();
	this->m_ThanMaChienEnable = 0;
	this->m_ThanMaChienNPC = 0;
	this->m_ThanMaChienNPCMap = 0;
	this->m_ThanMaChienNPCX = 0;
	this->m_ThanMaChienNPCY = 0;
	this->m_ThanMaChienNPCDir = 0;
	this->BonusKill[0] = 0;
	this->BonusKill[1] = 0;
	this->BonusKill[2] = 0;
	this->BonusKill[3] = 0;

	for (int n = 0; n < 10; n++)
	{
		this->PointKill[n] = 0;
		this->MocKill[n] = 0;
	}

	for (int stt = 0; stt < MAX_THANMACHIEN_USER; stt++)
	{
		this->mIndexRank[stt] = -1;
	}
}
void CThanMaChien::Clear()
{
	this->ScoreBlue = 0;
	this->ScoreRed = 0;
	this->TotalPlayer = 0;

	this->CleanUser();
}

void CThanMaChien::SetNPC()
{
	if (this->m_ThanMaChienEnable)
	{

		int index = gObjAddMonster(this->m_ThanMaChienNPCMap);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->m_ThanMaChienNPCX;
		int py = this->m_ThanMaChienNPCY;

		lpObj->PosNum	= -1;
		lpObj->X		= px;
		lpObj->Y		= py;
		lpObj->TX		= px;
		lpObj->TY		= py;
		lpObj->OldX		= px;
		lpObj->OldY		= py;
		lpObj->StartX	= px;
		lpObj->StartY	= py;
		lpObj->Dir		= this->m_ThanMaChienNPCDir;
		lpObj->Map		= this->m_ThanMaChienNPCMap;

		if (gObjSetMonster(index, this->m_ThanMaChienNPC) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC THANMA");
	}
}
void CThanMaChien::Load(char* FilePath)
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
	pugi::xml_node oEventThanMa = file.child("EventThanMa");
	//--
	//==== Load Time
	pugi::xml_node eThanMaTime = oEventThanMa.child("EventTime");
	for (pugi::xml_node rThanMaTime = eThanMaTime.child("Time"); rThanMaTime; rThanMaTime = rThanMaTime.next_sibling()) {
		TM_TIME info;
		info.Year = rThanMaTime.attribute("Year").as_int();
		info.Month = rThanMaTime.attribute("Month").as_int();
		info.Day = rThanMaTime.attribute("Day").as_int();
		info.DayOfWeek = rThanMaTime.attribute("DayOfWeek").as_int();
		info.Hour = rThanMaTime.attribute("Hour").as_int();
		info.Minute = rThanMaTime.attribute("Minute").as_int();
		info.Second = rThanMaTime.attribute("Second").as_int();
		this->m_TMStartTime.push_back(info);
	}
	//-Config
	pugi::xml_node eEvenNPC = oEventThanMa.child("EvenNPC");
	this->m_ThanMaChienEnable = eEvenNPC.attribute("EnabledEvent").as_int();
	this->m_ThanMaChienNPC = eEvenNPC.attribute("NPCClass").as_int();
	this->m_ThanMaChienNPCMap = eEvenNPC.attribute("NPCMap").as_int();
	this->m_ThanMaChienNPCX = eEvenNPC.attribute("NPCX").as_int();
	this->m_ThanMaChienNPCY = eEvenNPC.attribute("NPCY").as_int();
	this->m_ThanMaChienNPCDir = eEvenNPC.attribute("NPCDir").as_int();

	//-Config Time
	pugi::xml_node eEventStage = oEventThanMa.child("EventStage");
	this->m_WarningTime = eEventStage.attribute("WarningTime").as_int();
	this->m_StandTime = eEventStage.attribute("StandTime").as_int();
	this->m_EventTime = eEventStage.attribute("EventTime").as_int();
	this->m_CloseTime = eEventStage.attribute("CloseTime").as_int();

	//-Config All
	pugi::xml_node eEvenConfigAll = oEventThanMa.child("EventConfig");
	this->EventMap = eEvenConfigAll.attribute("EventMap").as_int();
	this->WaitingGate = eEvenConfigAll.attribute("WaitingGate").as_int();
	this->TEAMTHIENTHANGate = eEvenConfigAll.attribute("AngelTeamGate").as_int();
	this->TEAMACQUYGate = eEvenConfigAll.attribute("DevilTeamGate").as_int();
	this->SetSkin = eEvenConfigAll.attribute("SetSkin").as_int();
	this->BuffID = eEvenConfigAll.attribute("BuffID").as_int();
	this->BuffTime = eEvenConfigAll.attribute("BuffTime").as_int();
	this->m_ThanMaChienMinUsers = eEvenConfigAll.attribute("MinUser").as_int();
	this->m_ThanMaChienMaxUsers = eEvenConfigAll.attribute("MaxUser").as_int();
	this->m_ThanMaChienAFK = eEvenConfigAll.attribute("CheckAFK").as_int();
	this->m_ThanMaChienAFKTime = eEvenConfigAll.attribute("CheckAFKTime").as_int();
	if (this->m_ThanMaChienMaxUsers > MAX_THANMACHIEN_USER) { this->m_ThanMaChienMaxUsers = MAX_THANMACHIEN_USER; }

	//-Config Yeu Cau
	pugi::xml_node eEventYeuCau = oEventThanMa.child("EventYeuCau");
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
	this->MaxGHRS = eEventYeuCau.attribute("MaxGHRS").as_int();
	this->MaxGHLV = eEventYeuCau.attribute("MaxGHLV").as_int();
	this->ActiveVongQuayHD = eEventYeuCau.attribute("ActiveVongQuayHD").as_int();

	//-Config Phan Thuong Khi Kill
	pugi::xml_node eEventRewardKill = oEventThanMa.child("EventRewardKill");
	this->BonusKill[0] = eEventRewardKill.attribute("WC").as_int();
	this->BonusKill[1] = eEventRewardKill.attribute("WP").as_int();
	this->BonusKill[2] = eEventRewardKill.attribute("GP").as_int();
	this->BonusKill[3] = eEventRewardKill.attribute("EventItemBag").as_int();
	//-Config Phan Thuong Khi Team WIn
	pugi::xml_node eMocDiem = oEventThanMa.child("MocDiem");
	this->MocKill[0] = eMocDiem.attribute("Moc1").as_int();
	this->MocKill[1] = eMocDiem.attribute("Moc2").as_int();
	this->MocKill[2] = eMocDiem.attribute("Moc3").as_int();
	this->MocKill[3] = eMocDiem.attribute("Moc4").as_int();

	this->PointKill[0] = eMocDiem.attribute("PointKill1").as_int();
	this->PointKill[1] = eMocDiem.attribute("PointKill2").as_int();
	this->PointKill[2] = eMocDiem.attribute("PointKill3").as_int();
	this->PointKill[4] = eMocDiem.attribute("PointKill4").as_int();

	this->PointKill[5] = eMocDiem.attribute("ThuongKhiWin").as_int();

	//LogAdd(LOG_BLUE, "(%d/%d) (%d/%d) ", this->MocKill[0], this->MocKill[1], this->PointKill[0], this->PointKill[1]);

	pugi::xml_node RewardDB = oEventThanMa.child("RewardDB");

	for (pugi::xml_node rRewardDB = RewardDB.child("Top"); rRewardDB; rRewardDB = rRewardDB.next_sibling())
	{
		THANMA_REWARD infoRewardDB;
		infoRewardDB.MinTop = rRewardDB.attribute("TopMin").as_int();
		infoRewardDB.MaxTop = rRewardDB.attribute("TopMax").as_int();
		infoRewardDB.EventItemBag = rRewardDB.attribute("EventItemBag").as_int();
		infoRewardDB.WC = rRewardDB.attribute("WC").as_int();
		infoRewardDB.WP = rRewardDB.attribute("WP").as_int();
		infoRewardDB.GP = rRewardDB.attribute("GP").as_int();
		//LogAdd(LOG_BLUE, "(%d/%d)", infoRewardDB.MinTop, infoRewardDB.MaxTop);

		this->mRewardDB.push_back(infoRewardDB);
	}

	//============
	//-Config Phan Thuong Khi Team Win
	pugi::xml_node eEventRewardTeamWin = oEventThanMa.child("EventRewardTeamWin");
	this->Coin1_Win = eEventRewardTeamWin.attribute("WC").as_int();
	this->Coin2_Win = eEventRewardTeamWin.attribute("WP").as_int();
	this->Coin3_Win = eEventRewardTeamWin.attribute("GP").as_int();
	this->ItemBonus_Win = eEventRewardTeamWin.attribute("IndexItemBag").as_int();

	//============
	//-Config Phan Thuong Khi Team Lose
	pugi::xml_node eEventRewardTeamLose = oEventThanMa.child("EventRewardTeamLose");
	this->Coin1_Lose = eEventRewardTeamLose.attribute("WC").as_int();
	this->Coin2_Lose = eEventRewardTeamLose.attribute("WP").as_int();
	this->Coin3_Lose = eEventRewardTeamLose.attribute("GP").as_int();
	this->ItemBonus_Lose = eEventRewardTeamLose.attribute("IndexItemBag").as_int();


	pugi::xml_node Message = oEventThanMa.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_THANMACHIEN info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_THANMACHIEN>(info.Index, info));
	}

	this->Init();

	LogAdd(LOG_BLUE, "[EventThanMaChien] On: %d UserMinMax (%d/%d), MapEvent %d Time %d", this->m_ThanMaChienEnable, this->m_ThanMaChienMinUsers, this->m_ThanMaChienMaxUsers, this->EventMap, this->m_TMStartTime.size());
}


char* CThanMaChien::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_THANMACHIEN>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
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
void CThanMaChien::MainProc()
{
	if (!this->m_ThanMaChienEnable)
	{
		return;
	}

	// Nếu không có người tham gia, giảm tần suất xử lý xuống 5 giây
	if (this->GetUserCount() == 0 && (GetTickCount() - this->m_TickCount < 5000))
	{
		return;
	}

	DWORD elapsed = GetTickCount() - this->m_TickCount;

	if (elapsed >= 1000)
	{
		this->m_TickCount = GetTickCount();

		this->m_RemainTime = (int)difftime(this->TargetTime,time(0));
		// Chỉ kiểm tra AFK khi sự kiện đã bắt đầu
		if (this->m_ThanMaChienAFK && this->m_State == TM_EVENT_STATE_START)
		{
			this->CheckAFKUsers();
		}


	if (this->m_ThanMaChienEnable == 0)
	{
		if (gEventName.GlobalRemainTime(THANMA) != -1)
		{
			gEventName.GlobalRemainTime(THANMA, -1);
		}
	}
	else
	{
		if (this->m_RemainTime >= 0 && (this->m_RemainTime < gEventName.GlobalRemainTime(THANMA) || gEventName.GlobalRemainTime(THANMA) <= 0))
		{
			if (this->m_State == TM_EVENT_STATE_EMPTY)
			{
				gEventName.GlobalRemainTime(THANMA, this->m_RemainTime);
			}
			else
			{
				if (gEventName.GlobalRemainTime(THANMA) != 0)
				{
					gEventName.GlobalRemainTime(THANMA, 0);
				}
			}
		}
	}

	if (gEventName.GlobalRemainTime(THANMA) > 0)
	{
		if (this->m_State != TM_EVENT_STATE_EMPTY && this->m_State != TM_EVENT_STATE_BLANK)
		{
			gEventName.GlobalRemainTime(THANMA, 0);
		}
	}

		switch(this->m_State)
		{
			case TM_EVENT_STATE_BLANK:
				this->ProcState_BLANK();
				break;
			case TM_EVENT_STATE_EMPTY:
				this->ProcState_EMPTY();
				break;
			case TM_EVENT_STATE_STAND:
				this->ProcState_STAND();
				break;
			case TM_EVENT_STATE_START:
				this->ProcState_START();
				break;
			case TM_EVENT_STATE_CLEAN:
				this->ProcState_CLEAN();
				break;
		}
	}
}

void CThanMaChien::ProcState_BLANK() // OK
{

}

void CThanMaChien::ProcState_EMPTY() // OK
{
	if(this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime*60))
	{
		this->CheckUser();

		this->EnterEnabled = 1;

		if((this->AlarmMinSave=(((this->m_RemainTime%60)==0)?((this->m_RemainTime/60)-1):(this->m_RemainTime/60))) != this->AlarmMinLeft)
		{
			this->AlarmMinLeft = this->AlarmMinSave;
			gNotice.GCNoticeSendToAll(0,0,0,0,0,0,this->GetMessage(0),(this->AlarmMinLeft+1));

			DWORD PVMColor = 0xFFFFFFFF;
			gNotice.GCNoticeSendToAll(eMessageBoss, 0, 0, (this->AlarmMinLeft + 1), PVMColor, 50 + 1, gMessage.GlobalText(3016)); //
		}
	}

	if(this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0, this->GetMessage(2));
		this->NoticeSendToAll(1, this->GetMessage(3),this->m_StandTime);
		this->SetState(TM_EVENT_STATE_STAND);
	}
}

void CThanMaChien::ProcState_STAND() // OK
{
	this->CheckUser();

	//if(this->GetUserCount() < this->m_ThanMaChienMinUsers)
	//{
	//	this->NoticeSendToAll(0, this->GetMessage(5));
	//	this->SetState(TM_EVENT_STATE_EMPTY);
	//	return;
	//}

	if(this->m_RemainTime <= 0)
	{
		if (this->TotalPlayer >= this->m_ThanMaChienMinUsers)
		{
			this->DivisionTeam();
			this->NoticeSendToAll(0, this->GetMessage(4));
			this->SetState(TM_EVENT_STATE_START);
		}
		else
		{
			this->NoticeSendToAll(0, this->GetMessage(1));
			this->SetState(TM_EVENT_STATE_EMPTY);
		}
	}
}

void CThanMaChien::ProcState_START() // OK
{
	this->CheckUser();

	if(this->GetUserCount() == 0)
	{
		this->SetState(TM_EVENT_STATE_EMPTY);
		return;
	}

	if(this->GetUserCount() == 1)
	{
		this->SetState(TM_EVENT_STATE_CLEAN);
		return;
	}
	if (this->m_RemainTime > 0 && this->m_RemainTime <= 300)
	{
		int minutes = this->m_RemainTime / 60;

		if (this->AlarmMinLeft != minutes)
		{
			this->AlarmMinLeft = minutes;
			//LogAdd(LOG_RED, "SEND13");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(17), (AlarmMinLeft + 1));
		}
	}
	if(this->m_RemainTime <= 0)
	{
		this->NoticeSendToAll(0, this->GetMessage(5));
		this->SetState(TM_EVENT_STATE_CLEAN);
	}
}

void CThanMaChien::ProcState_CLEAN() // OK
{
	this->CheckUser();

	if(this->m_RemainTime <= 0)
	{
		this->SetState(TM_EVENT_STATE_EMPTY);
	}
}

void CThanMaChien::SetState(int state) // OK
{
	switch((this->m_State=state))
	{
		case TM_EVENT_STATE_BLANK:
			this->SetState_BLANK();
			break;
		case TM_EVENT_STATE_EMPTY:
			this->SetState_EMPTY();
			break;
		case TM_EVENT_STATE_STAND:
			this->SetState_STAND();
			break;
		case TM_EVENT_STATE_START:
			this->SetState_START();
			break;
		case TM_EVENT_STATE_CLEAN:
			this->SetState_CLEAN();
			break;
	}
}

void CThanMaChien::SetState_BLANK() // OK
{

}

void CThanMaChien::SetState_EMPTY() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->ClearUser();
	this->ScoreBlue = 0;
	this->ScoreRed = 0;

	this->CheckSync();
}

void CThanMaChien::SetState_STAND() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->m_RemainTime = this->m_StandTime*60;

	this->TargetTime = (int)(time(0)+this->m_RemainTime);
}

void CThanMaChien::SetState_START() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->m_RemainTime = this->m_EventTime*60;

	this->SendTimeEventAll(this->m_RemainTime, this->m_State);

	this->TargetTime = (int)(time(0)+this->m_RemainTime);
}

void CThanMaChien::SendTimeEventAll(int time, int State)
{
	//LogAdd(LOG_RED, "DEBUG SendTimeEventAll");
	PMSG_TIMEEVENT_CUSTOM pMsg;
	pMsg.h.set(0xD7, 0x62, sizeof(pMsg));
	pMsg.Map = this->EventMap;
	pMsg.TimeCount = time;
	pMsg.State = State;

	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			DataSend(this->User[n].Index, (LPBYTE)& pMsg, pMsg.h.size);
		}

	}
}

THANMA_REWARD* CThanMaChien::GetReWardWave(int Top)
{
	for (std::vector<THANMA_REWARD>::iterator it = this->mRewardDB.begin(); it != this->mRewardDB.end(); it++)
	{
		if (Top >= it->MinTop && Top <= it->MaxTop)
		{
			return &(*it);
		}
	}
	return 0;
}


//void CThanMaChien::SetState_CLEAN() // OK
//{
//	this->EnterEnabled = 0;
//	this->AlarmMinSave = -1;
//	this->AlarmMinLeft = -1;
//
//	int TeamReward = 0;
//	int TeamloseReward = 0;
//
//	if(this->ScoreBlue > this->ScoreRed)
//	{
//		TeamReward = TM_TEAMTHIENTHAN;
//		this->NoticeSendToAll(0,this->GetMessage(10));
//	}
//	else if(this->ScoreRed > this->ScoreBlue)
//	{
//		TeamReward = TM_TEAMACQUY;
//		this->NoticeSendToAll(0,this->GetMessage(11));
//	}
//
//	int totalParticipants = 0;
//	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
//	{
//		LPOBJ lpObj = &gObj[this->User[n].Index];
//
//		if(OBJECT_RANGE(this->User[n].Index) != 0)
//		{
//			totalParticipants++;
//			LogAdd(LOG_GREEN, "[ThanMaChien] Checking User: [%s] Team: %d", lpObj->Name, this->User[n].Team);
//
//
//			gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
//			gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);
//
//			if (this->User[n].Rank == 1)
//			{
//				// 🔹 Thêm kiểm tra vòng quay danh vọng
//				if (this->ActiveVongQuayHD)
//				{
//					int randomticket = 0;
//
//					if (lpObj->rVIP12 >= 4)
//					{
//						BYTE ExcOrgArr[3] = { 0, 0, 1 };
//						if ((GetLargeRand() % 100) > 1)
//						{
//							randomticket = ExcOrgArr[rand() % 3];
//						}
//					}
//					else if (lpObj->rVIP12 >= 10)
//					{
//						BYTE ExcOrgArr[2] = { 0, 1 };
//						if ((GetLargeRand() % 100) > 1)
//						{
//							randomticket = ExcOrgArr[rand() % 2];
//						}
//					}
//					else
//					{
//						BYTE ExcOrgArr[4] = { 0, 0, 0, 1 };
//						if ((GetLargeRand() % 100) > 1)
//						{
//							randomticket = ExcOrgArr[rand() % 4];
//						}
//					}
//
//
//					if (gServerInfo.ActiveVongQuay)
//					{
//						lpObj->GH_VONGQUAY_USER += randomticket;
//
//						if (randomticket >= 1)
//						{
//							//LogAdd(LOG_RED, "SEND17");
//							gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2087), lpObj->Name);
//							gLog.Output(LOG_VONGQUAY, gMessage.GlobalText(2087), lpObj->Name);
//						}
//					}
//				}
//			
//				if (this->BuffID > 0)
//				{
//					gEffectManager.AddEffect(lpObj, 1, this->BuffID, this->BuffTime * 60, 0, 0, 0, 0);
//				}
//
//				gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);
//				gObjectManager.CharacterCalcAttribute(lpObj->Index);
//				GDCharacterInfoSaveSend(lpObj->Index);
//				GDRankingThanMaChienSaveSend_TOP(this->User[n].Index, this->User[n].Kills, this->User[n].Deaths, this->User[n].Rank); //Update Ranking DB
//			}
//			
//			if (this->User[n].Rank >= 2)
//			{
//
//				gEffectManager.DelEffect(lpObj, this->BuffID);
//			}
//
//
//			if (this->User[n].Team == TeamReward)
//			{
//				this->User[n].Diem += this->PointKill[5];
//			}
//
//			this->CalcUserRank();
//			this->SendBXHVeClient(0);
//
//			if (this->User[this->mIndexRank[n]].Rank > 0)
//			{
//				LPOBJ lpObj = &gObj[this->User[this->mIndexRank[n]].Index];
//
//				THANMA_REWARD* RewardB = this->GetReWardWave(this->User[this->mIndexRank[n]].Rank);
//
//				if (RewardB == 0)
//				{
//					continue;
//				}
//
//				if (RewardB->WC > 0 || RewardB->WP > 0 || RewardB->GP > 0)
//				{
//					GDSetCoinSend(lpObj->Index, RewardB->WC, RewardB->WP, RewardB->GP,0, "ThuongTopThanMa");
//					gCashShop.CGCashShopPointRecv(lpObj->Index);
//				}
//				if (RewardB->EventItemBag != -1)
//				{
//					LogAdd(LOG_BLUE, "[TeamReward] [%s] Reward Win Rank[%d] Bag %d", lpObj->Name, this->User[this->mIndexRank[n]].Rank, RewardB->EventItemBag);
//					gItemBagManager.DropItemByIndexItemBag(RewardB->EventItemBag, lpObj); //Gui Item cho NV
//
//				}
//
//				//LogAdd(LOG_RED, "SEND16");
//				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(12), lpObj->Name, this->User[this->mIndexRank[n]].Rank);
//
//			}
//
//			if (this->User[n].Team == TeamReward)
//			{
//				LogAdd(LOG_GREEN, "[ThanMaChien] Rewarding WINNER [%s] - Coins: %d WC, %d WP, %d GP, ItemBag: %d",
//					lpObj->Name, this->Coin1_Win, this->Coin2_Win, this->Coin3_Win, this->ItemBonus_Win);
//
//				if (this->Coin1_Win > 0 || this->Coin2_Win > 0 || this->Coin3_Win > 0)
//				{
//					GDSetCoinSend(lpObj->Index, this->Coin1_Win, this->Coin2_Win, this->Coin3_Win, 0, "ThanMaChien_Win");
//					gCashShop.CGCashShopPointRecv(lpObj->Index);
//				}
//				if (this->ItemBonus_Win != -1)
//				{
//					gItemBagManager.DropItemByIndexItemBag(this->ItemBonus_Win, lpObj);
//				}
//			}
//			else
//			{
//				LogAdd(LOG_GREEN, "[ThanMaChien] Rewarding LOSER [%s] - Coins: %d WC, %d WP, %d GP, ItemBag: %d",
//					lpObj->Name, this->Coin1_Lose, this->Coin2_Lose, this->Coin3_Lose, this->ItemBonus_Lose);
//
//				if (this->Coin1_Lose > 0 || this->Coin2_Lose > 0 || this->Coin3_Lose > 0)
//				{
//					GDSetCoinSend(lpObj->Index, this->Coin1_Lose, this->Coin2_Lose, this->Coin3_Lose, 0, "ThanMaChien_Lose");
//					gCashShop.CGCashShopPointRecv(lpObj->Index);
//				}
//				if (this->ItemBonus_Lose != -1)
//				{
//					gItemBagManager.DropItemByIndexItemBag(this->ItemBonus_Lose, lpObj);
//				}
//			}
//
//			GDRankingThanMaChienSaveSend(this->User[n].Index, this->User[n].Kills, this->User[n].Deaths, this->User[n].Rank); //Update Ranking DB
//		}
//
//		lpObj->TeamThanMa = 0;
//	}
//
//	LogAdd(LOG_GREEN, "[ThanMaChien] Total Participants Counted: %d", totalParticipants);
//
//
//
//		LogAdd(LOG_GREEN, this->GetMessage(14));
//		LogAdd(LOG_GREEN, this->GetMessage(15));
//		LogAdd(LOG_GREEN, this->GetMessage(16));
//		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(14));
//		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(15));
//		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(16));
//
//	//TẠO TƯỢNG
//	ObjBotStatue.Init();
//	ObjBotStatue.MakeBot();
//
//	this->m_RemainTime = this->m_CloseTime*60;
//
//	this->TargetTime = (int)(time(0)+this->m_RemainTime);
//}

void CThanMaChien::SetState_CLEAN() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	int TeamReward = 0;
	int totalParticipants = 0;
	bool rewardGiven[MAX_THANMACHIEN_USER] = { false }; // Tránh trao giải trùng lặp
	bool rewardGivenTop[MAX_THANMACHIEN_USER] = { false }; // Chỉ dùng cho phần thưởng TOP


	// Xác định đội chiến thắng
	if (this->ScoreBlue > this->ScoreRed)
	{
		TeamReward = TM_TEAMTHIENTHAN;
		this->NoticeSendToAll(0, this->GetMessage(10));
	}
	else if (this->ScoreRed > this->ScoreBlue)
	{
		TeamReward = TM_TEAMACQUY;
		this->NoticeSendToAll(0, this->GetMessage(11));
	}
	else
	{
		TeamReward = 0;
		this->m_RemainTime = this->m_CloseTime * 60;
		this->TargetTime = (int)(time(0) + this->m_RemainTime);
		this->NoticeSendToAll(0, this->GetMessage(29));
		return;
	}

		this->CalcUserRank();
		this->SendBXHVeClient(0);

	// Duyệt qua danh sách người chơi
	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (!OBJECT_RANGE(this->User[n].Index) || !gObjIsConnected(this->User[n].Index))
		{
			continue;
		}

		LPOBJ lpObj = &gObj[this->User[n].Index];
		totalParticipants++;

		LogAdd(LOG_GREEN, "[ThanMaChien] Processing user [%s] - Team: %d | Rank: %d", lpObj->Name, this->User[n].Team, this->User[n].Rank);

		gObjViewportListProtocolCreate(lpObj);
		gObjectManager.CharacterUpdateMapEffect(lpObj);

		

		//// Xử lý người có Rank cao nhất (TOP 1)
		//if (this->User[n].Rank == 1)
		//{
		//	if (this->ActiveVongQuayHD && gServerInfo.ActiveVongQuay)
		//	{
		//		int randomticket = 0;
		//		if (lpObj->rVIP12 >= 4)
		//		{
		//			BYTE ExcOrgArr[3] = { 0, 0, 1 };
		//			if ((GetLargeRand() % 100) > 1)
		//			{
		//				randomticket = ExcOrgArr[rand() % 3];
		//			}
		//		}
		//		else if (lpObj->rVIP12 >= 10)
		//		{
		//			BYTE ExcOrgArr[2] = { 0, 1 };
		//			if ((GetLargeRand() % 100) > 1)
		//			{
		//				randomticket = ExcOrgArr[rand() % 2];
		//			}
		//		}
		//		else
		//		{
		//			BYTE ExcOrgArr[4] = { 0, 0, 0, 1 };
		//			if ((GetLargeRand() % 100) > 1)
		//			{
		//				randomticket = ExcOrgArr[rand() % 4];
		//			}
		//		}

		//		lpObj->GH_VONGQUAY_USER += randomticket;
		//		if (randomticket >= 1)
		//		{
		//			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2087), lpObj->Name);
		//			gLog.Output(LOG_VONGQUAY, gMessage.GlobalText(2087), lpObj->Name);
		//		}
		//	}

		//	if (this->BuffID > 0)
		//	{
		//		gEffectManager.AddEffect(lpObj, 1, this->BuffID, this->BuffTime * 60, 0, 0, 0, 0);
		//		gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);
		//		gObjectManager.CharacterCalcAttribute(lpObj->Index);
		//	}

		//	
		//	GDRankingThanMaChienSaveSend_TOP(this->User[n].Index, this->User[n].Kills, this->User[n].Deaths, this->User[n].Rank);
		//}

		// Xóa buff nếu Rank >= 2
		if (this->User[n].Rank >= 2 && this->BuffID != -1)
		{
			gEffectManager.DelEffect(lpObj, this->BuffID);
		}

		// Tăng điểm cho đội chiến thắng
		if (this->User[n].Team == TeamReward)
		{
			this->User[n].Diem += this->PointKill[5];
		}

		if (rewardGivenTop[n])
		{
			//LogAdd(LOG_RED, "[ThanMaChien] Skipping duplicate TOP reward for [%s]", lpObj->Name);
			continue;
		}

		// Phát thưởng cho TOP Rank
		// **Duyệt danh sách xếp hạng để phát thưởng TOP**
		if (this->User[n].Rank >= 1 && this->User[n].Rank <= 10)
		{
			if (!rewardGivenTop[n]) // Kiểm tra nếu chưa nhận quà TOP
			{
				THANMA_REWARD* RewardB = this->GetReWardWave(this->User[n].Rank);
				if (RewardB != NULL)
				{
					LogAdd(LOG_GREEN, "[ThanMaChien] Rewarding TOP [%s] Rank [%d] - WC: %d, WP: %d, GP: %d, ItemBag: %d",
						lpObj->Name, this->User[n].Rank, RewardB->WC, RewardB->WP, RewardB->GP, RewardB->EventItemBag);

					if (RewardB->WC > 0 || RewardB->WP > 0 || RewardB->GP > 0)
					{
						GDSetCoinSend(lpObj->Index, RewardB->WC, RewardB->WP, RewardB->GP, "ThuongTopThanMa");
						gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (RewardB->EventItemBag != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(RewardB->EventItemBag, lpObj);
					}
					gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(12), lpObj->Name, this->User[n].Rank);

					rewardGivenTop[n] = true; // ✅ Đánh dấu nhận quà TOP
				}
			}

			if (rewardGiven[n])
			{
				//LogAdd(LOG_RED, "[ThanMaChien] Skipping duplicate TEAM reward for [%s]", lpObj->Name);
				continue;
			}


			// 🌟 PHÁT QUÀ PHE
			if (!rewardGiven[n]) // Nếu chưa nhận quà phe
			{
				// Phát thưởng theo đội
				if (this->User[n].Team == TeamReward)
				{
					LogAdd(LOG_GREEN, "[ThanMaChien] Rewarding WINNER [%s] - WC: %d, WP: %d, GP: %d, ItemBag: %d",
						lpObj->Name, this->Coin1_Win, this->Coin2_Win, this->Coin3_Win, this->ItemBonus_Win);

					if (this->Coin1_Win > 0 || this->Coin2_Win > 0 || this->Coin3_Win > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1_Win, this->Coin2_Win, this->Coin3_Win, "ThanMaChien_Win");
						gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (this->ItemBonus_Win != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->ItemBonus_Win, lpObj);
					}
				}
				else
				{
					LogAdd(LOG_GREEN, "[ThanMaChien] Rewarding LOSER [%s] - WC: %d, WP: %d, GP: %d, ItemBag: %d",
						lpObj->Name, this->Coin1_Lose, this->Coin2_Lose, this->Coin3_Lose, this->ItemBonus_Lose);

					if (this->Coin1_Lose > 0 || this->Coin2_Lose > 0 || this->Coin3_Lose > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1_Lose, this->Coin2_Lose, this->Coin3_Lose, "ThanMaChien_Lose");
						gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (this->ItemBonus_Lose != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->ItemBonus_Lose, lpObj);
					}
				}

				// Đánh dấu đã nhận thưởng, tránh bị trùng với TEAM
				rewardGiven[n] = true;
			}
		}

		//lpObj->TeamThanMa = 0;
		//GDRankingThanMaChienSaveSend(this->User[n].Index, this->User[n].Kills, this->User[n].Deaths, this->User[n].Rank);
		GDCharacterInfoSaveSend(lpObj->Index);
	}

	LogAdd(LOG_GREEN, "[ThanMaChien] Total Participants Counted: %d", totalParticipants);

	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(14));
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(15));
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(16));

	//ObjBotStatue.Init();
	//ObjBotStatue.MakeBot();
	
	this->m_RemainTime = this->m_CloseTime * 60;
	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}

void CThanMaChien::CheckSync() // OK
{
	if(this->m_TMStartTime.empty() != 0)
	{
		this->SetState(TM_EVENT_STATE_BLANK);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for(std::vector<TM_TIME>::iterator it=this->m_TMStartTime.begin();it != this->m_TMStartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year,it->Month,it->Day,it->Hour,it->Minute,it->Second,it->DayOfWeek);
	}

	if(ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(TM_EVENT_STATE_BLANK);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(),time(0));

	this->TargetTime = (int)ScheduleTime.GetTime();
}

int CThanMaChien::GetState() // OK
{
	return this->m_State;
}

bool CThanMaChien::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	if (!this->m_ThanMaChienEnable) return false;

	if (lpNpc->Class == this->m_ThanMaChienNPC &&
		lpNpc->Map == this->m_ThanMaChienNPCMap &&
		lpNpc->X == this->m_ThanMaChienNPCX &&
		lpNpc->Y == this->m_ThanMaChienNPCY)
	{
		//GCChatTargetSend(lpObj, lpNpc->Index, gMessage.GlobalText(826));
		XULY_CGPACKET_TM pMsg;
		pMsg.header.set(0xD7, 0x61, sizeof(pMsg));
		pMsg.MocKill[0] = this->MocKill[0];
		pMsg.MocKill[1] = this->MocKill[1];
		pMsg.MocKill[2] = this->MocKill[2];
		pMsg.MocKill[3] = this->MocKill[3];
		DataSend(lpObj->Index, (BYTE*)& pMsg, pMsg.header.size);

		return 1;
	}

	return false;
}

void CThanMaChien::CGOpenWindowNPC(XULY_CGPACKET1* aRecv, int aIndex)
{
	//LogAdd(LOG_RED, "DEBUG CGOpenWindowNPC");
	if (!this->m_ThanMaChienEnable)
	{
		return;
	}
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ((GetTickCount() - lpObj->ClickClientSend) < 2000) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(963));
		return;
	}
	//=== Send Client Open Windows
	if (!this->CheckEnterEnabled(lpObj))
	{
		return;
	}
	//=== Send Time & Stage ve Client

	lpObj->ClickClientSend = GetTickCount();
	return;
}
bool CThanMaChien::CheckEnterEnabled(LPOBJ lpObj)
{
	if (this->GetEnterEnabled() == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(7));
		return 0;
	}

	if(OBJECT_RANGE(lpObj->PartyNumber) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, this->GetMessage(6));
		return 0;
	}

#if (GHRS_TOP1_NEW)
	if (this->MaxGHRS == 1 && lpObj->Reset < gCustomGHRS.maxResets) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2074));
		return 0;
	}
#endif

	if(lpObj->Guild != 0 && lpObj->Guild->WarState == 1)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, this->GetMessage(6));
		return 0;
	}

	if(OBJECT_RANGE(lpObj->DuelUser) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, this->GetMessage(6));
		return 0;
	}

	if(lpObj->PShopOpen != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,this->GetMessage(6));
		return 0;
	}

	if (this->GetUserCount() >= this->m_ThanMaChienMaxUsers)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, this->GetMessage(6));
		return 0;
	}

	if(this->MinLevel != -1 && this->MinLevel > lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(224),this->MinLevel);
		return 0;
	}

	if(this->MaxLevel != -1 && this->MaxLevel < lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(230),this->MaxLevel);
		return 0;
	}

	if(this->MinReset != -1 && this->MinReset > lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(231),this->MinReset);
		return 0;
	}

	if(this->MaxReset != -1 && this->MaxReset < lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(232),this->MaxReset);
		return 0;
	}

	if(this->MinMasterReset != -1 && this->MinMasterReset > lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(818),this->MinMasterReset);
		return 0;
	}

	if(this->MaxMasterReset != -1 && this->MaxMasterReset < lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(819),this->MaxMasterReset);
		return 0;
	}

	if (this->CheckReqItems(lpObj) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(8));
		return 0;
	}

	gEffectManager.ClearAllEffect(lpObj);


	return this->AddUser(lpObj->Index);
}

bool CThanMaChien::CheckReqItems(LPOBJ lpObj)
{

	if (lpObj->Money < this->ReqZen)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(9));
		return false;
	}
	lpObj->Money -= this->ReqZen;
	GCMoneySend(lpObj->Index, lpObj->Money);

	if (lpObj->Coin1 < this->ReqWC || lpObj->Coin2 < this->ReqWP || lpObj->Coin3 < this->ReqGP)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(9));
		return false;
	}

	if (this->ReqWC > 0 && lpObj->Coin1 >= this->ReqWC)
	{
		GDSetCoinSend(lpObj->Index, -this->ReqWC, 0, 0 ,"TruCoinThanMaChien");
	}
	if (this->ReqWP > 0 && lpObj->Coin2 >= this->ReqWP)
	{
		GDSetCoinSend(lpObj->Index, 0, -this->ReqWP, 0, "TruCoinThanMaChien");
	}
	if (this->ReqGP > 0 && lpObj->Coin3 >= this->ReqGP)
	{
		GDSetCoinSend(lpObj->Index, 0, 0, -this->ReqGP, "TruCoinThanMaChien");
	}
	/*else
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
	}*/

	/*if (this->ReqWC > 0 || this->ReqWP > 0 || this->ReqGP > 0)
	{
		GDSetCoinSend(lpObj->Index, -(this->ReqWC), -(this->ReqWP), -(this->ReqGP), 0, "TruCoinThanMaChien");
		gCashShop.CGCashShopPointRecv(lpObj->Index);
	}*/

	lpObj->ChaosLock = 1;

	int count = gItemManager.GetInventoryItemCount(lpObj,this->ReqItemIndex, this->ReqItemLevel);

	if (count < this->ReqItemCount)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, this->GetMessage(8));
		return false;
	}

	gItemManager.DeleteInventoryItemCount(lpObj,this->ReqItemIndex,this->ReqItemLevel,this->ReqItemCount);

	lpObj->ChaosLock = 0;
	return true;
}

int CThanMaChien::GetEnterEnabled() // OK
{
	return this->EnterEnabled;
}

int CThanMaChien::GetEnteredUserCount() // OK
{
	return this->GetUserCount();
}

bool CThanMaChien::CheckEnteredUser(int aIndex) // OK
{
	return ((this->GetUser(aIndex)==0)?0:1);
}

bool CThanMaChien::CheckPlayerTarget(LPOBJ lpObj) // OK
{
		if(this->GetState() == TM_EVENT_STATE_START)
		{
			if (this->EventMap == lpObj->Map)
			{
				if(this->CheckEnteredUser(lpObj->Index) != 0)
				{
					return 1;
				}
			}
		}
	return 0;
}

bool CThanMaChien::CheckViewPK(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (this->GetState() == TM_EVENT_STATE_START)
	{
		if (this->EventMap == lpObj->Map)
		{
			TM_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);
			TM_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

			if (lpUserA == 0) return 0;

			if (lpUserB == 0) return 0;

			if (lpUserA->Team != lpUserB->Team)
			{
				return 1;
			}
		}
	}
	return 0;
}
//bool CThanMaChien::CheckViewPK(LPOBJ lpObj, LPOBJ lpTarget)
//{
//	if (this->GetState() != TM_EVENT_STATE_START)
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] Sự kiện chưa bắt đầu");
//		return false;
//	}
//
//	if (this->EventMap != lpObj->Map)
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] Không đúng bản đồ: %d (Yêu cầu: %d)", lpObj->Map, this->EventMap);
//		return false;
//	}
//
//	TM_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);
//	TM_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);
//
//	if (!lpUserA)
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] lpUserA NULL - Index: %d", lpObj->Index);
//		return false;
//	}
//
//	if (!lpUserB)
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] lpUserB NULL - Index: %d", lpTarget->Index);
//		return false;
//	}
//
//	if (lpUserA->Team != lpUserB->Team)
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] Đối thủ khác team: %d vs %d", lpUserA->Team, lpUserB->Team);
//		return true;
//	}
//	else
//	{
//		LogAdd(LOG_BLUE, "[ThanMaPK] Cùng team: %d", lpUserA->Team);
//	}
//
//	return false;
//}


bool CThanMaChien::CheckPlayerJoined(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	if(this->GetState() != TM_EVENT_STATE_BLANK)
	{
		if (this->EventMap == lpObj->Map)
		{
			if(this->CheckEnteredUser(lpObj->Index) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CThanMaChien::CheckSelfTeam(LPOBJ lpObj,LPOBJ lpTarget)
{
	if(this->GetState() == TM_EVENT_STATE_START)
	{
		TM_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);
		TM_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

		if (lpUserA == 0 || lpUserB == 0)
		{
			return 1;
		}

		if (lpUserA->Team == lpUserB->Team)
		{
			return 1;
		}
	}
	return 0;
}

bool CThanMaChien::AddUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	if(this->GetUser(aIndex) != 0)
	{
		return 0;
	}

	//if (gServerInfo.m_HWID_THANMA > 0)
	//{
	//	int count = HWID.CountMapPlayerByHWID(aIndex, this->WaitingGate, gObj[aIndex].ComputerHardware);
	//	//LogAdd(LOG_RED, "[BloodCastle] HWID check for [%s][%s]: Current Count: %d, Max Allowed: %d",
	//	//	gObj[aIndex].Account, gObj[aIndex].Name, count, gServerInfo.m_HWID_BloodCastle);

	//	if (count >= gServerInfo.m_HWID_THANMA)
	//	{
	//		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2070));
	//		//LogAdd(LOG_RED, "[BloodCastle] Blocked entry for [%s][%s] due to HWID limit: %d",
	//		//	gObj[aIndex].Account, gObj[aIndex].Name, gServerInfo.m_HWID_BloodCastle);
	//		return 0;
	//	}
	//}

	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) != 0)
		{
			continue;
		}

		this->User[n].Index = aIndex;
		this->User[n].Available = 1;
		this->TotalPlayer++;
		gObjMoveGate(aIndex, this->WaitingGate);
		return 1;
	}
	return 0;
}

bool CThanMaChien::DelUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	TM_EVENT_USER* lpUser = this->GetUser(aIndex);

	if(lpUser == 0)
	{
		return 0;
	}
	lpUser->Team = 0;
	lpUser->Reset();
	this->TotalPlayer--;
	gCustomRankUser.GCReqRankLevelUser(lpUser->Index, lpUser->Index);
	return 1;
}

TM_EVENT_USER* CThanMaChien::GetUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		if(this->User[n].Index == aIndex)
		{
			return &this->User[n];
		}
	}
	return 0;
}

void CThanMaChien::CleanUser() // OK
{
	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		this->User[n].Reset();
		this->TotalPlayer = 0;
	}
}

void CThanMaChien::ClearUser() // OK
{
	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}
		
		gObjMoveGate(this->User[n].Index,17);

		if (this->SetSkin == 1)
		{
			gObj[this->User[n].Index].Change = -1;
		}
		this->User[n].Team = 0;
		gObj[this->User[n].Index].EventExist = 0;
		gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
		gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);
		this->User[n].Reset();
		this->TotalPlayer--;

		gCustomRankUser.GCReqRankLevelUser(this->User[n].Index, this->User[n].Index);
		
	}
}

void CThanMaChien::CheckUser() // OK
{
	if (this->m_State == TM_EVENT_STATE_BLANK || this->m_State == TM_EVENT_STATE_EMPTY)
	{
		return;
	}

	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (!OBJECT_RANGE(this->User[n].Index) || !gObjIsConnected(this->User[n].Index) || gObj[this->User[n].Index].Map != this->EventMap)
		{
			this->DelUser(this->User[n].Index);
		}
	}
}

int CThanMaChien::GetUserCount() // OK
{
	int count = 0;

	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) != 0)
		{
			count++;
		}
	}

	return count;
}

bool CThanMaChien::GetUserRespawnLocation(LPOBJ lpObj, int* gate, int* map, int* x, int* y, int* dir, int* level) // OK
{
	if (this->m_ThanMaChienEnable == 0)
	{
		return 0;
	}

	if (this->GetState() != TM_EVENT_STATE_START)
	{
		return 0;
	}

	TM_EVENT_USER* lpUser = this->GetUser(lpObj->Index);

	if (lpUser == 0)
	{
		//LogAdd(LOG_RED, "[GetUserRespawnLocation] Player [%s] not found in event user list.", lpObj->Name);
		return 0;
	}

	if (lpUser->Team == TM_TEAMTHIENTHAN)
	{
		if(gGate.GetGate(this->TEAMTHIENTHANGate,gate,map,x,y,dir,level) != 0)
		{
			return 1;
		}
	}
	else if (lpUser->Team == TM_TEAMACQUY)
	{
		if(gGate.GetGate(this->TEAMACQUYGate,gate,map,x,y,dir,level) != 0)
		{
			return 1;
		}
	}
	else
	{
		if (gGate.GetGate(this->WaitingGate, gate, map, x, y, dir, level) != 0)
		{
			//LogAdd(LOG_RED, "[GetUserRespawnLocation] Player [%s] respawned in Waiting Area.", lpObj->Name);
			return 1;
		}
	}

	//LogAdd(LOG_RED, "[GetUserRespawnLocation] Respawn failed for Player [%s].", lpObj->Name);
	return 0;
}

//bool CThanMaChien::GetUserRespawnLocation(LPOBJ lpObj,int* gate,int* map,int* x,int* y,int* dir,int* level) // OK
//{
//	if(this->m_ThanMaChienEnable == 0)
//	{
//		return 0;
//	}
//
//	if(this->GetState() != TM_EVENT_STATE_START)
//	{
//		return 0;
//	}
//
//	TM_EVENT_USER* lpUser = this->GetUser(lpObj->Index);
//
//	if(lpUser == 0)
//	{
//		return 0;
//	}
//
//	if (lpUser->Team == TM_TEAMTHIENTHAN)
//	{
//		if(gGate.GetGate(this->TEAMTHIENTHANGate,gate,map,x,y,dir,level) != 0)
//		{
//			return 1;
//		}
//	}
//	else if (lpUser->Team == TM_TEAMACQUY)
//	{
//		if(gGate.GetGate(this->TEAMACQUYGate,gate,map,x,y,dir,level) != 0)
//		{
//			return 1;
//		}
//	}
//	else
//	{
//		if(gGate.GetGate(this->WaitingGate,gate,map,x,y,dir,level) != 0)
//		{
//			return 1;
//		}
//	}
//
//	return 0;
//}

//void CThanMaChien::DivisionTeam()
//{
//	int iTeam = 1;
//	int maxResetIndex = this->ReturnMaxReset();
//
//	for (int i = 0; i < MAX_THANMACHIEN_USER; i++)
//	{
//		if (!OBJECT_RANGE(this->User[i].Index) || !gObjIsConnected(this->User[i].Index))
//		{
//			continue;
//		}
//
//		LPOBJ lpObj = &gObj[this->User[i].Index];
//
//		// Chia đội luân phiên để tránh lệch sức mạnh
//		this->User[i].Team = iTeam;
//		lpObj->TeamThanMa = iTeam; // Thay đổi ID danh hiệu
//
//		// Di chuyển ngay khi gán đội
//		if (iTeam == 1)
//		{
//			gObjMoveGate(this->User[i].Index, this->TEAMTHIENTHANGate);
//			if (this->SetSkin == 1) { lpObj->Change = 405; }
//			gNotice.GCNoticeSend(this->User[i].Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(1078), this->ScoreBlue, this->ScoreRed);
//		}
//		else
//		{
//			gObjMoveGate(this->User[i].Index, this->TEAMACQUYGate);
//			if (this->SetSkin == 1) { lpObj->Change = 404; }
//			gNotice.GCNoticeSend(this->User[i].Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2430), this->ScoreRed, this->ScoreBlue);
//		}
//
//		iTeam = (iTeam == 1) ? 2 : 1; // Luân phiên đội
//	}
//
//	// Cập nhật viewport & hiệu ứng bản đồ sau khi hoàn tất chia đội
//	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
//	{
//		if (!OBJECT_RANGE(this->User[n].Index) || !gObjIsConnected(this->User[n].Index))
//		{
//			continue;
//		}
//
//		gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
//		gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);
//		gCustomRankUser.GCReqRankLevelUser(this->User[n].Index, this->User[n].Index);
//	}
//}

int CThanMaChien::ReturnMaxReset()
{
	int MaxRes = 0;
	int Index = 0;
	int UserIndex = 0;

	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		LPOBJ lpObj = &gObj[this->User[n].Index];
		if (OBJECT_RANGE(lpObj->Index) == 0)
		{
			continue;
		}

		if (!this->User[n].Available)
		{
			continue;
		}

		if (lpObj->Reset >= MaxRes)
		{
			MaxRes = lpObj->Reset;
			Index = lpObj->Index;
			UserIndex = n;
		}
	}
	this->User[UserIndex].Available = 0;
	return Index;
}


void CThanMaChien::DivisionTeam()
{
	int iTeam = 1;
	int maxResetIndex = this->ReturnMaxReset();

	LogAdd(LOG_GREEN, "[ThanMaChien] Starting DivisionTeam() - MaxResetIndex: %d", maxResetIndex);

	int totalUsers = 0;
	int team1Count = 0, team2Count = 0;
	int skippedUsers = 0;


	for (int i = 0; i < MAX_THANMACHIEN_USER; i++)
	{
		if (!OBJECT_RANGE(this->User[i].Index) || !gObjIsConnected(this->User[i].Index))
		{
			//LogAdd(LOG_RED, "[ThanMaChien] Skipping User Index: %d - OBJECT_RANGE or Not Connected", this->User[i].Index);
			skippedUsers++;
			continue;
		}

		LPOBJ lpObj = &gObj[this->User[i].Index];
		totalUsers++;
		// Chia đội luân phiên để tránh lệch sức mạnh
		this->User[i].Team = iTeam;
		//lpObj->TeamThanMa = iTeam; // Thay đổi ID danh hiệu
		lpObj->EventExist = 1;

		LogAdd(LOG_GREEN, "[ThanMaChien] Assigning Player [%s] to Team %d", lpObj->Name, iTeam);

		// Di chuyển ngay khi gán đội
		if (iTeam == 1)
		{
			gObjMoveGate(this->User[i].Index, this->TEAMTHIENTHANGate);
			if (this->SetSkin == 1) { lpObj->Change = 405; }
			gNotice.GCNoticeSend(this->User[i].Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(1078), this->ScoreBlue, this->ScoreRed);
			team1Count++;
		}
		else
		{
			gObjMoveGate(this->User[i].Index, this->TEAMACQUYGate);
			if (this->SetSkin == 1) { lpObj->Change = 404; }
			gNotice.GCNoticeSend(this->User[i].Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2430), this->ScoreRed, this->ScoreBlue);
			team2Count++;
		}

		iTeam = (iTeam == 1) ? 2 : 1; // Luân phiên đội
	}


	LogAdd(LOG_GREEN, "[ThanMaChien] DivisionTeam Completed - Total Users: %d | Team 1: %d | Team 2: %d | Skipped Users: %d", totalUsers, team1Count, team2Count, skippedUsers);

	// Cập nhật viewport & hiệu ứng bản đồ sau khi hoàn tất chia đội
	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (!OBJECT_RANGE(this->User[n].Index) || !gObjIsConnected(this->User[n].Index))
		{
			//LogAdd(LOG_RED, "[ThanMaChien] Skipping Viewport Update for Index: %d - Not Connected", this->User[n].Index);
			continue;
		}

		gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
		gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);
		gCustomRankUser.GCReqRankLevelUser(this->User[n].Index, this->User[n].Index);
	}
}



int CThanMaChien::GetDiem(int Point)
{
	if (Point >= 0 && Point <= this->MocKill[0])
	{
		return this->PointKill[0];
	}
	else if (Point >= this->MocKill[0]+1 && Point <= this->MocKill[1])
	{
		return this->PointKill[1];
	}
	else if (Point >= this->MocKill[1] + 1 && Point <= this->MocKill[2])
	{
		return this->PointKill[2];
	}
	else if (Point >= this->MocKill[2] + 1 && Point <= this->MocKill[3])
	{
		return this->PointKill[3];
	}
	else if (Point >= this->MocKill[3] + 1 && Point <= 9999)
	{
		return this->PointKill[4];
	}
	else
	{
		return 1;
	}
}

char* CThanMaChien::GetNameThanMa(int Phe, int Point)
{
	switch (Phe)
	{
	case 1:
	{
		if (Point >= 0 && Point <= this->MocKill[0])
		{
			return this->GetMessage(19);
		}
		else if (Point >= this->MocKill[0]+1 && Point <= this->MocKill[1])
		{
			return this->GetMessage(20);
		}
		else if (Point >= this->MocKill[1] + 1 && Point <= this->MocKill[2])
		{
			return this->GetMessage(21);
		}
		else if (Point >= this->MocKill[2] + 1 && Point <= this->MocKill[3])
		{
			return this->GetMessage(22);
		}
		else if (Point >= this->MocKill[3] + 1 && Point <= 9999)
		{
			return this->GetMessage(23);
		}
		else
		{
			return "UnKnow";
		}
	}
	break;
	case 2:
	{
		if (Point >= 0 && Point <= this->MocKill[0])
		{
			return this->GetMessage(24);
		}
		else if (Point >= this->MocKill[0] + 1 && Point <= this->MocKill[1])
		{
			return this->GetMessage(25);
		}
		else if (Point >= this->MocKill[1] + 1 && Point <= this->MocKill[2])
		{
			return this->GetMessage(26);
		}
		else if (Point >= this->MocKill[2] + 1 && Point <= this->MocKill[3])
		{
			return this->GetMessage(27);
		}
		else if (Point >= this->MocKill[3] + 1 && Point <= 9999)
		{
			return this->GetMessage(28);
		}
		else
		{
			return "UnKnow";
		}
	}
	break;
	default:
		return "UnKnow";
	}
}



void CThanMaChien::UserDieProc(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	if (this->m_ThanMaChienEnable == 0 || this->GetState() != TM_EVENT_STATE_START)
	{
		return;
	}

	TM_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);
	TM_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

	if (lpUserA == 0 || lpUserB == 0)
	{
		return;
	}

	if(lpUserA->Team == TM_TEAMTHIENTHAN && lpUserB->Team == TM_TEAMACQUY)
	{
		this->ScoreRed += GetDiem(lpUserA->Diem);
	}
	else if(lpUserA->Team == TM_TEAMACQUY && lpUserB->Team == TM_TEAMTHIENTHAN) 
	{
		this->ScoreBlue += GetDiem(lpUserB->Diem);
	}

	lpUserA->Deaths++;
	lpUserB->Kills++;
	int oldDiem = lpUserB->Diem;
	lpUserB->Diem += GetDiem(lpUserA->Diem);

	// Kiểm tra mốc điểm và in ra thông báo
	if ((oldDiem <= this->MocKill[0] && lpUserB->Diem > this->MocKill[0]) ||
		(oldDiem <= this->MocKill[1] && lpUserB->Diem > this->MocKill[1]) ||
		(oldDiem <= this->MocKill[2] && lpUserB->Diem > this->MocKill[2]) ||
		(oldDiem <= this->MocKill[3] && lpUserB->Diem > this->MocKill[3]))
	{
		//LogAdd(LOG_RED, "SEND15");
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(13), &gObj[lpUserB->Index].Name, GetNameThanMa(lpUserB->Team, lpUserB->Diem));
	}
	
	//=== Cong Coin Kill
	if (this->BonusKill[0] > 0 || this->BonusKill[1] > 0 || this->BonusKill[2] > 0)
	{
		GDSetCoinSend(lpUserB->Index, this->BonusKill[0], this->BonusKill[1], this->BonusKill[2], "ThanMaChienCoinKill");
		gCashShop.CGCashShopPointRecv(lpObj->Index);
	}
	if (this->BonusKill[3] != -1)
	{
		gItemBagManager.DropItemByIndexItemBag(this->BonusKill[3], lpTarget); //Gui Item cho NV
	}
	

	//== Tinh Toan Rank
	this->CalcUserRank();
	this->SendBXHVeClient(0);
}

void CThanMaChien::NoticeSendToAll(int type,char* message,...) // OK
{
	char buff[256];

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	for(int n=0;n < MAX_THANMACHIEN_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) != 0)
		{
			gNotice.GCNoticeSend(this->User[n].Index,type,0,0,0,0,0,buff);
		}
	}
}

void CThanMaChien::StartTM()
{
	time_t theTime = time(NULL);
	struct tm *aTime = localtime(&theTime);

	int hour	= aTime->tm_hour;
	int minute	= aTime->tm_min+2;


	if (minute >= 60)
	{
		hour++;
		minute = minute-60; 
	}

	TM_TIME info;

	info.Year = -1;

	info.Month = -1;

	info.Day = -1;

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_TMStartTime.push_back(info);

	LogAdd(LOG_EVENT,"[Set ThanMaChien] At %2d:%2d:00",hour,minute);

	this->Init();
}

//void CThanMaChien::CalcUserRank() // OK
//{
//	for (int stt = 0; stt < MAX_THANMACHIEN_USER; stt++)
//	{
//		this->mIndexRank[stt] = -1;
//	}
//	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
//	{
//		if (OBJECT_RANGE(this->User[n].Index) == 0)
//		{
//			continue;
//		}
//
//		int rank = MAX_THANMACHIEN_USER;
//
//		for (int i = 0; i < MAX_THANMACHIEN_USER; i++)
//		{
//			if (OBJECT_RANGE(this->User[i].Index) == 0)
//			{
//				rank--;
//				continue;
//			}
//
//			if (this->User[n].Index == this->User[i].Index)
//			{
//				rank--;
//				continue;
//			}
//
//			if (this->User[n].Diem > this->User[i].Diem)
//			{
//				rank--;
//				continue;
//			}
//			else if (this->User[n].Diem == this->User[i].Diem)
//			{
//
//				if (this->User[n].Kills > this->User[i].Kills)
//				{
//					rank--;
//					continue;
//				}
//
//				if (this->User[n].Kills == this->User[i].Kills && n < i)
//				{
//					rank--;
//					continue;
//				}
//			}
//		}
//
//		this->User[n].Rank = (rank + 1);
//		if (this->User[n].Rank >= 1 && this->User[n].Rank <= 10)
//		{
//			int Stt = this->User[n].Rank - 1;
//			this->mIndexRank[Stt] = n;
//			//LogAdd(LOG_RED, "GETRANK %d ~ %d", this->mIndexRank[Stt], n);
//		}
//	}
//}

void CThanMaChien::CalcUserRank()
{
	// Reset danh sách thứ hạng
	for (int stt = 0; stt < MAX_THANMACHIEN_USER; stt++)
	{
		this->mIndexRank[stt] = -1;
	}

	// Sắp xếp danh sách người chơi dựa trên `Diem` và `Kills`
	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}

		int rank = 1; // Mặc định xếp hạng cao nhất

		for (int i = 0; i < MAX_THANMACHIEN_USER; i++)
		{
			if (OBJECT_RANGE(this->User[i].Index) == 0 || this->User[n].Index == this->User[i].Index)
			{
				continue;
			}

			// So sánh `Diem`, nếu `n` có điểm thấp hơn `i` thì giảm thứ hạng
			if (this->User[n].Diem < this->User[i].Diem)
			{
				rank++;
			}
			else if (this->User[n].Diem == this->User[i].Diem) // Nếu điểm bằng nhau, xét số Kills
			{
				if (this->User[n].Kills < this->User[i].Kills)
				{
					rank++;
				}
				else if (this->User[n].Kills == this->User[i].Kills && n > i) // Nếu cùng Kills, xét chỉ số nhỏ hơn
				{
					rank++;
				}
			}
		}

		this->User[n].Rank = rank; // Gán thứ hạng đã tính toán

		if (rank >= 1 && rank <= 10)
		{
			this->mIndexRank[rank - 1] = n;
		}

		// Ghi log kiểm tra thứ hạng
		LPOBJ lpObj = &gObj[this->User[n].Index];
		LogAdd(LOG_GREEN, "[CalcUserRank] Rank %d: [%s] - Diem: %d - Kills: %d",
			rank, lpObj->Name, this->User[n].Diem, this->User[n].Kills);
	}
}

void CThanMaChien::SendBXHVeClient(BYTE OpenWindow)
{

	BYTE send[4096];

	PMSG_COUNTLIST_TM pMsg;

	pMsg.header.set(0xD7, 0x63, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	pMsg.ScoreThienThan = this->ScoreBlue;
	pMsg.ScoreAcQuy = this->ScoreRed;
	pMsg.OpenBXHWindow = OpenWindow;

	EVENTHANMA_BXH info;

	for (int n = 0; n < 10; n++)
	{
		if (OBJECT_RANGE(this->User[this->mIndexRank[n]].Index) == 0)
		{
			continue;
		}
		if (this->User[this->mIndexRank[n]].Rank > 0 && this->User[this->mIndexRank[n]].Rank <= 10)
		{
			memcpy(info.Name, gObj[this->User[this->mIndexRank[n]].Index].Name, sizeof(info.Name));
			info.Kill = this->User[this->mIndexRank[n]].Kills;
			info.Team = this->User[this->mIndexRank[n]].Team;
			info.Diem = this->User[this->mIndexRank[n]].Diem;
			pMsg.Count++;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}

	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	for (int n = 0; n < MAX_THANMACHIEN_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			DataSend(this->User[n].Index, send, size);
		}
	}
}
void CThanMaChien::CheckAFKUsers()
{
	// Chỉ kiểm tra nếu sự kiện đang diễn ra
	if (this->m_State != TM_EVENT_STATE_START)
	{
		return;
	}

	for (int i = 0; i < MAX_THANMACHIEN_USER; i++)
	{
		if (!OBJECT_RANGE(this->User[i].Index) || !gObjIsConnected(this->User[i].Index))
		{
			continue;
		}

		LPOBJ lpObj = &gObj[this->User[i].Index];

		// Chỉ kiểm tra nếu người chơi đang trong bản đồ sự kiện
		if (lpObj->Map != this->EventMap)
		{
			return;
		}

		// Nếu người chơi thay đổi vị trí, đặt lại bộ đếm AFK
		if (lpObj->X != AfkUser[i].X || lpObj->Y != AfkUser[i].Y)
		{
			AfkUser[i].X = lpObj->X;
			AfkUser[i].Y = lpObj->Y;
			AfkUser[i].WarningCount = 0;
			AfkUser[i].LastMoveTime = GetTickCount();
			continue;
		}

		// Kiểm tra nếu người chơi đứng yên quá 30 giây
		if (GetTickCount() - AfkUser[i].LastMoveTime >= this->m_ThanMaChienAFKTime * 1000)
		{
			AfkUser[i].WarningCount++;

			if (AfkUser[i].WarningCount >= 3)
			{
				// Nếu nhận cảnh báo 3 lần, di chuyển về Lorencia
				LogAdd(LOG_RED, "[ThanMaChien][%s] [%s] AFK qua lau dua ve Lorencia!", lpObj->Account, lpObj->Name);
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2881));
				this->DelUser(this->User[i].Index);
				gObjMoveGate(lpObj->Index, 17);
				lpObj->EventExist = 0;
				AfkUser[i].WarningCount = 0; // Đặt lại bộ đếm
			}
			else
			{
				// Gửi cảnh báo nếu chưa đủ 3 lần
				LogAdd(LOG_RED, "[ThanMaChien] [%s] [%s] dang AFK, di chuyen de tranh bi truc xuat (%d/3)", lpObj->Account, lpObj->Name, AfkUser[i].WarningCount);
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2882), AfkUser[i].WarningCount);
			}

			AfkUser[i].LastMoveTime = GetTickCount();
		}
	}
}

#endif