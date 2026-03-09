#include "stdafx.h"
#if (GuildVsGuild)
#include "EventGvG.h"
#include "Guild.h"
#include "GuildClass.h"
#include "EffectManager.h"
#include "Notice.h"
#include "Gate.h"
#include "ScheduleManager.h"
#include "Objectmanager.h"
#include "MemScript.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "Message.h"
#include "ServerInfo.h"
#include "Util.h"
#include "ItemBagManager.h"
#include "CustomRankUser.h"
#include "CustomGHRS.h"
#include "Log.h"
#include "Monster.h"

CGvGEvent gGvGEvent;

CGvGEvent::CGvGEvent()
{
	this->m_TickCount = GetTickCount();
	this->m_State = 0;
	this->m_RemainTime = 0;
	this->m_StandTime = 0;
	this->m_CloseTime = 0;
	this->m_TickCount = 0;
	this->m_WarningTime = 0;
	this->m_EventTime = 0;

	this->TotalPlayer = 0;

	this->UserCount = 0;

	this->Coin1 = 0;
	this->Coin2 = 0;
	this->Coin3 = 0;

	this->Winner = -1;

	this->CleanUser();
	this->CleanGuild();

	this->PhiWcoin = 0;
	this->PhiWcoinP = 0;
	this->PhiGp = 0;
	this->ThuePhi = 0;
	this->UserCount = 0;

	this->m_RefundAllDone = 0;
}

CGvGEvent::~CGvGEvent()
{

}

void CGvGEvent::Init()
{
	if (this->m_Enable == 0)
	{
		this->SetState(GVG_EVENT_STATE_BLANK);
	}
	else
	{
		this->SetState(GVG_EVENT_STATE_EMPTY);
	}
	this->UserCount = 0;
}

void CGvGEvent::Clear()
{
	this->TotalPlayer = 0;

	this->CleanUser();
	this->CleanGuild();

	this->Winner = -1;
}

void CGvGEvent::Load(char* path)
{
	// Khởi tạo đối tượng XML
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);
	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}

	// Xóa dữ liệu cũ
	this->m_GVGStartTime.clear();
	this->Clear();

	try
	{
		// Lấy thông tin thời gian sự kiện
		pugi::xml_node eventTimeNode = file.child("GVGEvent").child("EventTime");
		for (pugi::xml_node timeNode = eventTimeNode.child("Time"); timeNode; timeNode = timeNode.next_sibling())
		{
			GVG_TIME info;
			info.Year = timeNode.attribute("Year").as_int();
			info.Month = timeNode.attribute("Month").as_int();
			info.Day = timeNode.attribute("Day").as_int();
			info.DayOfWeek = timeNode.attribute("DayOfWeek").as_int();
			info.Hour = timeNode.attribute("Hour").as_int();
			info.Minute = timeNode.attribute("Minute").as_int();
			info.Second = timeNode.attribute("Second").as_int();
			this->m_GVGStartTime.push_back(info);
		}

		//-Config
		pugi::xml_node eEvenNPC = file.child("GVGEvent").child("EvenNPC");
		this->m_Enable = eEvenNPC.attribute("EnabledEvent").as_int();
		this->m_NPC = eEvenNPC.attribute("NPCClass").as_int();
		this->m_NPCMap = eEvenNPC.attribute("NPCMap").as_int();
		this->m_NPCX = eEvenNPC.attribute("NPCX").as_int();
		this->m_NPCY = eEvenNPC.attribute("NPCY").as_int();
		this->m_NPCDir = eEvenNPC.attribute("NPCDir").as_int();

		// Lấy thông tin cấu hình sự kiện
		pugi::xml_node eventConfigNode = file.child("GVGEvent").child("EventConfig");
		this->m_WarningTime = eventConfigNode.attribute("WarningTime").as_int();
		this->m_StandTime = eventConfigNode.attribute("StandTime").as_int();
		this->m_EventTime = eventConfigNode.attribute("EventTime").as_int();
		this->m_CloseTime = eventConfigNode.attribute("CloseTime").as_int();

		this->ReqItemIndex = eventConfigNode.attribute("ReqItemIndex").as_int();
		this->ReqItemLevel = eventConfigNode.attribute("ReqItemLevel").as_int();
		this->ReqItemCount = eventConfigNode.attribute("ReqItemCount").as_int();
		this->EventMap = eventConfigNode.attribute("EventMap").as_int();
		this->WaitingGate = eventConfigNode.attribute("WaitingGate").as_int();
		this->StartGate = eventConfigNode.attribute("StartGate").as_int();
		this->MinLevel = eventConfigNode.attribute("MinLevel").as_int();
		this->MaxLevel = eventConfigNode.attribute("MaxLevel").as_int();
		this->MinReset = eventConfigNode.attribute("MinReset").as_int();
		this->MaxReset = eventConfigNode.attribute("MaxReset").as_int();
		this->MinMasterReset = eventConfigNode.attribute("MinMasterReset").as_int();
		this->MaxMasterReset = eventConfigNode.attribute("MaxMasterReset").as_int();
		this->MaxGHRS = eventConfigNode.attribute("MaxGHRS").as_int();
		this->MaxGHLV = eventConfigNode.attribute("MaxGHLV").as_int();

		// Lấy thông tin phần thưởng
		pugi::xml_node eventRewardNode = file.child("GVGEvent").child("EventReward");
		this->Coin1 = eventRewardNode.attribute("Coin1").as_int();
		this->Coin2 = eventRewardNode.attribute("Coin2").as_int();
		this->Coin3 = eventRewardNode.attribute("Coin3").as_int();
		this->ItemBonus = eventRewardNode.attribute("ItemBonus").as_int();
		this->BagKill = eventRewardNode.attribute("BagKill").as_int();

		// Lấy thông tin phí tham gia sự kiện
		pugi::xml_node eventFeeNode = file.child("GVGEvent").child("EventFee");
		this->PhiWcoin = eventFeeNode.attribute("PhiWcoin").as_int();
		this->PhiWcoinP = eventFeeNode.attribute("PhiWcoinP").as_int();
		this->PhiGp = eventFeeNode.attribute("PhiGp").as_int();
		this->ThuePhi = eventFeeNode.attribute("ThuePhi").as_int();
	}
	catch (...)
	{
		ErrorMessageBox("Error occurred while processing the config.");
	}
}


