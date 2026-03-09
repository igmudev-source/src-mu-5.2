// Raklion.cpp: implementation of the CRaklion class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Raklion.h"
#include "Map.h"
#include "MemScript.h"
#include "Message.h"
#include "Monster.h"
#include "MonsterSetBase.h"
#include "Notice.h"
#include "RaklionBattleUserMng.h"
#include "RaklionUtil.h"
#include "ServerInfo.h"
#include "Util.h"
#include "ScheduleManager.h"


CRaklion gRaklion;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CRaklion::CRaklion() // OK
{
	this->m_State = NHEN_STATE_TRONG;
	this->m_RemainTime = 0;
	this->m_TargetTime = 0;
	this->m_TickCount = GetTickCount();
	this->MinutesLeft = -1;
	this->ClearData();
}

CRaklion::~CRaklion() // OK
{

}


void CRaklion::ClearData() // OK
{
	this->m_IsComplete = 0;
	this->m_AppearanceMSec = 0;
	this->m_BossZoneCloseMSec = 0;
	this->m_BossZoneOpenMSec = 0;
	this->m_BossEggHalfChecked = 0;
	this->m_BossEggCount = 0;
	this->m_BossEggCountTotal = 0;
}

void CRaklion::Init() // OK
{
	if (this->m_Enabled == 0)
	{

		this->SetState(NHEN_STATE_TRONG);
	}
	else
	{
		this->SetState(NHEN_STATE_CHO);
	}
}


void CRaklion::Load(char* path) // OK
{
	this->m_HangNhenTime.clear();

	this->ClearData();

	this->m_Enabled = 0;
	this->m_EventTime = 0;
	this->m_WarningTime = 0;
	this->m_Delay = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}
	pugi::xml_node oRaklion = file.child("Raklion");
	//--
	pugi::xml_node eRaklion = oRaklion.child("EventTime");
	for (pugi::xml_node rRaklion = eRaklion.child("Time"); rRaklion; rRaklion = rRaklion.next_sibling()) {
		HANG_NHEN_TIME info;
		info.Year = rRaklion.attribute("Year").as_int();
		info.Month = rRaklion.attribute("Month").as_int();
		info.Day = rRaklion.attribute("Day").as_int();
		info.DayOfWeek = rRaklion.attribute("DayOfWeek").as_int();
		info.Hour = rRaklion.attribute("Hour").as_int();
		info.Minute = rRaklion.attribute("Minute").as_int();
		info.Second = rRaklion.attribute("Second").as_int();
		this->m_HangNhenTime.push_back(info);
	}

	pugi::xml_node eConfig = oRaklion.child("ConfigEvent");
	for (pugi::xml_node rRaklionConfig = eConfig.child("Config"); rRaklionConfig; rRaklionConfig = rRaklionConfig.next_sibling())
	{
		this->m_Enabled = rRaklionConfig.attribute("Enabled").as_int();
		this->m_WarningTime = rRaklionConfig.attribute("WarningTime").as_int();
		this->m_EventTime = rRaklionConfig.attribute("EventTime").as_int();
		gRaklionSelupan.m_SelupanSkillDelay = rRaklionConfig.attribute("SkillDelay").as_int();



		//	LogAdd(LOG_EVENT,"Debug  m_Enabled %d m_WarningTime %d m_EventTime %d WinnerTime %d", this->m_Enabled,this->m_WarningTime,this->m_EventTime,gRaklionSelupan.GetSelupanSkillDelay());
	}

	pugi::xml_node ePattern = oRaklion.child("Pattern");
	for (pugi::xml_node rPattern = ePattern.child("Config"); rPattern; rPattern = rPattern.next_sibling())
	{
		gRaklionBattleOfSelupan.m_PatternCondition[0] = rPattern.attribute("Pattern1").as_int();
		gRaklionBattleOfSelupan.m_PatternCondition[1] = rPattern.attribute("Pattern2").as_int();
		gRaklionBattleOfSelupan.m_PatternCondition[2] = rPattern.attribute("Pattern3").as_int();
		gRaklionBattleOfSelupan.m_PatternCondition[3] = rPattern.attribute("Pattern4").as_int();
		gRaklionBattleOfSelupan.m_PatternCondition[4] = rPattern.attribute("Pattern5").as_int();
		gRaklionBattleOfSelupan.m_PatternCondition[5] = rPattern.attribute("Pattern6").as_int();
	}

	//-Config boss 1
	pugi::xml_node eEgg = oRaklion.child("Egg");
	this->m_BossEggHalf = eEgg.attribute("BossEggHalf").as_int();
	this->m_BossEggMax = eEgg.attribute("BossEggMax").as_int();

	pugi::xml_node Message = oRaklion.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_NHEN info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_NHEN>(info.Index, info));
	}

	//============

	this->Init();

}

