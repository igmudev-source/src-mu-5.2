#include "stdafx.h"
#if GPK
#include "IGMU_GreatPK.h"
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
#include "ItemBagManager.h"
#include "Protect.h"
#include "Monster.h"

CGreatPK gGreatPK;

CGreatPK::CGreatPK()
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
	for (int n = 0; n < 3; n++)
	{ 
	this->Coin1[n] = 0;
	this->Coin2[n] = 0;
	this->Coin3[n] = 0;
	this->Bag[n] = 0;
	}

	this->CleanUser();

}

CGreatPK::~CGreatPK()
{
	
}

void CGreatPK::Init()
{
	if(this->m_GPKEnable == 0)
	{
		this->SetState(GREATPK_STATE_BLANK);
	}
	else
	{
		this->SetState(GREATPK_STATE_EMPTY);
	}
}
void CGreatPK::ClearConfigCache()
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

	for (int n = 0; n < 3; n++)
	{ 
	this->Coin1[n] = 0;
	this->Coin2[n] = 0;
	this->Coin3[n] = 0;
	this->Bag[n] = 0;
	}

	this->CleanUser();

	//===Mess Clear
	this->m_MessageInfoBP.clear();
	this->m_GPKStartTime.clear();
	this->m_GPKEnable = 0;
	this->m_GPKNPC = 0;
	this->m_GPKNPCMap = 0;
	this->m_GPKNPCX = 0;
	this->m_GPKNPCY = 0;
	this->m_GPKNPCDir = 0;
	this->BonusKill[0] = 0;
	this->BonusKill[1] = 0;
	this->BonusKill[2] = 0;
	this->ItemBag = 0;
	for (int stt = 0; stt < 10; stt++)
	{
		this->mIndexRank[stt] = -1;
	}
}
void CGreatPK::Clear()
{
	
	this->TotalPlayer = 0;

	this->CleanUser();
}