void CGvGEvent::MainProc()
{
	if ((GetTickCount() - this->m_TickCount) >= 1000)
	{
		this->m_TickCount = GetTickCount();

		this->m_RemainTime = (int)difftime(this->TargetTime, time(0));

		if (this->m_Enable == 0)
		{
			if (gEventName.GlobalRemainTime(GVG_EVENT_TIME) != -1)
			{
				gEventName.GlobalRemainTime(GVG_EVENT_TIME, -1);
			}
		}
		else
		{
			if (this->m_State == GVG_EVENT_STATE_EMPTY)
			{
				gEventName.GlobalRemainTime(GVG_EVENT_TIME, this->m_RemainTime);
			}
			else
			{
				if (gEventName.GlobalRemainTime(GVG_EVENT_TIME) != 0)
				{
					gEventName.GlobalRemainTime(GVG_EVENT_TIME, 0);
				}
			}
		}


		for (int n = 0;n < MAX_GVGEVENT_USER;n++)
		{
			this->SendTime(this->User[n].Index, this->m_RemainTime, this->m_State);
		}


		switch (this->m_State)
		{
		case GVG_EVENT_STATE_BLANK:
			this->ProcState_BLANK();
			break;
		case GVG_EVENT_STATE_EMPTY:
			this->ProcState_EMPTY();
			break;
		case GVG_EVENT_STATE_STAND:
			this->ProcState_STAND();
			break;
		case GVG_EVENT_STATE_START:
			this->ProcState_START();
			break;
		case GVG_EVENT_STATE_CLEAN:
			this->ProcState_CLEAN();
			break;
		}
	}
}

void CGvGEvent::ProcState_BLANK() // OK
{

}

