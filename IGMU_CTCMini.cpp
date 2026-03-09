#include "stdafx.h"
#if (CongThanhMini)
#include "IGMU_CTCMini.h"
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
#include "ObjectManager.h"
#include "CustomGHRS.h"
#include "User.h"

CCTCmini gCTCMini;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCTCmini::CCTCmini() // OK
{

	this->m_State = CTC_STATE_BLANK;
	this->m_RemainTime = 0;
	this->m_TargetTime = 0;
	this->m_TickCount = (GetTickCount() > 0) ? GetTickCount() : 1;
	this->MinutesLeft = -1;

	this->m_RemainTimeWinner = 0;

	this->WinnerNumber	= -1;
	this->WinnerTime	= 0;
	ZeroMemory(this->WinnerName,sizeof(this->WinnerName));
	ZeroMemory(this->WinnerNameOLD,sizeof(this->WinnerNameOLD));

	for(int n=0; n < 3; n++) 
	{
		IndexCong[n] = -1;
		IndexTru[n]  = -1;
		CongDaPha[n] = 0;
	}



	ZeroMemory(&this->b_PhaTru,sizeof(this->b_PhaTru));
	ZeroMemory(&this->b_PhaCong,sizeof(this->b_PhaCong));
	ZeroMemory(&this->b_GuildWin,sizeof(this->b_GuildWin));
	ZeroMemory(&this->GateMove,sizeof(this->GateMove));
	this->m_CTCMinitartTime.clear();
	this->Class = -1;
	this->Map = 0;
	this->X = 0;
	this->Y = 0;
	this->GuildMinPlayer = 0;
	

	this->Clear();
}


void CCTCmini::Clear()
{
	for(int n=0;n < MAX_CTC_GUILD;n++)
	{
			this->Guild[n].Reset();
	}

	for(int n=0;n < MAX_CTC_CHAR;n++)
	{
			this->Char[n].Reset();
	}

	this->m_RemainTimeWinner = 0;

	this->WinnerNumber	= -1;


	//SetEntranceZone(); //Set dia hinh
	for(int n=0; n < 3; n++) 
	{
		//gObjDel(IndexCong[n]);
		IndexCong[n] = -1;
		//gObjDel(IndexTru[n]);
		IndexTru[n]  = -1;
		CongDaPha[n] = 0;

	}
	this->m_Active = 0;

}
CCTCmini::~CCTCmini() // OK
{

}

void CCTCmini::Init() // OK
{   
	if(this->m_Enabled == 0)
	{
		this->SetState(CTC_STATE_BLANK);
	}
	else
	{
		this->SetState(CTC_STATE_EMPTY);
	}
}
void CCTCmini::Load(char* path) // OK
{
	this->m_CTCMinitartTime.clear();
	ZeroMemory(this->WinnerNameOLD,sizeof(this->WinnerNameOLD));
	this->Clear();

	this->m_Enabled = 0;
	this->m_EventTime = 0;
	this->m_WarningTime = 0;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);
    if(res.status != pugi::status_ok){
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}

	//--
	pugi::xml_node oCTCMini = file.child("CTCMini");
	//--
	pugi::xml_node eCTCMini = oCTCMini.child("EventTime");
	for (pugi::xml_node rCTCMini = eCTCMini.child("Time"); rCTCMini; rCTCMini = rCTCMini.next_sibling()){
	    CTC_START_TIME info;
	    info.Year = rCTCMini.attribute("Year").as_int();
	    info.Month = rCTCMini.attribute("Month").as_int();
	    info.Day = rCTCMini.attribute("Day").as_int();
	    info.DayOfWeek = rCTCMini.attribute("DayOfWeek").as_int();
	    info.Hour = rCTCMini.attribute("Hour").as_int();
	    info.Minute = rCTCMini.attribute("Minute").as_int();
	    info.Second = rCTCMini.attribute("Second").as_int();
	    this->m_CTCMinitartTime.push_back(info);
	}
	//--
	pugi::xml_node eNPCTalk = oCTCMini.child("NPCTalk");
	for (pugi::xml_node rNPCTalk= eNPCTalk.child("NPC"); rNPCTalk; rNPCTalk = rNPCTalk.next_sibling()){
	    this->Class = rNPCTalk.attribute("Class").as_int();
		this->Map = rNPCTalk.attribute("Map").as_int();
		this->X = rNPCTalk.attribute("X").as_int();
		this->Y = rNPCTalk.attribute("Y").as_int();
		this->Dir = rNPCTalk.attribute("Dir").as_int();
	}
	//--
	pugi::xml_node eCauHinhTime = oCTCMini.child("CauHinhTime");
	for (pugi::xml_node rCTCConfig = eCauHinhTime.child("Config"); rCTCConfig; rCTCConfig = rCTCConfig.next_sibling())
	{
		this->m_Enabled = rCTCConfig.attribute("Enabled").as_int(0); // Giá trị mặc định = 0
		this->m_WarningTime = rCTCConfig.attribute("TimeChuanBi").as_int(5);
		this->m_EventTime = rCTCConfig.attribute("TimeSuKien").as_int(15);

		this->WinnerTime = rCTCConfig.attribute("SoTruCanChiem").as_int();
		this->GuildMinPlayer = rCTCConfig.attribute("GuildMinPlayer").as_int();
	//	LogAdd(LOG_EVENT,"Debug  m_Enabled %d m_WarningTime %d m_EventTime %d WinnerTime %d", this->m_Enabled,this->m_WarningTime,this->m_EventTime,this->WinnerTime);
	}
	//====
	//-Config Yeu Cau
	pugi::xml_node eEventYeuCau = oCTCMini.child("EventYeuCau");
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
	this->MaxGHLV= eEventYeuCau.attribute("MaxGHLV").as_int();


	pugi::xml_node eCauHinhGate = oCTCMini.child("CauHinhGate");
	for (pugi::xml_node rGateConfig = eCauHinhGate.child("Config"); rGateConfig; rGateConfig = rGateConfig.next_sibling())
	{
	    this->GateMove[0] = rGateConfig.attribute("Gate1").as_int();
		this->GateMove[1] = rGateConfig.attribute("Gate2").as_int();
		this->GateMove[2] = rGateConfig.attribute("Gate3").as_int();
		this->GateMove[3] = rGateConfig.attribute("Gate4").as_int();
		this->GateMove[4] = rGateConfig.attribute("Gate5").as_int();
		//LogAdd(LOG_EVENT,"Debug  Gate1 %d, Gate2 %d, Gate3 %d, Gate4 %d, Gate5 %d,",this->GateMove[0],this->GateMove[1],this->GateMove[2],this->GateMove[3],this->GateMove[4]);
	}
	//--
	pugi::xml_node ePhaCong = oCTCMini.child("PhaCong");
	for (pugi::xml_node rPhaCong = ePhaCong.child("Config"); rPhaCong; rPhaCong = rPhaCong.next_sibling()){
	   
	    b_PhaCong.WCoin = rPhaCong.attribute("WCoin").as_int();
		b_PhaCong.WCoinP = rPhaCong.attribute("WCoinP").as_int();
		b_PhaCong.GobinP = rPhaCong.attribute("GobinP").as_int();
		b_PhaCong.Ruud = rPhaCong.attribute("Ruud").as_int();
		b_PhaCong.IndexBonus = rPhaCong.attribute("BonusAllGuild").as_int();
		//LogAdd(LOG_EVENT,"Debug  b_PhaCong.WCoin %d, b_PhaCong.WCoinP %d, b_PhaCong.GobinP %d, b_PhaCong.Ruud %d, b_PhaCong.IndexBonus %d,",b_PhaCong.WCoin, b_PhaCong.WCoinP, b_PhaCong.GobinP,b_PhaCong.Ruud,b_PhaCong.IndexBonus);

	}
	//===
	pugi::xml_node ePhaTru = oCTCMini.child("PhaTru");
	for (pugi::xml_node rPhaTru = ePhaTru.child("Config"); rPhaTru; rPhaTru = rPhaTru.next_sibling()){
	   
	    b_PhaTru.WCoin = rPhaTru.attribute("WCoin").as_int();
		b_PhaTru.WCoinP = rPhaTru.attribute("WCoinP").as_int();
		b_PhaTru.GobinP = rPhaTru.attribute("GobinP").as_int();
		b_PhaTru.Ruud = rPhaTru.attribute("Ruud").as_int();
		b_PhaTru.IndexBonus = rPhaTru.attribute("BonusAllGuild").as_int();
	}
	//===
	pugi::xml_node eGuidWin = oCTCMini.child("GuidWin");
	for (pugi::xml_node rGuildWin = eGuidWin.child("Config"); rGuildWin; rGuildWin = rGuildWin.next_sibling()){
	   
	    b_GuildWin.WCoin = rGuildWin.attribute("WCoin").as_int();
		b_GuildWin.WCoinP = rGuildWin.attribute("WCoinP").as_int();
	    b_GuildWin.GobinP = rGuildWin.attribute("GobinP").as_int();
		b_GuildWin.Ruud = rGuildWin.attribute("Ruud").as_int();
		b_GuildWin.IndexBonus = rGuildWin.attribute("IndexItemBag").as_int();
	}
	//==============================
	GetPrivateProfileString("GuildWinOLD","GuildName","",this->WinnerNameOLD,sizeof(this->WinnerNameOLD),"..\\Data\\Event\\CTCMini\\GuildWin.ini");

	LogAdd(LOG_EVENT,"Debug  GuildWinOLD %s",this->WinnerNameOLD);
}

