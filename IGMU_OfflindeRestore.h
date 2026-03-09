#pragma once
#if(OfflineRestore)
#include "User.h"
#include <fstream>
#include <windows.h>
#include <winsock2.h>
#include <mswSock.h>
#include <commctrl.h>
#include <iostream>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <map>
#include <vector>
#include <queue>
#include <random>
#include <Rpc.h>
#include <algorithm>
#include <string>
#include <atltime.h>
#include <dbghelp.h>
#include <Psapi.h>
#include <iostream>
#include <iomanip>
#include <sstream>

struct OfflineMode_Data
{
	DWORD	HuntingRange;
	BYTE	RecoveryPotionOn;
	BYTE	RecoveryPotionPercent;
	BYTE	RecoveryHealOn;			//-> CLASS_ELF
	BYTE	RecoveryHealPercent;	//-> CLASS_ELF
	BYTE	RecoveryDrainOn;		//-> CLASS_SUMMONER
	BYTE	RecoveryDrainPercent;	//-> CLASS_SUMMONER
	BYTE	DistanceLongOn;
	BYTE	DistanceReturnOn;
	DWORD	DistanceMin;
	DWORD	SkillBasicID;
	BYTE	ComboOn;				//-> CLASS_KNIGHT
	BYTE	PartyModeOn;
	BYTE	PartyModeHealOn;		//-> CLASS_ELF
	BYTE	PartyModeHealPercent;	//-> CLASS_ELF
	BYTE	PartyModeBuffOn;
	BYTE	BuffOn;
	DWORD	BuffSkill[3];
	DWORD	ObtainRange;
	BYTE	ObtainRepairOn;
	BYTE	ObtainPickNear;
	BYTE	ObtainPickSelected;
	BYTE	ObtainPickJewels;
	BYTE	ObtainPickAncient;
	BYTE	ObtainPickMoney;
	BYTE	ObtainPickExcellent;
};
struct OFFATTACK_DATA
{
	char Account[11];
	char Password[11];
	char Name[11];
	char IP[16];
	OfflineMode_Data  OfflineModeData;
};
class OfflindeRestore
{
public:
	OfflindeRestore();
	virtual ~OfflindeRestore();
	void OfflindeRestore::LoadData();
	void RestoreOffline();
	OFFATTACK_DATA* GetOffAttackInfo(LPOBJ lpObj);
	OFFATTACK_DATA* GetOffAttackInfoByAccount(LPOBJ lpObj);
	void SetOfflineModeData(LPOBJ lpObj);
	void AddToList(LPOBJ lpObj);
	void DelFromList(char* account);
	void OfflindeRestore::WriteToFile();
	std::map<std::string, OFFATTACK_DATA> m_Data;
	int AccountsRestored;

};

extern OfflindeRestore gOfflindeRestore;
#endif