void CGvGEvent::ProcState_EMPTY() // OK
{
	if (this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime * 60))
	{
		this->CheckUser();

		this->EnterEnabled = 1;

		if ((this->AlarmMinSave = (((this->m_RemainTime % 60) == 0) ? ((this->m_RemainTime / 60) - 1) : (this->m_RemainTime / 60))) != this->AlarmMinLeft)
		{
			this->AlarmMinLeft = this->AlarmMinSave;

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(889), (this->AlarmMinLeft + 1));

			DWORD PVMColor = 0xFFFFFFFF;
			gNotice.GCNoticeSendToAll(eMessageBoss, 0, 0, (this->AlarmMinLeft + 1), PVMColor, 50 + 1, gMessage.GlobalText(3014)); //
		}
	}

	if (this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(891));
		this->NoticeSendToAll(1, gMessage.GlobalText(892), this->m_StandTime);
		this->SetState(GVG_EVENT_STATE_STAND);

		int PhiGVG = 0;
		if (this->PhiGp != 0)
		{
			PhiGVG = this->PhiGp;
		}
		else if (this->PhiWcoin != 0)
		{
			PhiGVG = this->PhiWcoin;
		}
		else if (this->PhiWcoinP != 0)
		{
			PhiGVG = this->PhiWcoinP;
		}

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2434), this->GetUserCount(), this->GetUserCount() * PhiGVG);
		//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, "%d Wc %d WP %d GP", this->GetUserCount() * this->PhiWcoin, this->GetUserCount() * this->PhiWcoinP, this->GetUserCount() * this->PhiGp);
	}
}

void CGvGEvent::SetNPC()
{
	if (this->m_Enable)
	{

		int index = gObjAddMonster(this->m_NPCMap);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->m_NPCX;
		int py = this->m_NPCY;

		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = this->m_NPCDir;
		lpObj->Map = this->m_NPCMap;

		if (gObjSetMonster(index, this->m_NPC) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC GVG");
	}
}

void CGvGEvent::SendTime(int aIndex, int Time, int State)
{

	PMSG_GvG_SEND_TIME pMsg;
	pMsg.Head.set(0xFB, 0x99, sizeof(pMsg));
	pMsg.Time = Time;
	pMsg.State = State;
	pMsg.map = this->EventMap;
	DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
}

void CGvGEvent::ProcState_STAND()
{
	this->CheckUser();

	if (this->GetUserCount() < gServerInfo.m_GvGEventMinUsers)
	{
		this->NoticeSendToAll(0, gMessage.GlobalText(901)); // “không đủ người”
		if (!this->m_RefundAllDone) { this->RefundEntryFeeAll("GvG_Refund_NotEnoughUsers"); this->m_RefundAllDone = 1; }
		this->SetState(GVG_EVENT_STATE_EMPTY);
		return;
	}

	if (this->GetGuildCount() < 2)
	{
		this->NoticeSendToAll(0, gMessage.GlobalText(901)); // “không đủ guild”
		if (!this->m_RefundAllDone) { this->RefundEntryFeeAll("GvG_Refund_NotEnoughGuilds"); this->m_RefundAllDone = 1; }
		this->SetState(GVG_EVENT_STATE_EMPTY);
		return;
	}

	if (this->m_RemainTime <= 0)
	{
		if (this->TotalPlayer >= gServerInfo.m_GvGEventMinUsers)
		{
			int n;
			for (n = 0; n < MAX_GVGEVENT_USER; n++)
			{
				gObjMoveGate(this->User[n].Index, this->StartGate);
			}
			this->NoticeSendToAll(0, gMessage.GlobalText(893));
			this->SetState(GVG_EVENT_STATE_START);
		}
		else
		{
			this->NoticeSendToAll(0, gMessage.GlobalText(894)); // “hủy do không đủ”
			if (!this->m_RefundAllDone) { this->RefundEntryFeeAll("GvG_Refund_StandTimeout"); this->m_RefundAllDone = 1; }
			this->SetState(GVG_EVENT_STATE_EMPTY);
		}
	}
}


void CGvGEvent::ProcState_START() // OK
{
	this->CheckUser();

	if (this->GetUserCount() == 0)
	{
		this->SetState(GVG_EVENT_STATE_EMPTY);
		this->NoticeSendToAll(0, gMessage.GlobalText(901));
		return;
	}

	if (this->GetUserCount() == 1)
	{
		//this->NoticeSendToAll(0, "Con 1 nguoi");
		this->NoticeSendToAll(0, gMessage.GlobalText(901));
		this->SetState(GVG_EVENT_STATE_CLEAN);
		return;
	}

	if (this->m_RemainTime == 3)
	{
		//this->NoticeSendToAll(0, "Het thoi gian");
		this->NoticeSendToAll(0, gMessage.GlobalText(2437));
		this->SetState(GVG_EVENT_STATE_CLEAN);
	}

	if (this->m_RemainTime == 2)
	{
		//this->NoticeSendToAll(0, "Het thoi gian");
		this->NoticeSendToAll(0, gMessage.GlobalText(2438));
		this->SetState(GVG_EVENT_STATE_CLEAN);
	}

	if (this->m_RemainTime == 1)
	{
		//this->NoticeSendToAll(0, "Het thoi gian");
		this->NoticeSendToAll(0, gMessage.GlobalText(2439));
		this->SetState(GVG_EVENT_STATE_CLEAN);
	}

	if (this->m_RemainTime <= 0)
	{
		//this->NoticeSendToAll(0, "Het thoi gian");
		this->NoticeSendToAll(0, gMessage.GlobalText(894));
		this->SetState(GVG_EVENT_STATE_CLEAN);
	}
}

void CGvGEvent::ProcState_CLEAN() // OK
{
	this->CheckUser();

	if (this->m_RemainTime <= 0)
	{
		this->SetState(GVG_EVENT_STATE_EMPTY);
	}
}

void CGvGEvent::SetState(int state) // OK
{
	switch ((this->m_State = state))
	{
	case GVG_EVENT_STATE_BLANK:
		this->SetState_BLANK();
		break;
	case GVG_EVENT_STATE_EMPTY:
		this->SetState_EMPTY();
		break;
	case GVG_EVENT_STATE_STAND:
		this->SetState_STAND();
		break;
	case GVG_EVENT_STATE_START:
		this->SetState_START();
		break;
	case GVG_EVENT_STATE_CLEAN:
		this->SetState_CLEAN();
		break;
	}
}

void CGvGEvent::SetState_BLANK() // OK
{

}

void CGvGEvent::SetState_EMPTY() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->ClearUser();
	this->ClearGuild();

	this->Winner = -1;

	this->CheckSync();
}