void CGreatPK::SetNPC()
{
	if (this->m_GPKEnable)
	{

		int index = gObjAddMonster(this->m_GPKNPCMap);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->m_GPKNPCX;
		int py = this->m_GPKNPCY;

		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = this->m_GPKNPCDir;
		lpObj->Map = this->m_GPKNPCMap;

		if (gObjSetMonster(index, this->m_GPKNPC) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC GREATPK");
	}
}
void CGreatPK::Load(char* FilePath)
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
	pugi::xml_node oGreatPK = file.child("GreatPK");
	//--
	//==== Load Time
	pugi::xml_node eGreatPKTime = oGreatPK.child("EventTime");
	for (pugi::xml_node rGreatPKTime = eGreatPKTime.child("Time"); rGreatPKTime; rGreatPKTime = rGreatPKTime.next_sibling()) 
	{
		GPK_TIME info;
		info.Year = rGreatPKTime.attribute("Year").as_int();
		info.Month = rGreatPKTime.attribute("Month").as_int();
		info.Day = rGreatPKTime.attribute("Day").as_int();
		info.DayOfWeek = rGreatPKTime.attribute("DayOfWeek").as_int();
		info.Hour = rGreatPKTime.attribute("Hour").as_int();
		info.Minute = rGreatPKTime.attribute("Minute").as_int();
		info.Second = rGreatPKTime.attribute("Second").as_int();
		this->m_GPKStartTime.push_back(info);
	}
	//-Config
	pugi::xml_node eEvenNPC = oGreatPK.child("EvenNPC");
	this->m_GPKEnable = eEvenNPC.attribute("EnabledEvent").as_int();
	this->m_GPKNPC = eEvenNPC.attribute("NPCClass").as_int();
	this->m_GPKNPCMap = eEvenNPC.attribute("NPCMap").as_int();
	this->m_GPKNPCX = eEvenNPC.attribute("NPCX").as_int();
	this->m_GPKNPCY = eEvenNPC.attribute("NPCY").as_int();
	this->m_GPKNPCDir = eEvenNPC.attribute("NPCDir").as_int();

	//-Config Time
	pugi::xml_node eEventStage = oGreatPK.child("EventStage");
	this->m_WarningTime = eEventStage.attribute("WarningTime").as_int();
	this->m_StandTime = eEventStage.attribute("StandTime").as_int();
	this->m_EventTime = eEventStage.attribute("EventTime").as_int();
	this->m_CloseTime = eEventStage.attribute("CloseTime").as_int();

	//-Config All
	pugi::xml_node eEvenConfigAll = oGreatPK.child("EventConfig");
	this->EventMap = eEvenConfigAll.attribute("EventMap").as_int();
	this->WaitingGate = eEvenConfigAll.attribute("WaitingGate").as_int();
	this->EventGate = eEvenConfigAll.attribute("EventGate").as_int();
	this->SetSkin = eEvenConfigAll.attribute("SetSkin").as_int();
	this->m_GPKMinUsers = eEvenConfigAll.attribute("MinUser").as_int();
	this->m_GPKMaxUsers = eEvenConfigAll.attribute("MaxUser").as_int();
	this->m_GPKAFK = eEvenConfigAll.attribute("EnabledAFK").as_int();
	this->m_GPKAFKTime = eEvenConfigAll.attribute("AFKTime").as_int();
	if (this->m_GPKMaxUsers > MAX_GPK_USER) { this->m_GPKMaxUsers = MAX_GPK_USER; }

	//-Config Yeu Cau
	pugi::xml_node eEventYeuCau = oGreatPK.child("EventYeuCau");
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
	pugi::xml_node eEventRewardKill = oGreatPK.child("EventRewardKill");
	this->BonusKill[0] = eEventRewardKill.attribute("WC").as_int();
	this->BonusKill[1] = eEventRewardKill.attribute("WP").as_int();
	this->BonusKill[2] = eEventRewardKill.attribute("GP").as_int();
	this->ItemBag = eEventRewardKill.attribute("ItemBag").as_int();
	//-Config Phan Thuong top 1
	pugi::xml_node eEventRewardTeam = oGreatPK.child("Top1");
	this->Coin1[0] = eEventRewardTeam.attribute("WC").as_int();
	this->Coin2[0] = eEventRewardTeam.attribute("WP").as_int();
	this->Coin3[0] = eEventRewardTeam.attribute("GP").as_int();
	this->Bag[0] = eEventRewardTeam.attribute("ItemBag").as_int();
	//============

	//-Config Phan Thuong top 2
	pugi::xml_node eEventRewardTeam1 = oGreatPK.child("Top2");
	this->Coin1[1] = eEventRewardTeam1.attribute("WC").as_int();
	this->Coin2[1] = eEventRewardTeam1.attribute("WP").as_int();
	this->Coin3[1] = eEventRewardTeam1.attribute("GP").as_int();
	this->Bag[1] = eEventRewardTeam1.attribute("ItemBag").as_int();
	//============

	//-Config Phan Thuong top 3
	pugi::xml_node eEventRewardTeam2 = oGreatPK.child("Top3");
	this->Coin1[2] = eEventRewardTeam2.attribute("WC").as_int();
	this->Coin2[2] = eEventRewardTeam2.attribute("WP").as_int();
	this->Coin3[2] = eEventRewardTeam2.attribute("GP").as_int();
	this->Bag[2] = eEventRewardTeam2.attribute("ItemBag").as_int();
	//============


	pugi::xml_node Message = oGreatPK.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_GREATPK info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_GREATPK>(info.Index, info));
	}

	this->Init();
	
	LogAdd(LOG_BLUE, "[EventGreatPK] On: %d UserMinMax (%d/%d), MapEvent %d Time %d", this->m_GPKEnable, this->m_GPKMinUsers, this->m_GPKMaxUsers, this->EventMap, this->m_GPKStartTime.size());
}


char* CGreatPK::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_GREATPK>::iterator it = this->m_MessageInfoBP.find(index);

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