void CCTCmini::MainProc() // OK
{
	DWORD elapsed = GetTickCount()-this->m_TickCount;

	int aIndexGMT = 0;  // === aIndexGMT  = Guild Master = chu gui

	if(elapsed < 1000)
	{
		return;
	}

	this->m_TickCount = GetTickCount();

	this->m_RemainTime = (int)difftime(this->m_TargetTime,time(0));


	if (this->m_Enabled == 0)
	{
		if (gEventName.GlobalRemainTime(CTCMINI) != -1)
		{
			gEventName.GlobalRemainTime(CTCMINI, -1);
		}
	}
	else
	{
		if (this->m_RemainTime >= 0 && (this->m_RemainTime < gEventName.GlobalRemainTime(CTCMINI) || gEventName.GlobalRemainTime(CTCMINI) <= 0))
		{
			if (this->m_State == CTC_STATE_EMPTY)
			{
				gEventName.GlobalRemainTime(CTCMINI, this->m_RemainTime);
			}
			else
			{
				if (gEventName.GlobalRemainTime(CTCMINI) != 0)
				{
					gEventName.GlobalRemainTime(CTCMINI, 0);
				}
			}
		}
	}

	if (gEventName.GlobalRemainTime(CTCMINI) > 0)
	{
		if (this->m_State != CTC_STATE_EMPTY && this->m_State != CTC_STATE_BLANK)
		{
			gEventName.GlobalRemainTime(CTCMINI, 0);
		}
	}

	

	//LogAdd(LOG_EVENT,"Debug  MainProc %d (State %d)",this->m_RemainTime,this->m_State);

	switch(this->m_State)
	{
		case CTC_STATE_BLANK:
			this->ProcState_BLANK();
			break;
		case CTC_STATE_EMPTY:
			this->ProcState_EMPTY();
			break;
		case CTC_STATE_START:
			this->ProcState_START();
			break;
	}
	if (this->m_State > CTC_STATE_BLANK && this->m_State <= CTC_STATE_START)
	{
		this->SendKillCTCMini(0, 0);
	
	}

	if (this->m_State == CTC_STATE_START)
	{
		
		DelEntranceZone(); //Xoa dia hinh
	}

	for (int i = 0; i < 3; i++)
	{
		if (CongDaPha[i] == 1)
		{
			this->XoaTruChiDinh(i);
		}
	}
	
	//==Tien hanh tong ket va trao thuong
	if(this->m_RemainTimeWinner > 0 )
	{ 
		if (this->WinnerNumber >= 0)
		{
			if(this->m_RemainTimeWinner == 40)
			{
				//GCServerMsgStringSendToMap(MapCTC,0,"[CTC] Chuẩn Bị Tiến Hành Trao Thưởng");
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2233));
			}

			
			if(this->m_RemainTimeWinner == 15) //Trao thuong cho Guild
			{
				GUILD_INFO_STRUCT* lpGuildInfo = gGuildClass.SearchGuild_Number(this->WinnerNumber);

				if (lpGuildInfo == 0)
				{

				}
				else{
					LogAdd(LOG_EVENT,"[CTC Mini] Guild Chiến Thắng: %s", lpGuildInfo->Name);
					gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2234),lpGuildInfo->Name);
					//gNotice.GCNoticeSendToAll(0,0,0,0,0,0,"Các Thành Viên Trong Guild Sẽ Được Nhận Thưởng %d WC, %d WP, %d GP",b_GuildWin.WCoin, b_GuildWin.WCoinP, b_GuildWin.GobinP);

					for (int n = 0;n < MAX_CTC_CHAR;n++)
					{
						if (OBJECT_RANGE(this->Char[n].Index) != 0)
						{

							LPOBJ lpObj = &gObj[this->Char[n].Index];

							if ((strcmp(lpObj->GuildName, lpGuildInfo->Name) == 0) && lpObj->GuildStatus == 128)
							{
								if (b_GuildWin.IndexBonus > 0) 
								{
									gItemBagManager.DropItemByIndexItemBag(176,lpObj);
									gItemBagManager.DropItemByIndexItemBag(177,lpObj);
									gItemBagManager.DropItemByIndexItemBag(178,lpObj);
									
									LogAdd(LOG_EVENT, "[CTC] Bonus Guild Member Reward: %s", lpGuildInfo->Name);

								}
								break;
							}
						}
					
					}
					for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
					{
						if(gObjIsConnectedGP(n) != 0 && gObj[n].Type == OBJECT_USER)
						{
							if (strcmp(gObj[n].GuildName,lpGuildInfo->Name) == 0)
							{
								//gCashShop.GDCashShopAddPointSaveSend(gObj[n].Index,0, b_GuildWin.WCoin, b_GuildWin.WCoinP, b_GuildWin.GobinP , b_GuildWin.Ruud);
								//gCashShop.CGCashShopPointRecv(gObj[n].Index);
								if (b_GuildWin.WCoin > 0 || b_GuildWin.WCoinP > 0 || b_GuildWin.GobinP > 0 || b_GuildWin.Ruud > 0)
								{
									GDSetCoinSend(gObj[n].Index, b_GuildWin.WCoin, b_GuildWin.WCoinP, b_GuildWin.GobinP, "Guild Win CTC");
								}
								LogAdd(LOG_EVENT, "[CTC] Bonus Guild Member Reward: %s", gObj[n].Name);
								//if(b_GuildWin.IndexBonus > 0) 
								//{
								//	gItemBagManager.DropItemByIndexItemBag(b_GuildWin.IndexBonus,&gObj[n]); //Gui Item cho NV
								//}
							}
						}
					}

				}
				
			}

			this->m_RemainTimeWinner--;

			if(this->m_RemainTimeWinner <= 0)
			{
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2235));
				LogAdd(LOG_EVENT,"[CTC] Finish 1");

				std::vector<int> activePlayers;
				for (int n = 0; n < MAX_CTC_CHAR; n++) {
					if (OBJECT_RANGE(this->Char[n].Index) != 0) {
						activePlayers.push_back(this->Char[n].Index);
					}
				}

				for (size_t i = 0; i < activePlayers.size(); i++) {
					gObjMoveGate(activePlayers[i], 17);
				}
				this->m_Active = 0; // Đảm bảo sự kiện dừng hoàn toàn trước khi Clear
				this->Clear();
			}

		}
		else
		{
			LogAdd(LOG_EVENT,"[CTC] Finish 2");
			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2236));
			this->m_RemainTimeWinner = 0;
			std::vector<int> activePlayers;
			for (int n = 0; n < MAX_CTC_CHAR; n++) {
				if (OBJECT_RANGE(this->Char[n].Index) != 0) {
					activePlayers.push_back(this->Char[n].Index);
				}
			}

			for (size_t i = 0; i < activePlayers.size(); i++) {
				gObjMoveGate(activePlayers[i], 17);
			}
			this->m_Active = 0; // Đảm bảo sự kiện dừng hoàn toàn trước khi Clear
			this->Clear();
		}


	}
}