char* CRaklion::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_NHEN>::iterator it = this->m_MessageInfoBP.find(index);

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

void CRaklion::MainProc() // OK
{

	DWORD elapsed = GetTickCount() - this->m_TickCount;

	if (elapsed < 1000)
	{
		return;
	}

	this->m_TickCount = GetTickCount();

	this->m_RemainTime = (int)difftime(this->m_TargetTime, time(0));


	if (this->m_Enabled == 0)
	{
		if (gEventName.GlobalRemainTime(Selupan) != -1)
		{
			gEventName.GlobalRemainTime(Selupan, -1);
		}
	}
	else
	{
		if(this->m_State == NHEN_STATE_CHO)
		{
			gEventName.GlobalRemainTime(Selupan, this->m_RemainTime);
		}
		else
		{
			if (gEventName.GlobalRemainTime(Selupan) != 0)
			{
				gEventName.GlobalRemainTime(Selupan, 0);
			}
		}
	}

	//if (gEventName.GlobalRemainTime(12) > 0)
	//{
	//	if (/*this->m_State != NHEN_STATE_CHO && */this->m_State != NHEN_STATE_TRONG)
	//	{
	//		gEventName.GlobalRemainTime(12, 0);
	//	}
	//}

	//if (this->m_Enabled == 0)
	//{
	//	if (gServerDisplayer.HangNhen != -1)
	//	{
	//		gServerDisplayer.HangNhen = -1;
	//	}
	//}
	//else
	//{
	//	if (this->m_State == NHEN_STATE_CHO)
	//	{
	//		gServerDisplayer.HangNhen = this->m_RemainTime;
	//	}
	//	else
	//	{
	//		if (gServerDisplayer.HangNhen != 0)
	//		{
	//			gServerDisplayer.HangNhen = 0;
	//		}
	//	}
	//}


	//LogAdd(LOG_EVENT,"Debug  MainProc %d (State %d)",this->m_RemainTime,this->m_State);

	gRaklionBattleUserMng.CheckUserOnRaklionBossMap();

	gRaklionBattleUserMng.CheckUserState();

	switch (this->m_State)
	{
	case NHEN_STATE_TRONG:
		this->ProcState_TRONG();
		break;
	case NHEN_STATE_CHO:
		this->ProcState_CHO();
		break;
	case NHEN_STATE_BATDAU:
		this->ProcState_BATDAU();
		break;
	case NHEN_STATE_THATRUNG:
		this->ProcState_THATRUNG();
		break;
	case NHEN_STATE_THANHEN:
		this->ProcState_THANHEN();
		break;
	case RAKLION_STATE_NOTIFY3:
		this->ProcState_NOTIFY3();
		break;
	case RAKLION_STATE_CLOSE_DOOR:
		this->ProcState_CLOSE_DOOR();
		break;
	case RAKLION_STATE_ALL_USER_DIE:
		this->ProcState_ALL_USER_DIE();
		break;
	case RAKLION_STATE_NOTIFY4:
		this->ProcState_NOTIFY4();
		break;
	case RAKLION_STATE_END:
		this->ProcState_END();
		break;
	}

}

void CRaklion::ProcState_TRONG() // OK
{

}

void CRaklion::ProcState_CHO() // OK
{

	if (this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime * 60))
	{
		int minutes = this->m_RemainTime / 60;

		if ((this->m_RemainTime % 60) == 0)
		{
			minutes--;
		}

		if (this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;
			//LogAdd(LOG_RED, "SEND92");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(0), (MinutesLeft + 1));
			////LogAdd(LOG_RED, "[CHECK ERRRO] Check 22");
		}
		if (this->m_Active == 0) { this->m_Active = 1; }
	}

	if (this->m_RemainTime > 0 && this->m_RemainTime <= 5)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(1), m_RemainTime);
	}

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(2)); //Bat Dau Su Kien

		this->SetState(NHEN_STATE_BATDAU);
	}
}