void CGreatPK::MainProc()
{
	if (!this->m_GPKEnable)
	{
		return;
	}

	if((GetTickCount()-this->m_TickCount) >= 1000)
	{
		this->m_TickCount = GetTickCount();

		this->m_RemainTime = (int)difftime(this->TargetTime,time(0));

		// Chỉ kiểm tra AFK khi sự kiện đã bắt đầu
		if (this->m_GPKAFK && this->m_State == GREATPK_STATE_START)
		{
			this->CheckAFKUsers();
		}

		if (this->m_GPKEnable == 0)
		{
			if (gEventName.GlobalRemainTime(GREATPK) != -1)
			{
				gEventName.GlobalRemainTime(GREATPK, -1);
			}
		}
		else
		{
			if (this->m_State == GREATPK_STATE_EMPTY)
			{
				gEventName.GlobalRemainTime(GREATPK, this->m_RemainTime);
			}
			else
			{
				if (gEventName.GlobalRemainTime(GREATPK) != 0)
				{
					gEventName.GlobalRemainTime(GREATPK, 0);
				}
			}
		}

		if (this->m_State >= GREATPK_STATE_EMPTY)
		{
			this->SendTimeEventAll(this->m_RemainTime, this->m_State);
		}


		switch(this->m_State)
		{
			case GREATPK_STATE_BLANK:
				this->ProcState_BLANK();
				break;
			case GREATPK_STATE_EMPTY:
				this->ProcState_EMPTY();
				break;
			case GREATPK_STATE_STAND:
				this->ProcState_STAND();
				break;
			case GREATPK_STATE_START:
				this->ProcState_START();
				break;
			case GREATPK_STATE_CLEAN:
				this->ProcState_CLEAN();
				break;
		}
	}
}

void CGreatPK::ProcState_BLANK() // OK
{

}

void CGreatPK::ProcState_EMPTY() // OK
{
	if(this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime*60))
	{
		this->CheckUser();

		this->EnterEnabled = 1;

		if((this->AlarmMinSave=(((this->m_RemainTime%60)==0)?((this->m_RemainTime/60)-1):(this->m_RemainTime/60))) != this->AlarmMinLeft)
		{
			this->AlarmMinLeft = this->AlarmMinSave;
			//LogAdd(LOG_RED, "SEND98");
			gNotice.GCNoticeSendToAll(0,0,0,0,0,0,this->GetMessage(0),(this->AlarmMinLeft+1));
			
			DWORD PVMColor = 0xFFFFFFFF;
			gNotice.GCNoticeSendToAll(eMessageBoss, 0, 0, (this->AlarmMinLeft + 1), PVMColor, 50 + 1, gMessage.GlobalText(3019)); //
		}
	}

	if(this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0, this->GetMessage(2));
		this->NoticeSendToAll(1, this->GetMessage(3),this->m_StandTime);
		this->SetState(GREATPK_STATE_STAND);
	}
}

void CGreatPK::ProcState_STAND() // OK
{
	this->CheckUser();

	if(this->m_RemainTime <= 0)
	{
		if (this->TotalPlayer >= this->m_GPKMinUsers)
		{

			for(int n=0;n<MAX_GPK_USER;n++)
			{
					gObjMoveGate(this->User[n].Index, this->EventGate);
					int skins[] = { 404, 405 };
					int sel = skins[GetLargeRand() % 2];
					if (this->SetSkin == 1)
					{
						gObj[this->User[n].Index].Change = sel;
					}

					gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
					gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);

			}
			this->NoticeSendToAll(0, this->GetMessage(4));
			this->SetState(GREATPK_STATE_START);
		}
		else
		{
			this->NoticeSendToAll(0, this->GetMessage(1));
			this->SetState(GREATPK_STATE_EMPTY);
		}
	}
}

void CGreatPK::ProcState_START() // OK
{
	this->CheckUser();

	if(this->GetUserCount() == 0)
	{
		this->SetState(GREATPK_STATE_EMPTY);
		return;
	}

	if(this->GetUserCount() == 1)
	{
		this->SetState(GREATPK_STATE_CLEAN);
		return;
	}

	if(this->m_RemainTime <= 0)
	{
		this->NoticeSendToAll(0, this->GetMessage(5));
		this->SetState(GREATPK_STATE_CLEAN);
	}
}

void CGreatPK::ProcState_CLEAN() // OK
{
	this->CheckUser();

	if(this->m_RemainTime <= 0)
	{
		this->SetState(GREATPK_STATE_EMPTY);
	}
}