void CCTCmini::ProcState_BLANK() // OK
{

}

void CCTCmini::ProcState_EMPTY() // OK
{

	if(this->m_RemainTime > 0 && this->m_RemainTime <= (this->m_WarningTime*60))
	{
		int minutes = this->m_RemainTime/60;

		if((this->m_RemainTime%60) == 0)
		{
			minutes--;
		}

		if(this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;

				gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2237),(MinutesLeft+1));

				DWORD PVMColor = 0xFFFFFFFF;
				gNotice.GCNoticeSendToAll(eMessageBoss, 0, 0, (MinutesLeft + 1), PVMColor, 50 + 1, gMessage.GlobalText(3013)); //
		}
		if(this->m_Active == 0) {this->m_Active =1;}
	}

	if(this->m_RemainTime > 0 && this->m_RemainTime <= 5)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2238),m_RemainTime);
	}

	if(this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2239)); //Bat Dau Su Kien

		//GCServerMsgTimeEventMap(gMessage.GlobalTextA(670),gServerInfo.m_ReiDoMUMap,this->m_EventTime); //Thoi Gian Su Kien
		this->SetState(CTC_STATE_START);
	}
}

void CCTCmini::ProcState_START() // OK
{

	if(this->m_RemainTime > 0 && this->m_RemainTime <= 300)
	{
		int minutes = this->m_RemainTime/60;

		if(this->MinutesLeft != minutes)
		{
			this->MinutesLeft = minutes;

				gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2240),(MinutesLeft+1));
		}
	}

	if(this->m_RemainTime <= 0)
	{
		gNotice.GCNoticeSendToAll(0,0,0,0,0,0, gMessage.GlobalText(2241));
		this->SetGuildTop(); //Set Guild Chien Thang
		this->m_RemainTimeWinner = 40; //Thoi Gian dem nguoc trao thuong
		this->m_Active = 0;
		this->SetState(CTC_STATE_EMPTY);
		SetEntranceZone(); //Set dia hinh
		for(int n=0; n < 3; n++) 
		{
			if(gObj[IndexCong[n]].Live) 
			{
				gObjDel(IndexCong[n]);
			}
			if(gObj[IndexTru[n]].Live) 
			{
				gObjDel(IndexTru[n]);
			}
		}
	}
	//Check Vi Tri Tru
	for (int ttb = 0; ttb < 3; ttb++) //Them Cong
	{
		if (IndexTru[ttb] != -1 && gObj[IndexTru[ttb]].Live)
		{
			int px = ThemTru[ttb][0];
			int py = ThemTru[ttb][1];
			if (gObj[IndexTru[ttb]].X != px || gObj[IndexTru[ttb]].Y != py)
			{
				gObj[IndexTru[ttb]].X = px;
				gObj[IndexTru[ttb]].Y = py;
			}

		}
	}	
	//=======
}

void CCTCmini::SetState(int state) // OK
{
	this->m_State = state;

	switch(this->m_State)
	{
		case CTC_STATE_BLANK:
			this->SetState_BLANK();
			break;
		case CTC_STATE_EMPTY:
			this->SetState_EMPTY();
			break;
		case CTC_STATE_START:
			this->SetState_START();
			break;
	}
}

void CCTCmini::SetState_BLANK() // OK
{

}

void CCTCmini::SetState_EMPTY() // OK
{
	this->CheckSync();
}

void CCTCmini::SetState_START() // OK
{
	this->m_Active = 2;

	this->m_RemainTime = this->m_EventTime*60;

	this->m_TargetTime = (int)(time(0)+this->m_RemainTime);

	this->TestCTCMini(); //Khoi dong event

	this->SendKillCTCMini(0,0); 

	LogAdd(LOG_EVENT,"[CTC] Bắt Đầu Công Thành Chiến");

}

