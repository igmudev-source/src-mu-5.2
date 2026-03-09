// Helper.h: interface for the CHelper class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "Protocol.h"

#define MAX_HELPER_STAGE 5

//**********************************************//
//************ Client -> GameServer ************//
//**********************************************//

struct PMSG_HELPER_DATA_RECV
{
	PWMSG_HEAD header; // C1:AE
	BYTE result;
	BYTE data[256];
};

struct PMSG_HELPER_START_RECV
{
	PSBMSG_HEAD header; // C1:BF:51
	BYTE type;
};

//**********************************************//
//************ GameServer -> Client ************//
//**********************************************//

struct PMSG_HELPER_DATA_SEND
{
	PWMSG_HEAD header; // C1:AE
	BYTE result;
	BYTE data[256];
};

struct PMSG_HELPER_START_SEND
{
	PSBMSG_HEAD header; // C1:BF:51
	DWORD time;
	DWORD money;
	BYTE result;
};

//**********************************************//
//********** DataServer -> GameServer **********//
//**********************************************//

struct SDHP_HELPER_DATA_RECV
{
	PSWMSG_HEAD header; // C1:17:00
	WORD index;
	char account[11];
	char name[11];
	BYTE result;
	BYTE data[256];
};

//**********************************************//
//********** GameServer -> DataServer **********//
//**********************************************//

struct SDHP_HELPER_DATA_SEND
{
	PSBMSG_HEAD header; // C1:17:00
	WORD index;
	char account[11];
	char name[11];
};

struct SDHP_HELPER_DATA_SAVE_SEND
{
	PSWMSG_HEAD header; // C1:17:30
	WORD index;
	char account[11];
	char name[11];
	BYTE data[256];
};

//**********************************************//
//**********************************************//
//**********************************************//
#if(CB_AddOnMuHelper)

struct AddOnMuHelperDataSend
{
	PSBMSG_HEAD header; // C3:F3:03
	BYTE data[58];

};
struct MuHelperFindPos
{
	PSBMSG_HEAD header; // C3:F3:03
	BYTE X;
	BYTE Y;

};
enum StateAutoTrain {
	eNONE = 0x0,
	eActiveAuto = 0x1,
	eStateMove = 0x2,
	eStatePK = 0x3,
};
#endif
class CHelper
{
public:
	CHelper();
	virtual ~CHelper();
	void MainProc();
	void DisableHelper(LPOBJ lpObj);
	void CGHelperDataRecv(PMSG_HELPER_DATA_RECV* lpMsg,int aIndex);
	void CGHelperStartRecv(PMSG_HELPER_START_RECV* lpMsg,int aIndex);
	void GCHelperStartSend(int aIndex,int time,int money,int result);
	void DGHelperDataRecv(SDHP_HELPER_DATA_RECV* lpMsg);
	void GDHelperDataSend(int aIndex);
	void GDHelperDataSaveSend(int aIndex,BYTE* data);
#if(CB_AddOnMuHelper)
	void CBAddOnHelperGetData(int aIndex);
	void CBAddOnHelperSaveData(int aIndex, BYTE* data);
	void CBAddOnHelperDataRecv(SDHP_HELPER_DATA_RECV* lpMsg);
	bool CHelper::CheckActiveAutoHelper(int aIndex);
#endif
};

extern CHelper gHelper;