void CGvGEvent::SetState_STAND() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;
	this->m_RefundAllDone = 0; // mở lại cờ khi bước sang kỳ mới
	this->m_RemainTime = this->m_StandTime * 60;

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}

void CGvGEvent::SetState_START() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;
	this->m_RefundAllDone = 0; // mở lại cờ khi bước sang kỳ mới

	this->m_RemainTime = this->m_EventTime * 60;

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}

void CGvGEvent::SetState_CLEAN() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->CalcRank();
	int aIndexGMT = 0;  // === aIndexGMT  = Guild Master = chu gui
	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			//gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
			gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);

			if (this->User[n].Guild == this->Winner)
			{
				LPOBJ lpObj = &gObj[this->User[n].Index];
				if (lpObj->GuildStatus == 128)
				{
					aIndexGMT = lpObj->Index;
				}
			}
		}
	}

	this->UserCount = this->GetGuildCount();

	if (aIndexGMT > 0)
	{
		LPOBJ lpTarget = &gObj[aIndexGMT];
		/*int WcoiC = this->UserCount * this->PhiWcoin - (((this->UserCount * this->PhiWcoin) / 100) * this->ThuePhi);
		int WcoiP = this->UserCount * this->PhiWcoinP - (((this->UserCount * this->PhiWcoinP) / 100) * this->ThuePhi);
		int GP = this->UserCount * this->PhiGp - (((this->UserCount * this->PhiGp) / 100) * this->ThuePhi);*/

		int totalUsers = this->UserCount;
		int taxedWcoinC = totalUsers * this->PhiWcoin - (((totalUsers * this->PhiWcoin) / 100) * this->ThuePhi);
		int taxedWcoinP = totalUsers * this->PhiWcoinP - (((totalUsers * this->PhiWcoinP) / 100) * this->ThuePhi);
		int taxedGP = totalUsers * this->PhiGp - (((totalUsers * this->PhiGp) / 100) * this->ThuePhi);

		taxedWcoinC = max(0, taxedWcoinC);
		taxedWcoinP = max(0, taxedWcoinP);
		taxedGP = max(0, taxedGP);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2435), lpTarget->GuildName);

		if (this->Coin1 > 0 )
		{
			GDSetCoinSend(aIndexGMT, taxedWcoinC, 0, 0, "GvG_WIN");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2436), taxedWcoinC);
		}
		if (this->Coin2 > 0 )
		{
			GDSetCoinSend(aIndexGMT, 0, taxedWcoinP, 0, "GvG_WIN");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2436), taxedWcoinP);
		}
		if (this->Coin3 > 0)
		{
			GDSetCoinSend(aIndexGMT, 0, 0, taxedGP, "GvG_WIN");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2436), taxedGP);
		}

		if ( this->ItemBonus > 0)
		{
			gItemBagManager.DropItemByIndexItemBag(this->ItemBonus, &gObj[aIndexGMT]);
		}

		gLog.Output(LOG_Coin, "[GvG] Guild Master %s nhan thuong: WcoinC: %d, WcoinP: %d, GP: %d", lpTarget->Name, taxedWcoinC, taxedWcoinP, taxedGP);

	}

	this->m_RemainTime = this->m_CloseTime * 60;

	this->TargetTime = (int)(time(0) + this->m_RemainTime);
}