void CGreatPK::SetState(int state) // OK
{
	switch((this->m_State=state))
	{
		case GREATPK_STATE_BLANK:
			this->SetState_BLANK();
			break;
		case GREATPK_STATE_EMPTY:
			this->SetState_EMPTY();
			break;
		case GREATPK_STATE_STAND:
			this->SetState_STAND();
			break;
		case GREATPK_STATE_START:
			this->SetState_START();
			break;
		case GREATPK_STATE_CLEAN:
			this->SetState_CLEAN();
			break;
	}
}

void CGreatPK::SetState_BLANK() // OK
{

}

void CGreatPK::SetState_EMPTY() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->ClearUser();

	this->CheckSync();
}

void CGreatPK::SetState_STAND() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->m_RemainTime = this->m_StandTime*60;

	this->TargetTime = (int)(time(0)+this->m_RemainTime);
}

void CGreatPK::SetState_START() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;

	this->m_RemainTime = this->m_EventTime*60;

	this->SendTimeEventAll(this->m_RemainTime, this->m_State);

	this->TargetTime = (int)(time(0)+this->m_RemainTime);
}

void CGreatPK::SendTimeEventAll(int time, int State)
{
	
	for (int n = 0; n < MAX_GPK_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			PMSG_GPK_CUSTOM pMsg;
			pMsg.h.set(0xFB, 0x66, sizeof(pMsg));
			pMsg.Map = this->EventMap;
			pMsg.TimeCount = (DWORD)this->m_RemainTime;
			pMsg.State = State;
			pMsg.Giet = this->User[n].Kills;
			pMsg.Chet = this->User[n].Deaths;
			DataSend(this->User[n].Index, (LPBYTE)& pMsg, pMsg.h.size);
		}

	}
}


void CGreatPK::SetState_CLEAN() // OK
{
	this->EnterEnabled = 0;
	this->AlarmMinSave = -1;
	this->AlarmMinLeft = -1;
	this->m_RemainTime = this->m_CloseTime*60;
	this->TargetTime = (int)(time(0)+this->m_RemainTime);

	if (this->m_State != GREATPK_STATE_EMPTY)
	{
		this->CalcUserRank();

		for (int n = 0; n < MAX_GPK_USER; n++)
		{
			if (OBJECT_RANGE(this->User[n].Index) != 0)
			{
				gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
				gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);

				int Top = User[n].Rank;

				LPOBJ lpObj = &gObj[this->User[n].Index];

				switch (Top)
				{
				case 1: //Trao Thuong Top 1
				{
					if (this->Coin1[0] > 0 || this->Coin2[0] > 0 || this->Coin3[0] > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1[0], this->Coin2[0], this->Coin3[0], "GreatPK Top 1");
						//gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (this->Bag[0] != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->Bag[0], lpObj); //Gui Item cho NV
					}
					gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(10), gObj[User[n].Index].Name, this->User[n].Rank);
				}
				break;
				case 2: //Trao Thuong Top 2
				{
					if (this->Coin1[1] > 0 || this->Coin2[1] > 0 || this->Coin3[1] > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1[1], this->Coin2[1], this->Coin3[1], "GreatPK Top 2");
						//gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (this->Bag[1] != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->Bag[1], lpObj); //Gui Item cho NV
					}
					gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(10), gObj[User[n].Index].Name, this->User[n].Rank);
				}
				break;
				case 3: //Trao Thuong Top 3
				{
					if (this->Coin1[2] > 0 || this->Coin2[2] > 0 || this->Coin3[2] > 0)
					{
						GDSetCoinSend(lpObj->Index, this->Coin1[2], this->Coin2[2], this->Coin3[2], "GreatPK Top 3");
						//gCashShop.CGCashShopPointRecv(lpObj->Index);
					}
					if (this->Bag[2] != -1)
					{
						gItemBagManager.DropItemByIndexItemBag(this->Bag[2], lpObj); //Gui Item cho NV
					}
					gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessage(10), gObj[User[n].Index].Name, this->User[n].Rank);
				}
				break;
				}
			}

		}
	}

}