void CRaklion::ProcState_BATDAU() // OK
{
	if (this->m_RemainTime > 0 && this->m_RemainTime <= 300)
	{
		int minutes = this->m_RemainTime / 60;

		if (this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(3), (MinutesLeft + 1));
		}
	}

	if (this->m_BossEggHalfChecked == 0 && this->GetBossEggCount() <= this->m_BossEggHalf)
	{
		this->m_BossEggHalfChecked = 0;
		this->SetState(NHEN_STATE_THATRUNG);
	}

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(4));

		this->m_Active = 0;

		this->SetState(NHEN_STATE_CHO);

		this->BossEggDeleteAll();

		this->m_RaklionBattleOfSelupan.DeleteSelupan();

		this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

		this->m_RaklionBattleOfSelupan.ResetAllData();

		this->ClearData();

	}
}

void CRaklion::ProcState_THATRUNG() // OK
{
	if (this->m_RemainTime > 0 && this->m_RemainTime <= 300)
	{
		int minutes = this->m_RemainTime / 60;

		if (this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(3), (MinutesLeft + 1));
		}
	}

	if (this->m_BossEggHalfChecked == 0 && this->GetBossEggCount() <= this->m_BossEggHalf)
	{
		//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0,"check cai" );
		this->m_BossEggHalfChecked = 0;
		this->SetState(NHEN_STATE_THANHEN);


	}

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(4));




		this->m_Active = 0;

		this->SetState(NHEN_STATE_CHO);

		this->BossEggDeleteAll();

		this->m_RaklionBattleOfSelupan.DeleteSelupan();

		this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

		this->m_RaklionBattleOfSelupan.ResetAllData();

		this->ClearData();

	}
}

void CRaklion::ProcState_THANHEN() // OK
{

	if (this->m_RemainTime > 0 && this->m_RemainTime <= 300)
	{
		int minutes = this->m_RemainTime / 60;

		if (this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(3), (MinutesLeft + 1));
		}
	}
	this->m_RaklionBattleOfSelupan.SelupanLifeCheck();

	this->m_RaklionBattleOfSelupan.Run();

	//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0,"Nhen Xuat hien" );

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(4));



		this->m_Active = 0;

		this->SetState(NHEN_STATE_CHO);

		this->BossEggDeleteAll();

		this->m_RaklionBattleOfSelupan.DeleteSelupan();

		this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

		this->m_RaklionBattleOfSelupan.ResetAllData();

		this->ClearData();

	}
}



void CRaklion::SetState_TRONG() // OK
{

}

void CRaklion::SetState_CHO() // OK
{
	this->CheckSync();
}

void CRaklion::SetState_BATDAU() // OK
{

	this->m_RemainTime = this->m_EventTime * 60;

	this->m_TargetTime = (int)(time(0) + this->m_RemainTime);

	this->BossEggRegenAll();
}

void CRaklion::SetState_THATRUNG() // OK
{
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(5));
	this->BossEggRegenAll();


}

void CRaklion::SetState_THANHEN() // OK
{
	//LogAdd(LOG_BLACK,"Check Nhen",this->m_State);
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(6));
	this->m_RaklionBattleOfSelupan.SetState(SELUPAN_STATE_STANDBY);
	this->SetState(RAKLION_STATE_CLOSE_DOOR);
}


void CRaklion::ProcState_IDLE() // OK
{
	if (this->m_BossEggCountTotal > 0 && this->GetBossEggCount() == 0)
	{
		this->SetState(RAKLION_STATE_STANDBY);
		return;
	}

	if (this->m_BossEggHalfChecked == 0 && this->GetBossEggCount() <= this->m_BossEggHalf)
	{
		this->m_BossEggHalfChecked = 1;
		this->SetState(RAKLION_STATE_NOTIFY1);
	}
}

void CRaklion::ProcState_NOTIFY1() // OK
{
	this->SetState(RAKLION_STATE_IDLE);
}

void CRaklion::ProcState_STANDBY() // OK
{
	if (((DWORD)this->m_AppearanceDelay * 1000) <= (GetTickCount() - this->m_AppearanceMSec))
	{
		this->SetState(RAKLION_STATE_NOTIFY2);
		return;
	}
}