void CGvGEvent::CheckSync() // OK
{
	if (this->m_GVGStartTime.empty() != 0)
	{
		this->SetState(GVG_EVENT_STATE_BLANK);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for (std::vector<GVG_TIME>::iterator it = this->m_GVGStartTime.begin();it != this->m_GVGStartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year, it->Month, it->Day, it->Hour, it->Minute, it->Second, it->DayOfWeek);
	}

	if (ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(GVG_EVENT_STATE_BLANK);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(), time(0));

	this->TargetTime = (int)ScheduleTime.GetTime();
}

int CGvGEvent::GetState() // OK
{
	return this->m_State;
}

bool CGvGEvent::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	if (!this->m_Enable) return false;

	if (lpNpc->Class == this->m_NPC &&
		lpNpc->Map == this->m_NPCMap &&
		lpNpc->X == this->m_NPCX &&
		lpNpc->Y == this->m_NPCY)
	{
		GCChatTargetSend(lpObj, lpNpc->Index, gMessage.GlobalText(890));

		if (this->CheckEnterEnabled(lpObj))
		{
			PMSG_GvGPANEL_REQ pRequest;
			pRequest.Head.set(0xFB, 0x01, sizeof(pRequest));
			DataSend(lpObj->Index, (LPBYTE)&pRequest, sizeof(pRequest));
		}

		return true;
	}

	return false;
}

bool CGvGEvent::CheckEnterEnabled(LPOBJ lpObj)
{

	if (OBJECT_RANGE(lpObj->PartyNumber) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
		return 0;
	}

#if (GHRS_TOP1_NEW)
	if (this->MaxGHRS == 1 && lpObj->Reset < gCustomGHRS.maxResets) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2074));
		return 0;
	}
#endif

#if (GHRS_TOP1_LV)
	if (this->MaxGHLV == 1 && lpObj->Level < gCustomGHLV.maxLevels) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2075));
		return 0;
	}
#endif

	if (lpObj->Guild != 0 && lpObj->Guild->WarState == 1)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
		return 0;
	}

	if (lpObj->Guild == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(898));
		return 0;
	}

	if (OBJECT_RANGE(lpObj->DuelUser) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
		return 0;
	}

	if (lpObj->PShopOpen != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(898));
		return 0;
	}


	if (this->GetEnterEnabled() == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(896));
		return 0;
	}

	if (lpObj->GuildStatus == G_MASTER && this->CheckReqItems(lpObj) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(897));
		return 0;
	}

	if (this->GetUserCount() >= gServerInfo.m_GvGEventMaxUsers)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
		return 0;
	}

	if (this->GetGuildCount() >= MAX_GVGEVENT_GUILD)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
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

	if (lpObj->GuildStatus != G_MASTER && this->CheckGuildMaster(lpObj->GuildNumber) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(899));
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "Chủ guild chưa vào");
		return 0;
	}

	if (lpObj->GuildStatus == G_MASTER && this->AddGuild(lpObj->GuildNumber) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(895));
		return 0;
	}

	gEffectManager.ClearAllEffect(lpObj);
	gObjViewportListProtocolCreate(lpObj);
	gObjectManager.CharacterUpdateMapEffect(lpObj);

	return 1;//this->AddUser(lpObj->Index);
}

bool CGvGEvent::CheckReqItems(LPOBJ lpObj)
{
	lpObj->ChaosLock = 1;
	int count = gItemManager.GetInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel);

	if (count < this->ReqItemCount)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(833));
		return false;
	}

	gItemManager.DeleteInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel, this->ReqItemCount);

	lpObj->ChaosLock = 0;
	return true;
}