void CCTCmini::CheckSync() // OK
{

	if(this->m_CTCMinitartTime.empty() != 0)
	{
		this->SetState(CTC_STATE_BLANK);
		return;
	}

	CTime ScheduleTime;

	CScheduleManager ScheduleManager;

	for(std::vector<CTC_START_TIME>::iterator it=this->m_CTCMinitartTime.begin();it != this->m_CTCMinitartTime.end();it++)
	{
		ScheduleManager.AddSchedule(it->Year,it->Month,it->Day,it->Hour,it->Minute,it->Second,it->DayOfWeek);
	}

	if(ScheduleManager.GetSchedule(&ScheduleTime) == 0)
	{
		this->SetState(CTC_STATE_BLANK);
		return;
	}

	this->m_RemainTime = (int)difftime(ScheduleTime.GetTime(),time(0));

	this->m_TargetTime = (int)ScheduleTime.GetTime();

}
void CCTCmini::CGPacketCTCMini(CTCMINI_CGPACKET* aRecv, int aIndex)
{
	if(!this->m_Enabled)
	{
 		return;
	}
	if(gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];

	if((GetTickCount() - lpObj->ClickClientSend) < 2000) 
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2176));
		return;
	}

	GUILD_INFO_STRUCT * lpGuildInfo	= lpObj->Guild;

	if(this->m_Active == 0) //Verifica se o evento está em andamento
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, gMessage.GlobalText(2242));
		return;
	}

	if( lpGuildInfo == NULL )
	{

		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, gMessage.GlobalText(2243));
		return;
	}

	if(lpObj->GuildNumber == 0) //Verifica se o personagem faz parte de uma guild
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, gMessage.GlobalText(2244));
		return;
	}

	if(lpGuildInfo->TotalCount < this->GuildMinPlayer) //So Thanh Vien Toi Thieu Tham Gia
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0, gMessage.GlobalText(2245));
		return;
	}

#if (GHRS_TOP1_NEW)
	if (this->MaxGHRS == 1 && lpObj->Reset < gCustomGHRS.maxResets) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2074));
		return;
	}
#endif

#if (GHRS_TOP1_LV)
	if (this->MaxGHLV == 1 && lpObj->Level < gCustomGHLV.maxLevels) {
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2075));
		return;
	}
#endif

	if (OBJECT_RANGE(lpObj->DuelUser) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2246));
		return;
	}

	if (lpObj->PShopOpen != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2246));
		return ;
	}

	if (this->MinLevel != -1 && this->MinLevel > lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(224), this->MinLevel);
		return ;
	}

	if (this->MaxLevel != -1 && this->MaxLevel < lpObj->Level)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(230), this->MaxLevel);
		return ;
	}

	if (this->MinReset != -1 && this->MinReset > lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(231), this->MinReset);
		return ;
	}

	if (this->MaxReset != -1 && this->MaxReset < lpObj->Reset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(232), this->MaxReset);
		return ;
	}

	if (this->MinMasterReset != -1 && this->MinMasterReset > lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(818), this->MinMasterReset);
		return ;
	}

	if (this->MaxMasterReset != -1 && this->MaxMasterReset < lpObj->MasterReset)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(819), this->MaxMasterReset);
		return ;
	}

	if (this->CheckReqItems(lpObj) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2247));
		return ;
	}


	int CongVao = aRecv->CongVao;
	this->SetChar(lpObj->Index,CongVao);
	this->AddGuild(lpObj->Index);
	gObjMoveGate(lpObj->Index, this->GateMove[CongVao]);
	this->SendKillCTCMini(lpObj->Index,1); 
	
}

void CCTCmini::SendKillCTCMini(int aIndex,int Type) //Gui thong tin ve CLient
{

	//gObj[IndexTru[n]];

		CTCMINIKILL_SENDCLIENT pMsg;
		pMsg.header.set(0xF3,0x33,sizeof(pMsg));
		if(Type == 1) {
			//=== Send 1 Client===//
					if(gObjIsConnectedGP(aIndex) == 0)
					{
						return;
					}

					LPOBJ lpObj = &gObj[aIndex];
					//pMsg.TimeCTCMini = this->m_RemainTime;
					pMsg.TimeCTCMini = this->m_RemainTime; //Time
					//==============
					memset(&pMsg.GNameTru1,0,sizeof(pMsg.GNameTru1));
					memset(&pMsg.GNameTru2,0,sizeof(pMsg.GNameTru2));
					memset(&pMsg.GNameTru3,0,sizeof(pMsg.GNameTru3));
					//==============
					for(int b=0;b < 3;b++) //Them Cong
					{
						if(IndexTru[b] != -1 && gObj[IndexTru[b]].GuildNumber == lpObj->GuildNumber) {
							pMsg.Tru[b] = 1;
						} 
						else if(IndexTru[b] != -1 &&  gObj[IndexTru[b]].GuildNumber != 0 && gObj[IndexTru[b]].GuildNumber != lpObj->GuildNumber) {
							pMsg.Tru[b] = 2;
						}
						else  {
							pMsg.Tru[b] = 0;
						}
						//=======================
						if(IndexCong[b] != -1 && !gObj[IndexCong[b]].Live) {
							pMsg.Cong[b] = 1;
						} else  {
							pMsg.Cong[b] = 0;
						}
					}
					if(strlen(gObj[IndexTru[0]].GuildName) > 1){
						memcpy(pMsg.GNameTru1, gObj[IndexTru[0]].GuildName, 9); //MAX_GUILD_NAME define
					}
					if(strlen(gObj[IndexTru[1]].GuildName) > 1){
						memcpy(pMsg.GNameTru2, gObj[IndexTru[1]].GuildName, 9); //MAX_GUILD_NAME define
					}
					if(strlen(gObj[IndexTru[2]].GuildName) > 1){
						memcpy(pMsg.GNameTru3, gObj[IndexTru[2]].GuildName, 9); //MAX_GUILD_NAME define
					}
					DataSend(lpObj->Index,(BYTE*)&pMsg,pMsg.header.size);
		} else {
			//=== Send All ==//
			for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
			{
				if(gObjIsConnectedGP(n) != 0 && gObj[n].Map == MapCTC)
				{
					//pMsg.TimeCTCMini = this->m_RemainTime;
					pMsg.TimeCTCMini = this->m_RemainTime; //Time
					memset(&pMsg.GNameTru1,0,sizeof(pMsg.GNameTru1));
					memset(&pMsg.GNameTru2,0,sizeof(pMsg.GNameTru2));
					memset(&pMsg.GNameTru3,0,sizeof(pMsg.GNameTru3));
					for(int b=0;b < 3;b++) //Them Cong
					{
						//========================
						if(IndexTru[b] != -1 &&  gObj[IndexTru[b]].GuildNumber != 0 && gObj[IndexTru[b]].GuildNumber == gObj[n].GuildNumber) {
							pMsg.Tru[b] = 1;
						} 
						else if(IndexTru[b] != -1 &&  gObj[IndexTru[b]].GuildNumber != 0 && gObj[IndexTru[b]].GuildNumber != gObj[n].GuildNumber) {
							pMsg.Tru[b] = 2;
						}
						else  {
							pMsg.Tru[b] = 0;
						}
						//=======================
						if(IndexCong[b] != -1 && !gObj[IndexCong[b]].Live) {
							pMsg.Cong[b] = 1;
						} else  {
							pMsg.Cong[b] = 0;
						}
					}
					if(strlen(gObj[IndexTru[0]].GuildName) > 1){
						memcpy(pMsg.GNameTru1, gObj[IndexTru[0]].GuildName, 9); //MAX_GUILD_NAME define
					}
					if(strlen(gObj[IndexTru[1]].GuildName) > 1){
						memcpy(pMsg.GNameTru2, gObj[IndexTru[1]].GuildName, 9); //MAX_GUILD_NAME define
					}
					if(strlen(gObj[IndexTru[2]].GuildName) > 1){
						memcpy(pMsg.GNameTru3, gObj[IndexTru[2]].GuildName, 9); //MAX_GUILD_NAME define
					}
					//LogAdd(LOG_RED,"Debug G %s %s %s",pMsg.GNameTru1,pMsg.GNameTru2,pMsg.GNameTru3);
					DataSend(n,(BYTE*)&pMsg,pMsg.header.size);
				}
			}
		}
}

