#pragma once
#if GPK
#include "Protocol.h"

#define MAX_GPK_USER 100

enum eGreatPKState
{
	GREATPK_STATE_BLANK = 0,
	GREATPK_STATE_EMPTY = 1,
	GREATPK_STATE_STAND = 2,
	GREATPK_STATE_START = 3,
	GREATPK_STATE_CLEAN = 4,
};

struct AFKPKCheck
{
	int X;
	int Y;
	int WarningCount;
	DWORD LastMoveTime;
};

struct PMSG_GPK_CUSTOM
{
	PSBMSG_HEAD h;
	DWORD TimeCount;
	int Map;
	int State;
	int Giet;
	int Chet;
};

struct GPK_EVENT_START_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct GPK_EVENT_USER
{
	void Reset() // OK
	{
		this->Index = -1;
		this->Available = false;
		this->Kills = 0;
		this->Deaths = 0;
		this->Rank = 0;
	}

	int Index;
	bool Available;
	int Kills;
	int Deaths;
	int Rank;
};

struct GPK_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct MESSAGE_INFO_GREATPK
{
	int Index;
	char Message[256];
};

struct PMSG_COUNTLIST_GPK
{
	PSWMSG_HEAD header;
	int Count;
	BYTE OpenBXHWindow;
};

struct GPK_BXH
{
	char Name[11];
	int Kill;
	int Team;
};


class CGreatPK
{
public:
	CGreatPK();
	virtual ~CGreatPK();
	void Init();
	void Clear();
	void Load(char * FilePath);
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
	bool CheckPlayerJoined(LPOBJ lpObj,LPOBJ lpTarget);

	bool AddUser(int aIndex);
	bool DelUser(int aIndex);
	GPK_EVENT_USER* GetUser(int aIndex);
	void CleanUser();
	void ClearUser();
	void CheckUser();
	int GetUserCount();
	bool GetUserRespawnLocation(LPOBJ lpObj,int* gate,int* map,int* x,int* y,int* dir,int* level);
	int ReturnMaxReset();
	void UserDieProc(LPOBJ lpObj,LPOBJ lpTarget);
	void NoticeSendToAll(int type,char* message,...);
	void StartTM();
	void SetNPC();


	int TotalPlayer;
	int m_RemainTime;
	int m_State;
	int m_EventTime;
	int m_GPKAFK;
	int m_GPKAFKTime;
	int m_GPKEnable;
	int m_GPKMinUsers;
	int m_GPKMaxUsers;
	int m_GPKNPC;
	int m_GPKNPCMap;
	int m_GPKNPCX;
	int m_GPKNPCY;
	int m_GPKNPCDir;
	void CGOpenWindowNPC(XULY_CGPACKET1* aRecv, int aIndex);
	void SendTimeEventAll(int time, int State);
	void CalcUserRank();
	void SendBXHVeClient();
	void CGreatPK::CheckAFKUsers();
	int EventMap;
private:


//	int m_State;
	//int m_RemainTime;
	int m_StandTime;
	int m_CloseTime;
	int m_TickCount;
	int m_WarningTime;
	//int m_EventTime;
	int EnterEnabled;
	int AlarmMinSave;
	int AlarmMinLeft;
	int TargetTime;
	void ClearConfigCache();
;


	
	int WaitingGate;
	int EventGate;
	int SetSkin;
	//=== Yeu Cau
	int ReqZen;
	int ReqWC;
	int ReqWP;
	int ReqGP;
	int ReqItemIndex;
	int ReqItemLevel;
	int ReqItemCount;
	int MinLevel;
	int MaxLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;

	int BonusKill[3];
	int ItemBag;

	int Coin1[3];
	int Coin2[3];
	int Coin3[3];
	int Bag[3];
	int mIndexRank[10];

	AFKPKCheck AfkUser[MAX_GPK_USER];
	GPK_EVENT_USER User[MAX_GPK_USER];
	std::vector<GPK_TIME> m_GPKStartTime;
	//===Mess
	std::map<int, MESSAGE_INFO_GREATPK> m_MessageInfoBP;
	char* GetMessage(int index);
}; 
extern CGreatPK gGreatPK;
#endif