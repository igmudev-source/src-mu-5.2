#pragma once
#if(XT_EventGuildPvP)
#include "User.h"
#include "Protocol.h"
#include <iostream>
#include <map>
#include <vector>
#include <algorithm>

#pragma pack(push,1)

class XTGuildPvP
{
	enum eTimeState
	{
		EVENT_STATE_BLANK = 0,
		EVENT_STATE_EMPTY = 1,
		EVENT_STATE_STAND = 2, //Dang Ky
		EVENT_STATE_START = 3, //War
		EVENT_STATE_CLEAN = 4,
	};
	struct TIME
	{
		int Year;
		int Month;
		int Day;
		int DayOfWeek;
		int Hour;
		int Minute;
		int Second;
	};

	struct MESSAGE_INFO
	{
		int Index;
		char Message[256];
	};

	struct DataTeamThamGia
	{
		int GuildNumber;
		char GuildName[16];
		int DiemKill;
		int Team;
	};

	struct EVENT_USER
	{
		int Index;
		bool Available;
		int Team;
		int Gate;
		int Kills;
		int Deaths;
		int Rank;
	};
	struct EVENT_POS
	{
		int Team;
		int PosX;
		int PosY;
		int PosTX;
		int PosTY;
	};
	//==Protocol send
	enum TypeDataSend
	{
		eSendInfoNPCJoin = 0x01,
		eSendTime = 0x02,
		eSendBXHKill = 0x03,
		eSendInfoUser = 0x04,
		eSendInfoTeamPvP = 0x05,
	};
	struct DATA_BXH_KILL
	{
		char Name[11];
		int Kill;
		int Team;
	};

	struct PMSG_COUNTLIST_GUILDPVP
	{
		PSWMSG_HEAD header;
		int Count;
		BYTE TypeSend;
	};

	struct DATA_INFOTEAMPVP_SEND
	{
		char GuildName[11];
		BYTE GuildMark[32];
		DWORD TongPoint;
		BYTE Team;
	};

	struct DATA_TIME_SEND
	{
		short Map;
		DWORD TimeCount;
		DWORD State;
	};
	struct DATA_INFOUSER_SEND
	{
		int Team;
		int Kills;
		int Deaths;
		int Rank;
	};

	struct XULY_CGPACKET
	{
		PSBMSG_HEAD header; // C3:F3:03
		DWORD ThaoTac;

	};
	//===Boss Bonus
	struct DATA_BOSS_BONUS
	{
		int MonterID;
		int PosX;
		int PosY;
		int Range;
		int BonusKill;
		int WC;
		int WP;
		int GP;
		int EventItemBag;
		int aIndex; //Cache aIndex;
	};

public:
	XTGuildPvP();
	virtual ~XTGuildPvP();
	void Init();
	void Load(char* FilePath);
	void MainProc();
	void ProcState_EMPTY();
	void ProcState_STAND();
	void ProcState_START();
	void ProcState_CLEAN();
	void SetState(int state);
	void SetState_EMPTY();
	void SetState_STAND();
	void SetState_START();
	void SetState_CLEAN();
	void CheckSync();
	int GetState();

	bool Dialog(LPOBJ lpObj, LPOBJ lpNpc);

	int m_RemainTime;
	int m_State;
	int m_EventTime;
	void CGOpenWindowNPC(BYTE* aRecv, int aIndex);
	bool XTGuildPvP::CheckPlayerJoined(LPOBJ lpObj, LPOBJ lpTarget);
	void XTGuildPvP::UserDieProc(LPOBJ lpObj, LPOBJ lpTarget);
	bool XTGuildPvP::GetUserRespawnLocation(LPOBJ lpObj, int* gate, int* map, int* x, int* y, int* dir, int* level);
	bool XTGuildPvP::CheckEnteredUser(int aIndex);
	bool DelUser(int aIndex);
	bool XTGuildPvP::CheckAttackEvent(int aIndex);
	void StartEvent();

	bool XTGuildPvP::MonsterKill(int aIndexMonster, int aIndexUser);

	// ==== Center Control ====
	int CenterEnable;
	int CenterPosX;
	int CenterPosY;
	int CenterPosTX;
	int CenterPosTY;
	int CenterPointPerPlayer;
	int CenterMaxPlayerCount;
	bool CheckInCenter(int aIndex);
private:
	void XoaDataEvent();
	int m_Enable;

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


	std::vector<TIME> m_StartTime;
	//===Mess
	std::map<int, MESSAGE_INFO> m_MessageInfo;
	char* GetMessage(int index);

	int aIndexNPC;
	int m_NPC;
	int m_NPCMap;
	int m_NPCX;
	int m_NPCY;
	int m_NPCDir;


	int EventMap;
	int ActiveTeam;
	int GuildMinPlayer;
	int WaitingGate;
	int TeamGate[4];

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
	int BonusEventItemBag;

	int Coin1;
	int Coin2;
	int Coin3;
	int MinSkill;
	int EventItemBag;

	int Coin1L;
	int Coin2L;
	int Coin3L;
	int MinSkillL;
	int EventItemBagL;

	int CountTeam;



	bool AddMob(int aIndex, int Class, int Map, int PosX, int PosY, int Dir = 99);

	std::map<int, DataTeamThamGia> mDataGuildPvP;
	std::map<int, EVENT_USER> mDataUserGuildPvP;
	std::vector<EVENT_USER> mDataTop10Kill;
	std::map<int, EVENT_POS> mDataPostEvent;

	bool AddUser(int aIndex, int TeamNumber);

	EVENT_USER* GetUser(int aIndex);
	DataTeamThamGia* GetTopTeamWin();
	bool CheckThamGiaEvent(LPOBJ lpObj);
	bool CheckEnterEnabled(LPOBJ lpObj);
	bool CheckReqItems(LPOBJ lpObj);

	void NoticeSendToAll(int type, char* message, ...);
	void MoveToGateStart();
	void SendTimeEventAll(int time, int State, int aIndex = -1);
	void SendInfoKillUser(int aIndex);
	void SendInfoTeamPvP(int aIndex = -1);
	void CongDiemTeam(int TeamNumber, int Point = 1);
	void CalcUserRank();
	void SendBXHVeClient();
	void CheckUser();
	bool CheckXYTeam(int TeamNumber, int aIndex);
	bool CheckViTriTeam(int TeamNumber, int aIndex);


	std::vector<DATA_BOSS_BONUS> mBoss_Bonus;
	void XTGuildPvP::AddBossBonus();
	void XTGuildPvP::ClearBossBonus();
};
#pragma pack(pop)

extern XTGuildPvP gXTGuildPvP;
#endif