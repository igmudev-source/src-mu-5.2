#pragma once
#include "Protocol.h"

struct cDR_User
{
	int Index;
	int aIndex;
	int mDay;
	BYTE State[31];
};

struct SDHP_DAILY_REWARD_INFO_RECV
{
	PWMSG_HEAD header; // C2:04
	WORD index;
	int  result;
	char acc[11];
	char name[11];
	BYTE Status[31];
};

struct PMSG_DAILY_REWARD_RECV
{
	PBMSG_HEAD2_Origin h;
	BYTE Type;
	int  Value;
};

struct PMSG_DAILY_REWARD_USER_INFO_SEND
{
	PBMSG_HEAD2_Origin h;
	BYTE MaxDay;
	BYTE CurDay;
	BYTE FWday;
	BYTE State[31];
	DWORD Timer;
};

struct PMSG_DAILY_REWARD_DAY_INFO_SEND
{
	PBMSG_HEAD2_Origin h;
	short Day;
	short Type;
	int Dur;
	int Level;
	int Lock;
	BYTE Item[12];
	int  PeriodTime;
	int Wcoin;
	int Zen;
	int Cost;
	char Text[100];
	int CostMUC;
	int DiemHD;
	int Power;
};

struct cDR_Config
{
	short Day;
	short Item;
	int Level;
	BYTE Op1;
	BYTE Op2;
	BYTE Op3;
	int Dur;
	int Ex;
	int Anc;
	BYTE Sk[5];
	BYTE Skbonus;
	DWORD Expire;
	int Lock;

	int	 Wcoin;
	int  Zen;
	int  PhiBuWC;
	int  NeedDay;
	char Text[100];
	int  DiemHD;
	int  Power;
};

class cDailyReward
{
public:
	cDailyReward();
	~cDailyReward();
	void Read(char* path);
	void LoadXML(const char* path);
	void OnSecondProc(int aIndex);
	void CharZero(int aIndex);
	void DGDailyInfo(LPBYTE buf);
	void GDDailySave(int aIndex,int Type = 0);
	void CGRequest(BYTE* a, int aIndex);
	void GCDailyUserInfo(int aIndex);
	void GCDailyInfo(int day, int aIndex);
	void OnRequestInfo(int aIndex);
	void OnRequestRecvGift(int day, int aIndex);
	void ItemByteConvert(BYTE* lpMsg, int day);
	cDR_Config* GetInfo(int day);
	bool cDailyReward::IsItemAlreadyReceived(int aIndex, int day);
	//bool cDailyReward::DeductCurrency(LPOBJ lpObj, int zen, int wc);
private:
	/*cDR_User Users[MAX_OBJECT_USER];*/
	cDR_User* FindUserByAIndex(int aIndex);

	std::map<int, cDR_User> Users;


	std::map<int, cDR_Config> m_Configs;
};

extern cDailyReward DailyReward;