#pragma once
#if (GuildVsGuild)
#include "User.h"
#include "Protocol.h"

#define MAX_GVGEVENT_GUILD 20
#define MAX_GVGEVENT_USER  300

enum eGvGEventState
{
	GVG_EVENT_STATE_BLANK = 0,
	GVG_EVENT_STATE_EMPTY = 1,
	GVG_EVENT_STATE_STAND = 2,
	GVG_EVENT_STATE_START = 3,
	GVG_EVENT_STATE_CLEAN = 4,
};

struct GVG_EVENT_START_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct GVG_EVENT_GUILD
{
	void Reset() // OK
	{
		this->Guild = -1;
		this->Gate = -1;
		this->Point = 0;
		this->Rank = 0;
	}

	int Guild;
	int Gate;
	int Point;
	int Rank;
};

struct GVG_EVENT_USER
{
	int Index;
	int Guild;
	int Gate;
	int Kill;

	int  Refunded;   // 0/1: đã hoàn coin chưa
	int  PaidWC;     // số WCoinC đã trừ khi vào
	int  PaidWP;     // số WCoinP đã trừ khi vào
	int  PaidGP;     // số GoblinPoint đã trừ khi vào

	void Reset() // OK
	{
		this->Index = -1;
		this->Guild = -1;
		this->Gate = -1;
		this->Refunded = 0; 
		this->PaidWC = 0; 
		this->PaidWP = 0; 
		this->PaidGP = 0;
	}
};

struct GVG_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct PMSG_GvGPANEL_REQ
{
	PSBMSG_HEAD	Head;
	bool isOpenWindow;
};

struct PMSG_GvG_SEND_TIME
{
	PSBMSG_HEAD	Head;
	int Time;
	int State;
	int map;
};

class CGvGEvent
{
public:
	CGvGEvent();
	virtual ~CGvGEvent();
	void Init();
	void Clear();
	void Load(char * path);
	void MainProc();
	void ProcState_BLANK();
	void ProcState_EMPTY();
	void ProcState_STAND();
	void ProcState_START();
	void ProcState_CLEAN();
	void SetState(int state);
	void SetState_BLANK();
	void SetState_EMPTY();
	void SetState_STAND();
	void SetState_START();
	void SetState_CLEAN();
	void CheckSync();
	int GetState();
	bool Dialog(LPOBJ lpObj, LPOBJ lpNpc);
	bool CheckEnterEnabled(LPOBJ lpObj);
	bool CheckReqItems(LPOBJ lpObj);
	int GetEnterEnabled();
	int GetEnteredUserCount();
	bool CheckEnteredUser(int aIndex);
	bool CheckPlayerTarget(LPOBJ lpObj);
	bool CheckStandTarget(LPOBJ lpObj); 
	bool CheckPlayerJoined(LPOBJ lpObj,LPOBJ lpTarget);
	bool CheckSelfTeam(LPOBJ lpObj,LPOBJ lpTarget);
	bool CheckAttack(LPOBJ lpObj);
	bool CheckPK(LPOBJ lpObj, LPOBJ lpTarget);

	bool CheckGuildMaster(int index);
	bool AddUser(int aIndex);
	bool AddGuild(int index);
	bool DelUser(int aIndex);
	GVG_EVENT_USER* GetUser(int aIndex);
	GVG_EVENT_GUILD* GetGuild(int aIndex);
	void CleanUser();
	void ClearUser();
	void CleanGuild();
	void ClearGuild();
	void CheckUser();
	int GetUserCount();
	int GetGuildCount();
	bool GetUserRespawnLocation(LPOBJ lpObj,int* gate,int* map,int* x,int* y,int* dir,int* level);
	void UserDieProc(LPOBJ lpObj,LPOBJ lpTarget);
	void NoticeSendToAll(int type,char* message,...);
	void CalcRank();
	void StartGvG();
	void SendTime(int aIndex, int Time, int State);
	void SetNPC();
	void RefundEntryFeeOne(int aIndex, const char* reason);
	void RefundEntryFeeAll(const char* reason);

private:
	int m_State;
	int m_RemainTime;
	int m_StandTime;
	int m_CloseTime;
	int m_TickCount;
	int m_WarningTime;
	int m_EventTime;
	int EnterEnabled;
	int AlarmMinSave;
	int AlarmMinLeft;
	int TargetTime;

	int m_Enable;
	int m_NPC;
	int m_NPCMap;
	int m_NPCX;
	int m_NPCY;
	int m_NPCDir;

	int Winner;
	int TotalPlayer;

	int ReqItemCount;
	int ReqItemIndex;
	int ReqItemLevel;
	int EventMap;
	int WaitingGate;
	int StartGate;
	int MinLevel;
	int MaxLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;
	int MaxGHRS;
	int MaxGHLV;

	int Coin1;
	int Coin2;
	int Coin3;
	int ItemBonus;
	int BagKill;

	GVG_EVENT_GUILD Guild[MAX_GVGEVENT_GUILD];
	GVG_EVENT_USER User[MAX_GVGEVENT_USER];
	std::vector<GVG_TIME> m_GVGStartTime;
	// Phi tham gia

	int PhiWcoin;
	int PhiWcoinP;
	int PhiGp;
	int ThuePhi;
	int UserCount;

	int m_RefundAllDone; // 0/1: đã chạy refund-all trong kỳ này chư
}; 
extern CGvGEvent gGvGEvent;
#endif