void CGreatPK::CheckSync() // OK
{
	if(this->m_GPKStartTime.empty() != 0)
	{
		this->SetState(GREATPK_STATE_BLANK);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for(std::vector<GPK_TIME>::iterator it=this->m_GPKStartTime.begin();it != this->m_GPKStartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year,it->Month,it->Day,it->Hour,it->Minute,it->Second,it->DayOfWeek);
	}

	if(ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(GREATPK_STATE_BLANK);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(),time(0));

	this->TargetTime = (int)ScheduleTime.GetTime();
}

int CGreatPK::GetState() // OK
{
	return this->m_State;
}

bool CGreatPK::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	

	if (!this->m_GPKEnable) return false;

	/*if (gProtect.HonChien == 0)
	{
		LogAdd(LOG_RED, "Tính năng order Vui Lòng Bát Môn Độn Giáp Để Mở Khóa ");
		return false;
	}*/
	if (lpNpc->Class == this->m_GPKNPC &&
		lpNpc->Map == this->m_GPKNPCMap &&
		lpNpc->X == this->m_GPKNPCX &&
		lpNpc->Y == this->m_GPKNPCY)
	{
		XULY_CGPACKET1 pMsg;
		pMsg.header.set(0xFB, 0x65, sizeof(pMsg));
		pMsg.ThaoTac = 1;
		DataSend(lpObj->Index, (BYTE*)& pMsg, pMsg.header.size);
		//this->AddUser(lpObj->Index);

		return 1;
	}

	return false;
}

void CGreatPK::CGOpenWindowNPC(XULY_CGPACKET1* aRecv, int aIndex)
{
	//LogAdd(LOG_RED, "DEBUG CGOpenWindowNPC");
	if (!this->m_GPKEnable)
	{
		return;
	}
	/*if (gProtect.HonChien == 0)
	{
		LogAdd(LOG_RED, "Tính năng order Vui Lòng Bát Môn Độn Giáp Để Mở Khóa ");
		return ;
	}*/

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if ((GetTickCount() - lpObj->ClickClientSend) < 2000)
	{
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
bool CGreatPK::CheckEnterEnabled(LPOBJ lpObj)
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

	if (this->GetUserCount() >= this->m_GPKMaxUsers)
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
	gObjViewportListProtocolCreate(lpObj);
	gObjectManager.CharacterUpdateMapEffect(lpObj);

	return this->AddUser(lpObj->Index);
}

bool CGreatPK::CheckReqItems(LPOBJ lpObj)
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

	if (lpObj->Coin1 >= this->ReqWC)
	{
		GDSetCoinSend(lpObj->Index, -this->ReqWC, 0, 0, "TruCoinGreatPK");
	}
	if (lpObj->Coin2 >= this->ReqWP)
	{
		GDSetCoinSend(lpObj->Index, 0, -this->ReqWP, 0, "TruCoinGreatPK");
	}
	if (lpObj->Coin3 >= this->ReqGP)
	{
		GDSetCoinSend(lpObj->Index, 0, 0, -this->ReqGP, "TruCoinGreatPK");
	}

	//if (this->ReqWC > 0 || this->ReqWP > 0 || this->ReqGP > 0)
	//{
	//	GDSetCoinSend(lpObj->Index, -(this->ReqWC), -(this->ReqWP), -(this->ReqGP), 0, "TruCoinGreatPK");
	//	//gCashShop.CGCashShopPointRecv(lpObj->Index);
	//}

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

int CGreatPK::GetEnterEnabled() // OK
{
	return this->EnterEnabled;
}

int CGreatPK::GetEnteredUserCount() // OK
{
	return this->GetUserCount();
}

bool CGreatPK::CheckEnteredUser(int aIndex) // OK
{
	return ((this->GetUser(aIndex)==0)?0:1);
}

bool CGreatPK::CheckPlayerTarget(LPOBJ lpObj) // OK
{
		if(this->GetState() == GREATPK_STATE_START)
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

bool CGreatPK::CheckPlayerJoined(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	if(this->GetState() != GREATPK_STATE_BLANK)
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



bool CGreatPK::AddUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	if(this->GetUser(aIndex) != 0)
	{
		return 0;
	}

	for(int n=0;n < MAX_GPK_USER;n++)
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

bool CGreatPK::DelUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	GPK_EVENT_USER* lpUser = this->GetUser(aIndex);

	if(lpUser == 0)
	{
		return 0;
	}

	lpUser->Reset();
	this->TotalPlayer--;
	return 1;
}

GPK_EVENT_USER* CGreatPK::GetUser(int aIndex) // OK
{
	if(OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}

	for(int n=0;n < MAX_GPK_USER;n++)
	{
		if(this->User[n].Index == aIndex)
		{
			return &this->User[n];
		}
	}
	return 0;
}

void CGreatPK::CleanUser() // OK
{
	for(int n=0;n < MAX_GPK_USER;n++)
	{
		this->User[n].Reset();
		this->TotalPlayer = 0;
	}
}

void CGreatPK::ClearUser() // OK
{
	for(int n=0;n < MAX_GPK_USER;n++)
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

		gObjViewportListProtocolCreate(&gObj[this->User[n].Index]);
		gObjectManager.CharacterUpdateMapEffect(&gObj[this->User[n].Index]);

		this->User[n].Reset();

		this->TotalPlayer--;
	}
}

void CGreatPK::CheckUser() // OK
{
	for(int n=0;n < MAX_GPK_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}

		if(gObjIsConnected(this->User[n].Index) == 0)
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

int CGreatPK::GetUserCount() // OK
{
	int count = 0;

	for(int n=0;n < MAX_GPK_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) != 0)
		{
			count++;
		}
	}

	return count;
}