void CRaklion::ProcState_NOTIFY2() // OK
{
	this->SetState(RAKLION_STATE_READY);
}

void CRaklion::ProcState_READY() // OK
{
	this->SetState(RAKLION_STATE_START_BATTLE);
}

void CRaklion::ProcState_START_BATTLE() // OK
{
	if (((DWORD)this->m_BossZoneCloseDelay * 1000) <= (GetTickCount() - this->m_BossZoneCloseMSec))
	{
		this->SetState(RAKLION_STATE_NOTIFY3);
		return;
	}

	this->m_RaklionBattleOfSelupan.SelupanLifeCheck();

	this->m_RaklionBattleOfSelupan.Run();
}

void CRaklion::ProcState_NOTIFY3() // OK
{
	this->m_RaklionBattleOfSelupan.SelupanLifeCheck();

	this->m_RaklionBattleOfSelupan.Run();

	this->SetState(RAKLION_STATE_CLOSE_DOOR);
}

void CRaklion::ProcState_CLOSE_DOOR() // OK
{
	if (gRaklionBattleUserMng.CheckBattleUsers() != 0)
	{
		this->m_RaklionBattleOfSelupan.SetSuccessValue(0);
		this->SetState(RAKLION_STATE_ALL_USER_DIE);
		return;
	}

	if (this->m_RaklionBattleOfSelupan.GetBattleOfSelupanState() == SELUPAN_STATE_DIE)
	{
		this->m_RaklionBattleOfSelupan.SetSuccessValue(1);
		this->SetState(RAKLION_STATE_NOTIFY4);
		return;
	}

	this->m_RaklionBattleOfSelupan.SelupanLifeCheck();

	this->m_RaklionBattleOfSelupan.Run();
}

void CRaklion::ProcState_ALL_USER_DIE() // OK
{
	this->SetState(RAKLION_STATE_NOTIFY4);
}

void CRaklion::ProcState_NOTIFY4() // OK
{
	if (((DWORD)this->m_BossZoneOpenDelay * 1000) <= (GetTickCount() - this->m_BossZoneOpenMSec))
	{
		this->SetState(RAKLION_STATE_END);
		return;
	}
}

void CRaklion::ProcState_END() // OK
{
	this->SetState(RAKLION_STATE_IDLE);
}



void CRaklion::SetState(int state) // OK
{
	this->m_State = state;

	switch (this->m_State)
	{
	case NHEN_STATE_TRONG:
		this->SetState_TRONG();
		break;
	case NHEN_STATE_CHO:
		this->SetState_CHO();
		break;
	case NHEN_STATE_BATDAU:
		this->SetState_BATDAU();
		break;
	case NHEN_STATE_THATRUNG:
		this->SetState_THATRUNG();
		break;
	case NHEN_STATE_THANHEN:
		this->SetState_THANHEN();
		break;
	case RAKLION_STATE_NOTIFY3:
		this->SetState_NOTIFY3();
		break;
	case RAKLION_STATE_CLOSE_DOOR:
		this->SetState_CLOSE_DOOR();
		break;
	case RAKLION_STATE_ALL_USER_DIE:
		this->SetState_ALL_USER_DIE();
		break;
	case RAKLION_STATE_NOTIFY4:
		this->SetState_NOTIFY4();
		break;
	case RAKLION_STATE_END:
		this->SetState_END();
		break;
	}
}

void CRaklion::SetState_IDLE() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> IDLE", this->m_RaklionState);

	this->SetRaklionState(RAKLION_STATE_IDLE);
}

void CRaklion::SetState_NOTIFY1() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> NOTIFY1", this->m_RaklionState);

	this->SetRaklionState(RAKLION_STATE_NOTIFY1);
}

void CRaklion::SetState_STANDBY() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> STANDBY", this->m_RaklionState);

	this->m_AppearanceMSec = GetTickCount();

	this->SetRaklionState(RAKLION_STATE_STANDBY);
}

void CRaklion::SetState_NOTIFY2() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> NOTIFY2", this->m_RaklionState);

	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(320), (((this->m_BossZoneCloseDelay / 60) == 0) ? 1 : (this->m_BossZoneCloseDelay / 60)));

	this->SetRaklionState(RAKLION_STATE_NOTIFY2);
}