int CGvGEvent::GetEnterEnabled() // OK
{
	return this->EnterEnabled;
}

int CGvGEvent::GetEnteredUserCount() // OK
{
	return this->GetUserCount();
}

bool CGvGEvent::CheckEnteredUser(int aIndex) // OK
{
	return ((this->GetUser(aIndex) == 0) ? 0 : 1);
}

bool CGvGEvent::CheckPlayerTarget(LPOBJ lpObj) // OK
{
	if (this->GetState() == GVG_EVENT_STATE_START)
	{
		if (this->EventMap == lpObj->Map)
		{
			if (this->CheckEnteredUser(lpObj->Index) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CGvGEvent::CheckPK(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (this->GetState() == GVG_EVENT_STATE_START)
	{
		if (this->EventMap == lpObj->Map)
		{
			if (lpTarget->GuildNumber != lpObj->GuildNumber)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CGvGEvent::CheckAttack(LPOBJ lpObj)
{
	if (this->GetState() != GVG_EVENT_STATE_START)
	{
		if (this->EventMap == lpObj->Map)
		{
			if (this->CheckEnteredUser(lpObj->Index) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CGvGEvent::CheckStandTarget(LPOBJ lpObj) // OK
{
	if (this->GetState() == GVG_EVENT_STATE_STAND || this->EnterEnabled == 1)
	{
		if (this->EventMap == lpObj->Map)
		{
			if (this->CheckEnteredUser(lpObj->Index) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CGvGEvent::CheckPlayerJoined(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (this->GetState() != GVG_EVENT_STATE_BLANK)
	{
		if (this->EventMap == lpObj->Map)
		{
			if (this->CheckEnteredUser(lpObj->Index) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CGvGEvent::CheckSelfTeam(LPOBJ lpObj, LPOBJ lpTarget)
{
	if (this->GetState() == GVG_EVENT_STATE_START)
	{
		GVG_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);
		GVG_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

		if (lpUserA == 0 || lpUserB == 0)
		{
			return 1;
		}

		if (lpUserA->Guild == lpUserB->Guild)
		{
			return 1;
		}
	}
	return 0;
}

bool CGvGEvent::AddUser(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	if (this->GetUser(aIndex) != 0)
	{
		return 0;
	}

	//if (gServerInfo.m_HWID_GVG > 0)
	//{

	//	if (HWID.CountMapPlayerByHWID(aIndex, this->WaitingGate, gObj[aIndex].ComputerHardware) > gServerInfo.m_HWID_GVG) //hwid event
	//	{

	//		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2070));
	//		return 0;
	//	}
	//}

	GVG_EVENT_GUILD* lpGuild = this->GetGuild(gObj[aIndex].GuildNumber);

	if (lpGuild == 0)
	{
		return 0;
	}

	// Kiem tra phi
	LPOBJ lpObj = &gObj[aIndex];
	if (this->PhiWcoin > 0 && lpObj->Coin1 < this->PhiWcoin)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2327), this->PhiWcoin);
		return 0;
	}

	if (this->PhiWcoinP > 0 && lpObj->Coin2 < this->PhiWcoinP)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2328), this->PhiWcoinP);
		return 0;
	}

	if (this->PhiGp > 0 && lpObj->Coin3 < this->PhiGp)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2329), this->PhiGp);
		return 0;
	}

	// LƯU SỐ TIỀN SẮP TRỪ
	int wc = this->PhiWcoin;
	int wp = this->PhiWcoinP;
	int gp = this->PhiGp;

	GDSetCoinSend(lpObj->Index, -wc, -wp, -gp, "GvG_ThuPhi");
	//

	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			continue;
		}

		this->User[n].Index = aIndex;
		this->User[n].Gate = lpGuild->Gate;
		this->User[n].Guild = lpGuild->Guild;
		this->User[n].Refunded = 0;   // CHƯA HOÀN
		this->User[n].PaidWC = wc;  // LƯU SỐ ĐÃ TRỪ
		this->User[n].PaidWP = wp;
		this->User[n].PaidGP = gp;

		this->TotalPlayer++;
		this->UserCount++;
		gEffectManager.ClearAllEffect(lpObj);
		gObjMoveGate(aIndex, this->WaitingGate);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2330), this->GetUserCount());
		//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, "%d Wc %d WP %d GP", this->GetUserCount() * this->PhiWcoin, this->GetUserCount()* this->PhiWcoinP, this->GetUserCount() * this->PhiGp);

		return 1;
	}
	return 0;
}

bool CGvGEvent::AddGuild(int index) // OK
{
	if (index <= 0)
	{
		return 0;
	}

	if (this->GetGuild(index) != 0)
	{
		return 1;
	}

	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild != -1)
		{
			continue;
		}

		this->Guild[n].Guild = index;
		this->Guild[n].Gate = this->StartGate + n;
		return 1;
	}
	return 0;
}

bool CGvGEvent::DelUser(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	GVG_EVENT_USER* lpUser = this->GetUser(aIndex);

	if (lpUser == 0)
	{
		return 0;
	}

	lpUser->Reset();
	this->TotalPlayer--;
	return 1;
}

GVG_EVENT_USER* CGvGEvent::GetUser(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (this->User[n].Index == aIndex)
		{
			return &this->User[n];
		}
	}
	return 0;
}

GVG_EVENT_GUILD* CGvGEvent::GetGuild(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild == aIndex)
		{
			return &this->Guild[n];
		}
	}
	return 0;
}