bool CGreatPK::GetUserRespawnLocation(LPOBJ lpObj,int* gate,int* map,int* x,int* y,int* dir,int* level) // OK
{
	if(this->m_GPKEnable == 0)
	{
		return 0;
	}

	if(this->GetState() != GREATPK_STATE_START)
	{
		return 0;
	}

	GPK_EVENT_USER* lpUser = this->GetUser(lpObj->Index);

	if(lpUser == 0)
	{
		return 0;
	}

	
	/*if(gGate.GetGate(this->EventGate,gate,map,x,y,dir,level) != 0)
	{
		return 1;
	}*/

	if (gGate.GetGate(this->EventGate, gate, map, x, y, dir, level) != 0)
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

int CGreatPK::ReturnMaxReset()
{
	int MaxRes = 0;
	int Index = 0;
	int UserIndex = 0;

	for(int n=0;n < MAX_GPK_USER;n++)
	{
		LPOBJ lpObj = &gObj[this->User[n].Index];
		if(OBJECT_RANGE(lpObj->Index) == 0)
		{
			continue;
		}

		if (!this->User[n].Available)
		{
			continue;
		}

		if(lpObj->Reset >= MaxRes)
		{
			MaxRes = lpObj->Reset;
			Index = lpObj->Index;
			UserIndex = n;
		}
	}
	this->User[UserIndex].Available = 0;
	return Index;
}

void CGreatPK::UserDieProc(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	if(this->GetState() != GREATPK_STATE_START)
	{
		return;
	}

	GPK_EVENT_USER* lpUserA = this->GetUser(lpObj->Index);

	if(lpUserA == 0)
	{
		return;
	}

	GPK_EVENT_USER* lpUserB = this->GetUser(lpTarget->Index);

	if(lpUserB == 0)
	{
		return;
	}

	lpUserA->Deaths++;
	lpUserB->Kills++;
	//=== Cong Coin Kill
	if (this->BonusKill[0] > 0 || this->BonusKill[1] > 0 || this->BonusKill[2] > 0)
	{
		GDSetCoinSend(lpUserB->Index, this->BonusKill[0], this->BonusKill[1], this->BonusKill[2], "GreatPKCoinKill");
		//gCashShop.CGCashShopPointRecv(lpObj->Index);
	}

	if (this->ItemBag != -1)
	{
		gItemBagManager.DropItemByIndexItemBag(this->ItemBag, lpTarget); //Gui Item cho NV
	}

	//== Tinh Toan Rank
	this->CalcUserRank();
	this->SendBXHVeClient();
	
}

void CGreatPK::NoticeSendToAll(int type,char* message,...) // OK
{
	char buff[256];

	va_list arg;
	va_start(arg,message);
	vsprintf_s(buff,message,arg);
	va_end(arg);

	for(int n=0;n < MAX_GPK_USER;n++)
	{
		if(OBJECT_RANGE(this->User[n].Index) != 0)
		{
			gNotice.GCNoticeSend(this->User[n].Index,type,0,0,0,0,0,buff);
		}
	}
}

void CGreatPK::StartTM()
{
	time_t theTime = time(NULL);
	struct tm *aTime = localtime(&theTime);

	//int day = aTime->tm_mday;
	//int month = aTime->tm_mon + 1;
	//int year = aTime->tm_year + 1900;

	int hour	= aTime->tm_hour;
	int minute	= aTime->tm_min+2;


	if (minute >= 60)
	{
		hour++;
		minute = minute-60; 
	}

	GPK_TIME info;

	info.Year = -1;

	info.Month = -1;

	info.Day = -1;

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_GPKStartTime.push_back(info);

	LogAdd(LOG_EVENT,"[Set GreatPK] At %2d:%2d:00",hour,minute);

	this->Init();
}

void CGreatPK::CalcUserRank() // OK
{
	for (int stt = 0; stt < 10; stt++)
	{
		this->mIndexRank[stt] = -1;
	}
	for (int n = 0; n < MAX_GPK_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) == 0)
		{
			continue;
		}

		int rank = MAX_GPK_USER;

		for (int i = 0; i < MAX_GPK_USER; i++)
		{
			if (OBJECT_RANGE(this->User[i].Index) == 0)
			{
				rank--;
				continue;
			}

			if (this->User[n].Index == this->User[i].Index)
			{
				rank--;
				continue;
			}

			if (this->User[n].Kills > this->User[i].Kills)
			{
				rank--;
				continue;
			}

			if (this->User[n].Kills == this->User[i].Kills && n < i)
			{
				rank--;
				continue;
			}
		}

		this->User[n].Rank = (rank + 1);
		if (this->User[n].Rank >= 1 && this->User[n].Rank <= 10)
		{
			int Stt = this->User[n].Rank - 1;
			this->mIndexRank[Stt] = n;
			//LogAdd(LOG_RED, "GETRANK %d ~ %d", this->mIndexRank[Stt], n);
		}
	}
}