void CRaklion::SetState_READY() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> READY", this->m_RaklionState);

	this->m_RaklionBattleOfSelupan.SetState(SELUPAN_STATE_STANDBY);

	this->SetRaklionState(RAKLION_STATE_READY);
}

void CRaklion::SetState_START_BATTLE() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> START_BATTLE", this->m_RaklionState);

	this->m_BossZoneCloseMSec = GetTickCount();

	this->SetRaklionState(RAKLION_STATE_START_BATTLE);
}

void CRaklion::SetState_NOTIFY3() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> NOTIFY3", this->m_RaklionState);

	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(321));

	this->SetRaklionState(RAKLION_STATE_NOTIFY3);
}

void CRaklion::SetState_CLOSE_DOOR() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> CLOSE_DOOR", this->m_RaklionState);

	this->SetRaklionState(RAKLION_STATE_CLOSE_DOOR);
}

void CRaklion::SetState_ALL_USER_DIE() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> ALL_USER_DIE", this->m_RaklionState);

	this->m_RaklionBattleOfSelupan.DeleteSelupan();

	this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

	this->SetRaklionState(RAKLION_STATE_ALL_USER_DIE);
}

void CRaklion::SetState_NOTIFY4() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> NOTIFY4", this->m_RaklionState);

	this->m_BossZoneOpenMSec = GetTickCount();

	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(323), (((this->m_BossZoneOpenDelay / 60) == 0) ? 1 : (this->m_BossZoneOpenDelay / 60)));

	gRaklionUtil.NotifyRaklionResult(this->m_RaklionBattleOfSelupan.GetSuccessValue());

	this->SetRaklionState(RAKLION_STATE_NOTIFY4);
}

void CRaklion::SetState_END() // OK
{
	LogAdd(LOG_BLACK, "[ RAKLION ] State(%d) -> END", this->m_RaklionState);

	/*this->BossEggDeleteAll();

	this->m_RaklionBattleOfSelupan.DeleteSelupan();

	this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

	this->m_RaklionBattleOfSelupan.ResetAllData();

	this->ClearData();

	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(324));

	this->BossEggRegenAll();

	this->SetRaklionState(RAKLION_STATE_END);*/


	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(4));

	this->m_Active = 0;

	this->SetState(NHEN_STATE_CHO);

	this->BossEggDeleteAll();

	this->m_RaklionBattleOfSelupan.DeleteSelupan();

	this->m_RaklionBattleOfSelupan.DeleteSummonMonster();

	this->m_RaklionBattleOfSelupan.ResetAllData();

	this->ClearData();

	this->SetRaklionState(RAKLION_STATE_END);
}

void CRaklion::SetRaklionState(int state) // OK
{
	this->m_RaklionState = state;
}

void CRaklion::SetRaklionDetailState(int state) // OK
{
	this->m_RaklionBattleOfSelupan.SetBattleOfSelupanState(state);
}

void CRaklion::SelupanDie(int index) // OK
{
	if (OBJECT_RANGE(this->m_RaklionBattleOfSelupan.GetSelupanObjIndex()) == 0)
	{
		return;
	}

	if (this->m_RaklionBattleOfSelupan.GetSelupanObjIndex() != index)
	{
		return;
	}

	this->m_RaklionBattleOfSelupan.SetSelupanObjIndex(-1);
}

void CRaklion::RaklionMonsterDieProc(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpObj);

	if (OBJECT_RANGE(aIndex) != 0)
	{
		lpTarget = &gObj[aIndex];
	}

	if (lpObj->Class == 459)
	{
		this->SelupanDie(lpObj->Index);
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(322), lpTarget->Name);
	}

	if (lpObj->Class >= 460 && lpObj->Class <= 462)
	{
		this->BossEggDie();
		gRaklionUtil.NotifyRaklionObjectCount(this->GetBossEggCount(), 0);
	}
}

bool CRaklion::BossEggRegen() // OK
{
	if (this->m_BossEggCount >= this->m_BossEggMax)
	{
		LogAdd(LOG_RED, "[ RAKLION ] BossEggRegenCount Error : (%d)", this->m_BossEggCount);
		return 0;
	}

	this->m_BossEggCount++;

	return 1;
}

bool CRaklion::BossEggDie() // OK
{
	if (this->m_BossEggCount <= 0)
	{
		LogAdd(LOG_RED, "[ RAKLION ] BossEggDieCount Error : (%d)", this->m_BossEggCount);
		return 0;
	}

	this->m_BossEggCount--;
	return 1;
}