void SendInfoCTCMini(int aIndex) 
{
	if(gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	GUILD_INFO_STRUCT* lpGuildInfo = gGuildClass.SearchGuild(gCTCMini.WinnerNameOLD);


	INFOCTCMINI_SENDCLIENT pMsg;
	pMsg.header.set(0xF3,0x32,sizeof(pMsg));
	pMsg.OpenWindow = 1;
	pMsg.GuildWinOld = 0;

	if (lpGuildInfo != 0)
	{
		if(lpGuildInfo->Number == lpObj->GuildNumber) {
			pMsg.GuildWinOld = 1;
		}
	}
	DataSend(lpObj->Index,(BYTE*)&pMsg,pMsg.header.size);
}
bool CCTCmini::Dialog(int aIndex, int aNpcIndex) //Click NPC Vao CTC
{

	//LogAdd(LOG_RED,"cChienTruongCo::Dialog 1");
	if(!this->m_Enabled)
	{
 		return false;
	}
	if(gObjIsConnectedGP(aIndex) == 0)
	{
		return false;
	}
	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpNpc = &gObj[aNpcIndex];
	//LogAdd(LOG_RED,"cChienTruongCo::Dialog 2");

	if(		lpNpc->Class		== this->Class 
		&&	lpNpc->Map			== this->Map
		&&	lpNpc->X			== this->X
		&&	lpNpc->Y			== this->Y )
	{
		
		//=== Gui Info ve CLient
		SendInfoCTCMini(aIndex);
		return true;
	}
	// ----
	return false;
}

void CCTCmini::SetNPC()
{
	if (this->m_Enabled)
	{

		int index = gObjAddMonster(this->Map);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->X;
		int py = this->Y;

		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = this->Dir;
		lpObj->Map = this->Map;

		if (gObjSetMonster(index, this->Class) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC CTC MINI");
	}
}

void CCTCmini::AddGuild(int gIndex) // Set Guild tham gia Su Kien
{

	LPOBJ lpObj = &gObj[gIndex];

	for(int n=0;n < MAX_CTC_GUILD;n++)
	{
		if(this->Guild[n].Number >= 0)
		{
			continue;
		}

		this->Guild[n].Number	= lpObj->GuildNumber;
		this->Guild[n].Owner	= 0;
		this->Guild[n].Score = 0;
		memcpy(this->Guild[n].GuildOwner,lpObj->GuildName,sizeof(this->Guild[n].GuildOwner));

		return;
	}
}

bool CCTCmini::GetGuild(int gIndex) // OK
{
	for(int n=0;n < MAX_CTC_GUILD;n++)
	{
		if(this->Guild[n].Number == gIndex)
		{
			return 1;
		}
	}
	return 0;
}

bool CCTCmini::CheckReqItems(LPOBJ lpObj)
{

	if (lpObj->Money < this->ReqZen)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2248));
		return false;
	}
	else
	{
		lpObj->Money -= this->ReqZen;
		GCMoneySend(lpObj->Index, lpObj->Money);
	}
	

	if (lpObj->Coin1 < this->ReqWC || lpObj->Coin2 < this->ReqWP || lpObj->Coin3 < this->ReqGP)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2248));
		return false;
	}

	if (this->ReqWC > 0 )
	{
		GDSetCoinSend(lpObj->Index, -(this->ReqWC), 0, 0,  "TruPhi_CTC");
	}
	if (this->ReqWP > 0)
	{
		GDSetCoinSend(lpObj->Index, 0, -(this->ReqWP), 0,  "TruPhi_CTC");
	}
	if (this->ReqGP > 0)
	{
		GDSetCoinSend(lpObj->Index, 0, 0, -(this->ReqGP), "TruPhi_CTC");
	}

	lpObj->ChaosLock = 1;

	int count = gItemManager.GetInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel);

	if (count < this->ReqItemCount)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2247));
		return false;
	}

	gItemManager.DeleteInventoryItemCount(lpObj, this->ReqItemIndex, this->ReqItemLevel, this->ReqItemCount);

	lpObj->ChaosLock = 0;
	return true;
}

void CCTCmini::SetGuildTop() // Set Guild Chien Thang
{
	int winningGuild = -1;

	for (int n = 0; n < MAX_CTC_GUILD; n++)
	{
		if (this->Guild[n].Owner == 1)
		{
			winningGuild = this->Guild[n].Number;
			memcpy(this->WinnerName, this->Guild[n].GuildOwner, sizeof(this->WinnerName));
			break;
		}
	}

	if (winningGuild != -1)
	{
		this->WinnerNumber = winningGuild;
		WritePrivateProfileStringA("GuildWinOLD", "GuildName", this->WinnerName, "..\\Data\\Event\\CTCMini\\GuildWin.ini");
	}
}

//void CCTCmini::SetGuildTop() // Set Guild Chien Thang
//{
//	for(int n=0;n < MAX_CTC_GUILD;n++)
//	{
//		if(this->Guild[n].Owner == 1)
//		{
//			this->WinnerNumber	= this->Guild[n].Number;
//			memcpy(this->WinnerName,this->Guild[n].GuildOwner,sizeof(this->WinnerName));
//			WritePrivateProfileStringA("GuildWinOLD","GuildName",this->WinnerName,"..\\Data\\Event\\CTCMini\\GuildWin.ini");
//		}
//	}
//}


void CCTCmini::SetChar(int cIndex, int CongVao) // OK
{

	if(this->GetChar(cIndex) == 0)
	{
		this->AddChar(cIndex,CongVao);
	}

}

void CCTCmini::AddChar(int cIndex,int CongVao) // OK
{
	for(int n=0;n < MAX_CTC_CHAR;n++)
	{
		if(this->Char[n].Index >= 0)
		{
			continue;
		}

		this->Char[n].Index	= cIndex;
		memcpy(this->Char[n].Name,gObj[cIndex].Name,sizeof(gObj[cIndex].Name));
		this->Char[n].CongVao	= CongVao;
		LogAdd(LOG_GREEN,"Add Char %s Cong %d",this->Char[n].Name,CongVao);
		return;
	}
}

int CCTCmini::GetCongVao(int cIndex) // OK
{
	for(int n=0;n < MAX_CTC_CHAR;n++)
	{
		if(this->Char[n].Index == cIndex)
		{
			return this->Char[n].CongVao;
		}
	}
	return 0;
}

bool CCTCmini::GetChar(int cIndex) // OK
{
	for(int n=0;n < MAX_CTC_CHAR;n++)
	{
		if(this->Char[n].Index == cIndex)
		{
			return 1;
		}
	}
	return 0;
}

