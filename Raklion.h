// Raklion.h: interface for the CRaklion class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "RaklionBattleOfSelupan.h"
#include "User.h"

#define RAKLION_STATE_IDLE 0
#define RAKLION_STATE_NOTIFY1 1
#define RAKLION_STATE_STANDBY 2
#define RAKLION_STATE_NOTIFY2 3
#define RAKLION_STATE_READY 4
#define RAKLION_STATE_START_BATTLE 5
#define RAKLION_STATE_NOTIFY3 6
#define RAKLION_STATE_CLOSE_DOOR 7
#define RAKLION_STATE_ALL_USER_DIE 8
#define RAKLION_STATE_NOTIFY4 9
#define RAKLION_STATE_END 10



enum eHangNhenState
{
	NHEN_STATE_TRONG = 0,
	NHEN_STATE_CHO = 1,
	NHEN_STATE_BATDAU = 2,
	NHEN_STATE_THATRUNG = 3,
	NHEN_STATE_THANHEN = 4,
};


struct HANG_NHEN_TIME
{
	int Year;
	int Month;
	int Day;
	int DayOfWeek;
	int Hour;
	int Minute;
	int Second;
};

struct MESSAGE_INFO_NHEN
{
	int Index;
	char Message[256];
};


class CRaklion
{
public:
	CRaklion();
	virtual ~CRaklion();
	void ClearData();
	void Load(char* path);
	void MainProc();
	void ProcState_IDLE();
	void ProcState_NOTIFY1();
	void ProcState_STANDBY();
	void ProcState_NOTIFY2();
	void ProcState_READY();
	void ProcState_START_BATTLE();
	void ProcState_NOTIFY3();
	void ProcState_CLOSE_DOOR();
	void ProcState_ALL_USER_DIE();
	void ProcState_NOTIFY4();
	void ProcState_END();
	void SetState(int state);
	void SetState_IDLE();
	void SetState_NOTIFY1();
	void SetState_STANDBY();
	void SetState_NOTIFY2();
	void SetState_READY();
	void SetState_START_BATTLE();
	void SetState_NOTIFY3();
	void SetState_CLOSE_DOOR();
	void SetState_ALL_USER_DIE();
	void SetState_NOTIFY4();
	void SetState_END();
	void SetRaklionState(int state);
	void SetRaklionDetailState(int state);
	void SetRaklionEnable(int enable);
	void SelupanDie(int index);
	void RaklionMonsterDieProc(LPOBJ lpObj, LPOBJ lpTarget);
	bool BossEggRegen();
	bool BossEggDie();
	void BossEggRegenAll();
	void BossEggDeleteAll();
	int IsRaklionEnable();
	int GetRaklionState();
	int GetRaklionDetailState();
	int GetBossEggCount();
	void StartBossNhen();
	void ProcState_TRONG();
	void ProcState_CHO();
	void ProcState_BATDAU();
	void ProcState_THATRUNG();
	void ProcState_THANHEN();

	void SetState_THANHEN();
	void SetState_THATRUNG();
	void SetState_BATDAU();
	void SetState_TRONG();
	void SetState_CHO();
	void Init();
	void CheckSync();
	std::vector<HANG_NHEN_TIME> m_HangNhenTime;
	int m_RemainTime;
	int m_TargetTime;
	int m_State;
	int m_TickCount;
	int m_WarningTime;
	int m_EventTime;
	int MinutesLeft;
	int m_Enabled;
	int m_Active;
	int m_Delay;
	std::map<int, MESSAGE_INFO_NHEN> m_MessageInfoBP;
	char* GetMessage(int index);
private:
	int m_RaklionState;
	int m_IsSucccess;
	int m_IsComplete;
	int m_AppearanceMSec;
	int m_BossZoneCloseMSec;
	int m_BossZoneOpenMSec;
	int m_FileDataLoad;
	int m_AppearanceDelay;
	int m_BossZoneCloseDelay;
	int m_BossZoneOpenDelay;
	int m_BossEggHalf;
	int m_BossEggMax;
	CRaklionBattleOfSelupan m_RaklionBattleOfSelupan;
	int m_BossEggHalfChecked;
	int m_BossEggCount;
	int m_BossEggCountTotal;
};

extern CRaklion gRaklion;