void CRaklion::BossEggRegenAll() // OK
{
	std::vector<MONSTER_SET_BASE_INFO> base_info = gMonsterSetBase.GetMonsterMap(MAP_RAKLION2);

	//for(int n=0;n < gMonsterSetBase.m_count;n++)
	for (int n = 0; n < base_info.size(); n++)
	{
		MONSTER_SET_BASE_INFO* lpInfo = &base_info[n];
		//MONSTER_SET_BASE_INFO* lpInfo = &gMonsterSetBase.m_MonsterSetBaseInfo[n];

		if (lpInfo->Type != 4 || (lpInfo->MonsterClass != 460 && lpInfo->MonsterClass != 461 && lpInfo->MonsterClass != 462) || lpInfo->Map != MAP_RAKLION2)
		{
			continue;
		}

		int index = gObjAddMonster(lpInfo->Map);

		if (OBJECT_RANGE(index) == 0)
		{
			continue;
		}

		//if (gObjSetPosMonster(index, n) == 0)
		if (gObjSetPosMonster(index, lpInfo->index) == 0)
		{
			gObjDel(index);
			continue;
		}

		if (gObjSetMonster(index, lpInfo->MonsterClass) == 0)
		{
			gObjDel(index);
			continue;
		}

		if (this->BossEggRegen() == 0)
		{
			gObjDel(index);
			continue;
		}
	}

	this->m_BossEggCountTotal = this->GetBossEggCount();

	LogAdd(LOG_BLACK, "[ RAKLION ] [ BossEggRegen ] : BossEgg(%d ea)", this->GetBossEggCount());
}

void CRaklion::BossEggDeleteAll() // OK
{
	for (int n = OBJECT_START_MONSTER; n < MAX_OBJECT_MONSTER; n++)
	{
		if (gObjIsConnected(n) != 0 && gObj[n].Map == MAP_RAKLION2 && (gObj[n].Class == 460 || gObj[n].Class == 461 || gObj[n].Class == 462))
		{
			gObjDel(n);
			this->BossEggDie();
		}
	}

	this->m_BossEggCountTotal = this->GetBossEggCount();

	LogAdd(LOG_BLACK, "[ RAKLION ] [ BossEggDelete ] : BossEgg(%d ea)", this->GetBossEggCount());
}

int CRaklion::GetRaklionState() // OK
{
	return this->m_State;
}

int CRaklion::GetRaklionDetailState() // OK
{
	return this->m_RaklionBattleOfSelupan.GetBattleOfSelupanState();
}

int CRaklion::GetBossEggCount() // OK
{
	int count = 0;

	for (int n = OBJECT_START_MONSTER; n < MAX_OBJECT_MONSTER; n++)
	{
		if (gObjIsConnected(n) != 0 && gObj[n].Map == MAP_RAKLION2 && (gObj[n].Class == 460 || gObj[n].Class == 461 || gObj[n].Class == 462))
		{
			count++;
		}
	}

	return count;
}

void CRaklion::CheckSync() // OK
{

	if (this->m_HangNhenTime.empty() != 0)
	{
		this->SetState(NHEN_STATE_TRONG);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for (std::vector<HANG_NHEN_TIME>::iterator it = this->m_HangNhenTime.begin(); it != this->m_HangNhenTime.end(); it++)
	{
		ScheduleManager.AddSchedule(it->Year, it->Month, it->Day, it->Hour, it->Minute, it->Second, it->DayOfWeek);
	}

	if (ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(NHEN_STATE_TRONG);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(), time(0));

	this->m_TargetTime = (int)ScheduleTime.GetTime();

}

void CRaklion::StartBossNhen() // ok
{
	time_t theTime = time(NULL);
	struct tm* aTime = localtime(&theTime);

	int hour = aTime->tm_hour;
	int minute = aTime->tm_min + 2;

	if (minute >= 60)
	{
		hour++;
		minute = minute - 60;
	}

	HANG_NHEN_TIME info;

	info.Year = -1;

	info.Month = -1;

	info.Day = -1;

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_HangNhenTime.push_back(info);

	LogAdd(LOG_EVENT, "[Boss Raklion] Start %2d:%2d:00", hour, minute);

	this->Init();
}