bool CGvGEvent::CheckGuildMaster(int index) // OK
{
	if (index <= 0)
	{
		return 0;
	}

	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild == index)
		{
			return 1;
		}
	}
	return 0;
}

void CGvGEvent::CleanUser() // OK
{
	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		this->User[n].Reset();
		this->TotalPlayer = 0;
	}
}

void CGvGEvent::CleanGuild() // OK 
{
	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		this->Guild[n].Reset();
	}
}

void CGvGEvent::ClearUser() // OK
{
	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}

		gObjMoveGate(this->User[n].Index, 17);

		//gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
		gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);

		this->User[n].Reset();

		this->TotalPlayer--;
	}
}

void CGvGEvent::ClearGuild() // OK
{
	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild == -1)
		{
			continue;
		}
		this->Guild[n].Reset();
	}
}

void CGvGEvent::CheckUser() // OK
{
	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}

		if (gObjIsConnected(this->User[n].Index) == 0)
		{
			this->DelUser(this->User[n].Index);
			continue;
		}

		if (gObj[this->User[n].Index].Map != this->EventMap)
		{
			this->DelUser(this->User[n].Index);
			continue;
		}
	}
}

int CGvGEvent::GetUserCount() // OK
{
	int count = 0;

	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			count++;
		}
	}

	return count;
}

int CGvGEvent::GetGuildCount() // OK
{
	int count = 0;

	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild != -1)
		{
			count++;
		}
	}

	return count;
}

bool CGvGEvent::GetUserRespawnLocation(LPOBJ lpObj, int* gate, int* map, int* x, int* y, int* dir, int* level) // OK
{
	if (this->m_Enable == 0)
	{
		return 0;
	}

	if (this->GetState() != GVG_EVENT_STATE_START)
	{
		return 0;
	}

	GVG_EVENT_USER* lpUser = this->GetUser(lpObj->Index);

	if (lpUser == 0)
	{
		return 0;
	}


	if (gGate.GetGate(this->StartGate, gate, map, x, y, dir, level) != 0)
	{
		return 1;
	}
	else
	{
		if (gGate.GetGate(this->WaitingGate, gate, map, x, y, dir, level) != 0)
		{
			return 1;
		}
	}

	return 0;
}

void CGvGEvent::UserDieProc(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (this->m_Enable == 0)
	{
		return;
	}

	if (this->GetState() != GVG_EVENT_STATE_START)
	{
		return;
	}

	GVG_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);

	if (lpUserA == 0)
	{
		return;
	}

	GVG_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

	if (lpUserB == 0)
	{
		return;
	}

	GVG_EVENT_GUILD* lpGuild = this->GetGuild(lpUserB->Guild);

	if (lpGuild == 0)
	{
		return;
	}

	lpGuild->Point++;
	//GUILD_INFO_STRUCT* lpGuildInfo = gGuildClass.SearchGuild_Number(lpUserB->Guild);

	if (this->BagKill > 0)
	{
		gItemBagManager.DropItemByIndexItemBag(this->BagKill, lpTarget);
	}
	

	//gItemBagManager.DropItemBySpecialValue(ITEM_BAG_GVG, lpTarget, lpObj->Map, lpObj->X, lpObj->Y);

	this->NoticeSendToAll(0, gMessage.GlobalText(900), lpGuild->Point, lpTarget->GuildName);

	//GDRankingGVGSaveSend(lpTarget->Index, lpTarget->GuildName, 1, 0); //Update Ranking DB

}