void CGreatPK::SendBXHVeClient()
{

	BYTE send[4096];

	PMSG_COUNTLIST_GPK pMsg;

	pMsg.header.set(0xFB, 0x67, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	pMsg.OpenBXHWindow = 0;

	GPK_BXH info;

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
			info.Team = this->User[this->mIndexRank[n]].Deaths;
			pMsg.Count++;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}

	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	for (int n = 0; n < MAX_GPK_USER; n++)
	{
		if (OBJECT_RANGE(this->User[n].Index) != 0)
		{
			DataSend(this->User[n].Index, send, size);
		}
	}
}
void CGreatPK::CheckAFKUsers()
{
	// Chỉ kiểm tra nếu sự kiện đang diễn ra
	if (this->m_State != GREATPK_STATE_START)
	{
		return;
	}

	for (int i = 0; i < MAX_GPK_USER; i++)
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
		if (GetTickCount() - AfkUser[i].LastMoveTime >= this->m_GPKAFKTime * 1000)
		{
			AfkUser[i].WarningCount++;

			if (AfkUser[i].WarningCount >= 3)
			{
				// Nếu nhận cảnh báo 3 lần, di chuyển về Lorencia
				LogAdd(LOG_RED, "[LoanChien][%s] [%s] AFK qua lau dua ve Lorencia!", lpObj->Account, lpObj->Name);
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2881));
				this->DelUser(this->User[i].Index);
				gObjMoveGate(lpObj->Index, 17);
				AfkUser[i].WarningCount = 0; // Đặt lại bộ đếm
			}
			else
			{
				// Gửi cảnh báo nếu chưa đủ 3 lần
				LogAdd(LOG_RED, "[LoanChien] [%s] [%s] dang AFK, di chuyen de tranh bi truc xuat (%d/3)", lpObj->Account, lpObj->Name, AfkUser[i].WarningCount);
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2882), AfkUser[i].WarningCount);
			}

			AfkUser[i].LastMoveTime = GetTickCount();
		}
	}
}

#endif