void CCTCmini::CheckChar() // OK
{
	for(int n=0;n < MAX_CTC_CHAR;n++)
	{
		if(OBJECT_RANGE(this->Char[n].Index) == 0)
		{
			continue;
		}
		if(strcmp(this->Char[n].Name, gObj[this->Char[n].Index].Name) == 0 )
		{
			this->Char[n].Reset();
			return;
		}
	}
	return;
}


//=================================================================================================================

bool CCTCmini::CheckPlayerTarget(LPOBJ lpObj,LPOBJ lpTarget, int Type) // OK
{
	if (Type == 1) //Attack
	{
		if (lpObj->Map == MAP_CTCMINI)
		{
			//LogAdd(LOG_RED, "DEBUG CTCMini Attack %d", lpObj->GuildNumber);
			if (lpObj->GuildNumber == 0 && lpObj->Type == OBJECT_USER)
			{
				gObjMoveGate(lpObj->Index, 17); //Move tat ca cac thanh nien ve 
				return 1;
			}
			if (lpObj->Type == OBJECT_USER && lpTarget->Type == OBJECT_MONSTER) 
			{
				if (lpObj->GuildNumber == lpTarget->GuildNumber &&  lpObj->GuildNumber != 0)
				{
					return 1;
				}
			}

		}
	}
	else //View PK
	{
		if (lpObj->Map == MAP_CTCMINI)
		{
			if (lpTarget->GuildNumber != lpObj->GuildNumber)
			{
				return 1;
			}
		}
		
	}
	return 0;
}