void CGvGEvent::NoticeSendToAll(int type, char* message, ...) // OK
{
	char buff[256];

	va_list arg;
	va_start(arg, message);
	vsprintf_s(buff, message, arg);
	va_end(arg);

	for (int n = 0;n < MAX_GVGEVENT_USER;n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			gNotice.GCNoticeSend(this->User[n].Index, type, 0, 0, 0, 0, 0, buff);
		}
	}
}

void CGvGEvent::CalcRank() // OK
{
	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild < 0)
		{
			continue;
		}

		int rank = MAX_GVGEVENT_GUILD;

		for (int i = 0;i < MAX_GVGEVENT_GUILD;i++)
		{
			if (this->Guild[i].Guild < 0)
			{
				rank--;
				continue;
			}

			if (this->Guild[n].Guild == this->Guild[i].Guild)
			{
				rank--;
				continue;
			}

			if (this->Guild[n].Point > this->Guild[i].Point)
			{
				rank--;
				continue;
			}

			if (this->Guild[n].Point == this->Guild[i].Point && n < i)
			{
				rank--;
				continue;
			}
		}

		this->Guild[n].Rank = rank;
	}

	for (int n = 0;n < MAX_GVGEVENT_GUILD;n++)
	{
		if (this->Guild[n].Guild >= 0)
		{
			this->Guild[n].Rank++;

			if (this->Guild[n].Rank == 1)
			{
				this->Winner = this->Guild[n].Guild;

				GUILD_INFO_STRUCT* lpGuildInfo = gGuildClass.SearchGuild_Number(this->Winner);

				if (lpGuildInfo != NULL)
				{
					this->NoticeSendToAll(0, gMessage.GlobalText(902), lpGuildInfo->Name);

				}
				//GDRankingKingPlayerSaveSend(this->Char[n].Index,this->Char[n].Times);

			}
		}
	}
}

void CGvGEvent::RefundEntryFeeOne(int aIndex, const char* reason)
{
	GVG_EVENT_USER* u = this->GetUser(aIndex);
	if (u == 0) return;
	if (u->Refunded) return; // ĐÃ HOÀN RỒI → THOÁT

	if (u->PaidWC != 0 || u->PaidWP != 0 || u->PaidGP != 0) {
		GDSetCoinSend(aIndex, u->PaidWC, u->PaidWP, u->PaidGP,
			(reason != 0) ? reason : "GvG_Refund");
		u->Refunded = 1;

		gNotice.GCNoticeSend(gObj[aIndex].Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2895));

		gLog.Output(LOG_Coin, "[GvGRefund] %s WC:%d WP:%d GP:%d",
			gObj[aIndex].Name, u->PaidWC, u->PaidWP, u->PaidGP);
	}
}

void CGvGEvent::RefundEntryFeeAll(const char* reason)
{
	int i;
	for (i = 0; i < MAX_GVGEVENT_USER; i++) {
		if (OBJECT_RANGE(this->User[i].Index) != 0) {
			RefundEntryFeeOne(this->User[i].Index, reason);
		}
	}
}


void CGvGEvent::StartGvG()
{
	CTime CurrentTime = CTime::GetTickCount();

	int hour = (int)CurrentTime.GetHour();
	int minute = (int)CurrentTime.GetMinute() + 2;

	if (minute >= 60)
	{
		hour++;
		minute = minute - 60;
	}

	GVG_TIME info;

	info.Year = (int)CurrentTime.GetYear();

	info.Month = (int)CurrentTime.GetMonth();

	info.Day = (int)CurrentTime.GetDay();

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_GVGStartTime.push_back(info);

	LogAdd(LOG_EVENT, "[Set GVG Start] At %02d:%02d:00", hour, minute);

	this->Init();

	this->EnterEnabled = 1;
}
#endif