void CCTCmini::SetEntranceZone() // OK
{
	#if(GAMESERVER_UPDATE>=501)

	for(int x=XoaDuongVao[0][0];x <= XoaDuongVao[0][2];x++)
	{
		for(int y=XoaDuongVao[0][1];y <= XoaDuongVao[0][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[1][0];x <= XoaDuongVao[1][2];x++)
	{
		for(int y=XoaDuongVao[1][1];y <= XoaDuongVao[1][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[2][0];x <= XoaDuongVao[2][2];x++)
	{
		for(int y=XoaDuongVao[2][1];y <= XoaDuongVao[2][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[3][0];x <= XoaDuongVao[3][2];x++)
	{
		for(int y=XoaDuongVao[3][1];y <= XoaDuongVao[3][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[4][0];x <= XoaDuongVao[4][2];x++)
	{
		for(int y=XoaDuongVao[4][1];y <= XoaDuongVao[4][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}
	//===========Xoa Tru
	for(int x=XoaTru[0][0];x <= XoaTru[0][2];x++)
	{
		for(int y=XoaTru[0][1];y <= XoaTru[4][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,6);
		}
	}
	for(int x=XoaTru[1][0];x <= XoaTru[1][2];x++)
	{
		for(int y=XoaTru[1][1];y <= XoaTru[1][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,6);
		}
	}
	for(int x=XoaTru[2][0];x <= XoaTru[2][2];x++)
	{
		for(int y=XoaTru[2][1];y <= XoaTru[2][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,6);
		}
	}
	//================Xoa Cong
	for(int x=XoaCong[0][0];x <= XoaCong[0][2];x++)
	{
		for(int y=XoaCong[0][1];y <= XoaCong[0][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}
	for(int x=XoaCong[1][0];x <= XoaCong[1][2];x++)
	{
		for(int y=XoaCong[1][1];y <= XoaCong[1][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}
	for(int x=XoaCong[2][0];x <= XoaCong[2][2];x++)
	{
		for(int y=XoaTru[2][1];y <= XoaCong[2][3];y++)
		{
			gMap[MapCTC].SetAttr(x,y,16);
		}
	}



	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		if(gObj[n].Type == OBJECT_USER && gObj[n].Map== MAP_CTCMINI) 
		{
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaDuongVao[0]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaDuongVao[1]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaDuongVao[2]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaDuongVao[3]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaDuongVao[4]);

			GCMapAttrSend(n,0,6,0,1,(PMSG_MAP_ATTR*)XoaTru[0]);
			GCMapAttrSend(n,0,6,0,1,(PMSG_MAP_ATTR*)XoaTru[1]);
			GCMapAttrSend(n,0,6,0,1,(PMSG_MAP_ATTR*)XoaTru[2]);

			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaCong[0]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaCong[1]);
			GCMapAttrSend(n,0,16,0,1,(PMSG_MAP_ATTR*)XoaCong[2]);
		}

	}


	#endif
}

void CCTCmini::DelEntranceZone() // OK
{
	#if(GAMESERVER_UPDATE>=501)

	for(int x=XoaDuongVao[0][0];x <= XoaDuongVao[0][2];x++)
	{
		for(int y=XoaDuongVao[0][1];y <= XoaDuongVao[0][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[1][0];x <= XoaDuongVao[1][2];x++)
	{
		for(int y=XoaDuongVao[1][1];y <= XoaDuongVao[1][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[2][0];x <= XoaDuongVao[2][2];x++)
	{
		for(int y=XoaDuongVao[2][1];y <= XoaDuongVao[2][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[3][0];x <= XoaDuongVao[3][2];x++)
	{
		for(int y=XoaDuongVao[3][1];y <= XoaDuongVao[3][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,16);
		}
	}

	for(int x=XoaDuongVao[4][0];x <= XoaDuongVao[4][2];x++)
	{
		for(int y=XoaDuongVao[4][1];y <= XoaDuongVao[4][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,16);
		}
	}
	//===========Xoa Tru
	for(int x=XoaTru[0][0];x <= XoaTru[0][2];x++)
	{
		for(int y=XoaTru[0][1];y <= XoaTru[0][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,6);
		}
	}
	for(int x=XoaTru[1][0];x <= XoaTru[1][2];x++)
	{
		for(int y=XoaTru[1][1];y <= XoaTru[1][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,6);
		}
	}
	for(int x=XoaTru[2][0];x <= XoaTru[2][2];x++)
	{
		for(int y=XoaTru[2][1];y <= XoaTru[2][3];y++)
		{
			gMap[MapCTC].DelAttr(x,y,6);
		}
	}



	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		if(gObj[n].Type == OBJECT_USER && gObj[n].Map== MAP_CTCMINI)
		{
			GCMapAttrSend(n,0,16,1,1,(PMSG_MAP_ATTR*)XoaDuongVao[0]);
			GCMapAttrSend(n,0,16,1,1,(PMSG_MAP_ATTR*)XoaDuongVao[1]);
			GCMapAttrSend(n,0,16,1,1,(PMSG_MAP_ATTR*)XoaDuongVao[2]);
			GCMapAttrSend(n,0,16,1,1,(PMSG_MAP_ATTR*)XoaDuongVao[3]);
			GCMapAttrSend(n,0,16,1,1,(PMSG_MAP_ATTR*)XoaDuongVao[4]);

			GCMapAttrSend(n,0,6,1,1,(PMSG_MAP_ATTR*)XoaTru[0]);
			GCMapAttrSend(n,0,6,1,1,(PMSG_MAP_ATTR*)XoaTru[1]);
			GCMapAttrSend(n,0,6,1,1,(PMSG_MAP_ATTR*)XoaTru[2]);
		}

	}


	#endif
}


void CCTCmini::XoaTruChiDinh(BYTE n) // OK
{
				for(int x=XoaCong[n][0];x <= XoaCong[n][2];x++)
				{
						for(int y=XoaCong[n][1];y <= XoaCong[n][3];y++)
						{
							gMap[MapCTC].DelAttr(x,y,6);
						}
				}
				for (int u = OBJECT_START_USER; u < MAX_OBJECT; u++)
				{
					if(gObj[u].Type == OBJECT_USER && gObj[u].Map== MAP_CTCMINI)
						{
							GCMapAttrSend(u,0,16,1,1,(PMSG_MAP_ATTR*)XoaCong[n]);
						}

				}

}
void CCTCmini::TestCTCMini() // OK
{
	SetEntranceZone(); //Set dia hinh
	DelEntranceZone(); //Xoa dia hinh

	//=============== Them Cong Vao Event
	for(int n=0;n < 3;n++) //Them Cong
	{
		IndexCong[n] = gObjAddMonster(MapCTC);

		if(OBJECT_RANGE(IndexCong[n]) == 0)
		{
			return;
		}

		LPOBJ lpMonster = &gObj[IndexCong[n]];

		int px = ThemCong[n][0];
		int py = ThemCong[n][1];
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
		lpMonster->Map = MapCTC;
		lpMonster->MonsterDeleteTime = GetTickCount()+1800000;

		if(gObjSetMonster(IndexCong[n],ClassCong) == 0)
		{
			gObjDel(IndexCong[n]);
			return;
		}
	}
	//=============== Them Tru Vao Event
	for(int n=0;n < 3;n++) //Them Tru
	{
		IndexTru[n] = gObjAddMonster(MapCTC);

		if(OBJECT_RANGE(IndexTru[n]) == 0)
		{
			return;
		}

		LPOBJ lpMonster = &gObj[IndexTru[n]];

		int px = ThemTru[n][0];
		int py = ThemTru[n][1];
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
		lpMonster->Map = MapCTC;
		lpMonster->MonsterDeleteTime = GetTickCount()+1800000;

		if(gObjSetMonster(IndexTru[n],ClassTru) == 0)
		{
			gObjDel(IndexTru[n]);
			return;
		}
	}


}
void CCTCmini::ThemTruGuild(int n, int GuidNumber) // OK
{
		IndexTru[n] = gObjAddMonster(MapCTC);

		if(OBJECT_RANGE(IndexTru[n]) == 0)
		{
			return;
		}

		LPOBJ lpMonster = &gObj[IndexTru[n]];
		GUILD_INFO_STRUCT* lpGuildInfo = gGuildClass.SearchGuild_Number(GuidNumber);
		int px = ThemTru[n][0];
		int py = ThemTru[n][1];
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
		lpMonster->Map = MapCTC;
		lpMonster->GuildNumber = GuidNumber;
		memcpy(lpMonster->GuildName, lpGuildInfo->Name, 9); //MAX_GUILD_NAME define
		lpMonster->MonsterDeleteTime = GetTickCount()+1800000;

		if(gObjSetMonster(IndexTru[n],ClassTru) == 0)
		{
			gObjDel(IndexTru[n]);
			return;
		}
}
int CCTCmini::SoTruDaChiem(int GuildNumber,int aIndex) // OK 
{
	int TruDaChiem = 0 ;
	for(int n=0;n < 3;n++) //Them Tru
	{
		if(gObj[IndexTru[n]].GuildNumber == GuildNumber) {
			TruDaChiem++;
			
		}
	}
	if(this->GetGuild(GuildNumber) == 0)
	{
		this->AddGuild(aIndex);
	}

	if(TruDaChiem >= 2) //this->WinnerTime
	{

		for(int n=0;n < MAX_CTC_GUILD;n++)
		{
			if(Guild[n].Number == GuildNumber)
			{
				this->Guild[n].Owner = 1; //Set Guild Da Chime duoc 2 tru 
				//GCServerMsgStringSendToMap(MapCTC,0,"[CTC] Guild [%s] Đã Chiếm Thành Công 2 Trụ",this->Guild[n].GuildOwner);
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2249), this->Guild[n].GuildOwner);
				LogAdd(LOG_EVENT, "[CTC] Guild [%s] Đã Chiếm Thành Công 2 Trụ", this->Guild[n].GuildOwner);

			}
			else 
			{
				this->Guild[n].Owner = 0;
			}
		}

	}

	return TruDaChiem;
}


bool CCTCmini::MonsterDie(int aIndexMonster, int aIndexUser)
{
	bool Result = false;

	if(!this->m_Enabled)
	{
		return false;

	}

	//LogAdd(LOG_RED, "[CTC] MonsterDie start");

	LPOBJ lpUser = &gObj[aIndexUser];
	LPOBJ lpMonster = &gObj[aIndexMonster];

	if((lpMonster->Class == ClassTru || lpMonster->Class == ClassCong) && lpMonster->Map == MapCTC)
	{

		//LogAdd(LOG_RED, "[CTC] MonsterDie start 1");

		for(int n=0;n < 3;n++) //Check Kill Tru
		{
			//=== Check Pha Tru
			if(IndexTru[n] == lpMonster->Index)
			{
				gObjDel(IndexTru[n]);
				IndexTru[n] = -1;
				this->ThemTruGuild(n,lpUser->GuildNumber); //Tao lai Tru theo Guild Number
				//GCServerMsgStringSendToMap(MapCTC,0,"[CTC] Guild [%s] Đã Chiếm %d Trụ",lpUser->GuildName,this->SoTruDaChiem(lpUser->GuildNumber,lpUser->Index));

				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2250), lpUser->GuildName, this->SoTruDaChiem(lpUser->GuildNumber, lpUser->Index));
				
				LogAdd(LOG_EVENT, "[CTC] Guild [%s] Đã Chiếm %d Trụ", lpUser->GuildName, this->SoTruDaChiem(lpUser->GuildNumber, lpUser->Index));
				LogAdd(LOG_EVENT, "[CTC] Bonus Pha Tru %s", lpUser->Name);
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index,0, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP , b_PhaTru.Ruud);
				//gCashShop.CGCashShopPointRecv(lpUser->Index);

				//GDSetCoinSend(lpUser->Index, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP, "Pha Tru CTC");
				gItemBagManager.DropItemBySpecialValue(ITEM_BAG_CTC_TRU, &gObj[aIndexUser], lpUser->Map, lpUser->X, lpUser->Y);

				if(b_PhaTru.IndexBonus == 1) {
					for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
					{
						if(gObjIsConnectedGP(n) != 0 && gObj[n].Type == OBJECT_USER && gObj[n].Index != lpUser->Index && gObj[n].Map == MapCTC)
							{
								if (strcmp(gObj[n].GuildName,lpUser->Name) == 0)
								{
									LogAdd(LOG_EVENT,"[CTC] Bonus b_PhaTru Member Reward: %s", gObj[n].Name);
									//gCashShop.GDCashShopAddPointSaveSend(gObj[n].Index,0, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP , b_PhaTru.Ruud);
									//gCashShop.CGCashShopPointRecv(gObj[n].Index);
									//GDSetCoinSend(gObj[n].Index, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP, "Pha Tru CTC");
								}
							}
					}
				}

				

				this->SendKillCTCMini(0,0);
				Result = true;
				
			}
			//==== Check Pha Cong
			if(IndexCong[n] == lpMonster->Index)
			{

			//	LogAdd(LOG_RED, "[CTC] MonsterDie start 2");

				gObjDel(IndexCong[n]);
				this->XoaTruChiDinh(n);
				CongDaPha[n] = 1;

				//GCServerMsgStringSendToMap(MapCTC,0,"[CTC] Guild [%s] Đã Phá Cổng %d",lpUser->GuildName,n+1);

				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2251), lpUser->GuildName, n + 1);

				LogAdd(LOG_EVENT, "[CTC] Guild [%s] Đã Phá Cổng %d", lpUser->GuildName, n + 1);
				LogAdd(LOG_EVENT,"[CTC] Bonus Pha Cong %s", lpUser->Name);
				//gCashShop.GDCashShopAddPointSaveSend(lpUser->Index,0, b_PhaCong.WCoin, b_PhaCong.WCoinP, b_PhaCong.GobinP , b_PhaCong.Ruud);
				//gCashShop.CGCashShopPointRecv(lpUser->Index);
				//GDSetCoinSend(lpUser->Index, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP, "Pha Cong CTC");
				gItemBagManager.DropItemBySpecialValue(ITEM_BAG_CTC_CONG, &gObj[aIndexUser], lpUser->Map, lpUser->X, lpUser->Y);

				if(b_PhaCong.IndexBonus == 1)
				{
					for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
					{
							if(gObjIsConnectedGP(n) != 0 && gObj[n].Type == OBJECT_USER && gObj[n].Index != lpUser->Index && gObj[n].Map == MapCTC)
							{
								if (strcmp(gObj[n].GuildName,lpUser->Name) == 0)
								{
									LogAdd(LOG_EVENT,"[CTC] Bonus b_PhaCong Member Reward: %s", gObj[n].Name);
									//gCashShop.GDCashShopAddPointSaveSend(gObj[n].Index,0, b_PhaCong.WCoin, b_PhaCong.WCoinP, b_PhaCong.GobinP , b_PhaCong.Ruud);
									//gCashShop.CGCashShopPointRecv(gObj[n].Index);
									//GDSetCoinSend(gObj[n].Index, b_PhaTru.WCoin, b_PhaTru.WCoinP, b_PhaTru.GobinP, "Pha Cong CTC");
								}
							}
					}
				}

				

				this->SendKillCTCMini(0,0);
				Result = true;
			}
			//============================
		}
	}

	return Result;
}


bool CCTCmini::GetUserRespawnLocation(LPOBJ lpObj,int* gate,int* map,int* x,int* y,int* dir,int* level) // OK
{

	if(this->m_Enabled == 0)
	{
		return 0;
	}
	
	/*if(this->m_State != CTC_STATE_START)
	{
		return 0;
	}
	*/

	if(this->GetChar(lpObj->Index) == 0)
	{
		return 0;
	}

	int CongVao = this->GetCongVao(lpObj->Index);


	//if (CongVao > 0)
	{
		if(gGate.GetGate(this->GateMove[CongVao],gate,map,x,y,dir,level) != 0)
		{
			//LogAdd(LOG_EVENT,"[CTC] Debug GetUserRespawnLocation2  %s", lpObj->Name);
			return 1;
		}
	}

	return 0;
}

CTC_CHAR* CCTCmini::GetUser2(int aIndex)
{
	for (int n = 0;n < MAX_CTC_CHAR;n++)
	{
		if (this->Char[n].Index == -1)
		{
			continue;
		}

		if (aIndex == this->Char[n].Index)
		{
			return &this->Char[n];
		}
	}

	return 0;
}

CTC_GUILD* CCTCmini::GetGuild2(int GuildNumber)
{

	for (int n = 0;n < MAX_CTC_GUILD;n++)
	{
		if (this->Guild[n].Number > 0)
		{
			if (this->Guild[n].Number == GuildNumber)
			{
				return  &this->Guild[n];
			}
		}
	}

	return 0;
}

void CCTCmini::UserDieProc(LPOBJ lpObj, LPOBJ lpTarget)
{
	if (this->m_Enabled == 0)
	{
		return;
	}

	if(this->m_State != CTC_STATE_START)
	{
		return;
	}

	CTC_CHAR* lpUserA = this->GetUser2(lpObj->Index);
	CTC_CHAR* lpUserB = this->GetUser2(lpTarget->Index);

	if (lpUserA == 0)
	{
		return;
	}

	if (lpUserB == 0)
	{
		return;
	}
	
	lpUserA->Death++;
	lpUserB->Kill++;

	//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, "GN PK: %d", lpTarget->GuildNumber);

	CTC_GUILD* GuildInfo = this->GetGuild2(lpTarget->GuildNumber);

	if (GuildInfo == 0)
	{
		return;
	}


	GuildInfo->Score++;

	PMSG_CTCMINI_KILL pMsg;
	pMsg.header.set(0x90, sizeof(pMsg));

	pMsg.index = lpTarget->Index;

	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));

	memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));
	//--
	memcpy(pMsg.GuildName, lpTarget->GuildName, sizeof(pMsg.GuildName));

	pMsg.KillCount = 1;

	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);

	//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, "[%s] da tieu diet 1 doi thu, Guild %s nhận được tổng %d điểm", lpTarget->Name, lpTarget->GuildName, GuildInfo->Score);
	//this->NoticeSendToAll(0, "[%s] đã tiêu diệt đối thủ, Guild %s nhận được tổng %d điểm", lpTarget->Name, lpTarget->GuildName, GuildInfo->Score);
	//this->NoticeSendToAll(0, "[%s] %s đã tiêu diệt đối thủ", lpTarget->GuildName,lpTarget->Name);
}

void CCTCmini::NoticeSendToAll(int type, char* message, ...) // OK
{
	char buff[256];

	va_list arg;
	va_start(arg, message);
	vsprintf_s(buff, message, arg);
	va_end(arg);

	for (int n = 0;n < MAX_CTC_CHAR;n++)
	{
		if (OBJECT_RANGE(this->Char[n].Index) != 0)
		{
			gNotice.GCNoticeSend(this->Char[n].Index, type, 0, 0, 0, 0, 0, buff);
		}
	}
}

void CCTCmini::StartCTCMini()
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

	CTC_START_TIME info;

	info.Year = -1;

	info.Month = -1;

	info.Day = -1;

	info.DayOfWeek = -1;

	info.Hour = hour;

	info.Minute = minute;

	info.Second = 0;

	this->m_CTCMinitartTime.push_back(info);

	LogAdd(LOG_EVENT,"[CTC Mini] Start %2d:%2d:00",hour,minute);

	this->Init();
}
#endif

