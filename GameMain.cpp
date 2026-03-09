#include "stdafx.h"
#include "GameMain.h"
#include "BattleSoccerManager.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "ESProtocol.h"
#include "HackCheck.h"
#include "JSProtocol.h"
#include "MasterSkillTree.h"
#include "MonsterAI.h"
#include "MonsterManager.h"
#include "ObjectManager.h"
#include "Protect.h"
#include "QueueTimer.h"
#include "ServerInfo.h"
#include "SocketManagerUdp.h"
#include "ThemidaSDK.h"
#include "User.h"
#include "Util.h"
#include "Fruit.h"
#include "BotBuffer.h"
#include "CustomGHRS.h"
#include "Monster.h"
#include "IGMU_ChienTruongCo.h"
#include "IGMU_OfflineMode.h"
#include "ItemManager.h"
#if(ANTIHACKGGNEW)
#include "APIGameGuard.h"
#endif
#include "IGMU_autohp.h"

bool IsMeAuth = false;
CConnection gJoinServerConnection;
CConnection gDataServerConnection;
DWORD g_dwLastDupeScanTick = 0;

void GameMainInit(HWND hwnd) // OK
{
	if (CreateMutex(0, 0, gServerInfo.m_ServerMutex) == 0 || GetLastError() == ERROR_ALREADY_EXISTS)
	{
		ErrorMessageBox("ServerCode is duplicated \n Could not open GameServer");
		return;
	}

	PROTECT_START;

	gObjInit();

	InitHackCheck();

	InitBattleSoccer();

	gGameServerLogOut = 0;

	gGameServerDisconnect = 0;

	gServerInfo.ReadInit();

	//gCommandManager.Init();

	gObjSetExperienceTable();

	gFruit.Init();

	gMonsterManager.SetMonsterData();

	gProtect.StartAPIProtectionThread();
	gProtect.StartHeartbeatThread();



	//gBankJewelSyncScheduler.Init();


#if(GAMESERVER_UPDATE>=401)

	gMasterSkillTree.SetMasterLevelExperienceTable();

#endif

	gJoinServerConnection.Init(hwnd, JoinServerProtocolCore);

	gDataServerConnection.Init(hwnd, DataServerProtocolCore);

#if(ANTIHACKGGNEW)
	//===XShield
	XShieldServerInit(hwnd);
#endif
	PROTECT_FINAL;

#if (GHRS_TOP1_NEW)
	IsMeAuth = true;
	srand(time(0));
	gCustomGHRS.serverStart = true;

#endif
	/*if (strcmp(gServerInfo.m_CustomerName, "IGMUTEST") == 0)
	{
		OpenWebsiteNews();
	}*/
	
}

void ConnectServerInfoSend() // OK
{
	PROTECT_START;

	SDHP_GAME_SERVER_LIVE_SEND pMsg;

	memset(&pMsg, 0, sizeof(pMsg)); // 3) clear rác/padding

	pMsg.header.set(0x01, sizeof(pMsg));

	pMsg.UserCount = (WORD)gObjTotalUser;

	pMsg.AccountCount = 0;

	pMsg.PCPointCount = 0;



	pMsg.UserTotal = (BYTE)((gObjTotalUser == 0) ? 0 : ((gObjTotalUser * 100) / gServerInfo.m_ServerMaxUserNumber));

	WORD maxUser = (WORD)gServerInfo.m_ServerMaxUserNumber;
	WORD ServerCode = (WORD)gServerInfo.m_ServerCode;

	/*if (strcmp(gServerInfo.m_CustomerName, "IGMUTEST") == 0)
	{
		maxUser = (WORD)gProtect.GetSafeMaxUser();
		ServerCode = 0;
	}*/

	pMsg.ServerCode = ServerCode;

	pMsg.MaxUserCount = maxUser;


	gSocketManagerUdp.DataSend((BYTE*)&pMsg, pMsg.header.size);

	PROTECT_FINAL;
}

bool JoinServerConnect(DWORD wMsg) // OK
{
	if (gJoinServerConnection.Connect(gServerInfo.m_JoinServerAddress, (WORD)gServerInfo.m_JoinServerPort, wMsg) == 0)
	{
		return 0;
	}

	GJServerInfoSend();
	return 1;
}

bool DataServerConnect(DWORD wMsg) // OK
{
	if (gDataServerConnection.Connect(gServerInfo.m_DataServerAddress, (WORD)gServerInfo.m_DataServerPort, wMsg) == 0)
	{
		return 0;
	}

	GDServerInfoSend();
	return 1;
}

bool JoinServerReconnect(HWND hwnd, DWORD wMsg) // OK
{
	if (gJoinServerConnection.CheckState() == 0)
	{
		gJoinServerConnection.Init(hwnd, JoinServerProtocolCore);
		return JoinServerConnect(wMsg);
	}

	return 1;
}

bool DataServerReconnect(HWND hwnd, DWORD wMsg) // OK
{
	if (gDataServerConnection.CheckState() == 0)
	{
		gDataServerConnection.Init(hwnd, DataServerProtocolCore);
		return DataServerConnect(wMsg);
	}

	return 1;
}

void JoinServerMsgProc(WPARAM wParam, LPARAM lParam) // OK
{
	switch (LOWORD(lParam))
	{
	case FD_READ:
		gJoinServerConnection.DataRecv();
		break;
	case FD_WRITE:
		gJoinServerConnection.DataSendEx();
		break;
	case FD_CLOSE:
		gJoinServerConnection.Disconnect();
		gObjAllDisconnect();
		break;
	}
}

void DataServerMsgProc(WPARAM wParam, LPARAM lParam) // OK
{
	switch (LOWORD(lParam))
	{
	case FD_READ:
		gDataServerConnection.DataRecv();
		break;
	case FD_WRITE:
		gDataServerConnection.DataSendEx();
		break;
	case FD_CLOSE:
		gDataServerConnection.Disconnect();
		gObjAllDisconnect();
		break;
	}
}

#include "IGMU_CustomItemBank.h"
#include "Log.h"
#include "ItemLevel.h"
static std::map<int, BANK_PENDING_WD> g_BankPendingWD; // key=aIndex
static std::map<int, int> g_BankPendingCreatedOK; // key=aIndex, value=đã tạo thành công bao nhiêu item
static CCriticalSection g_csBankPending;


void CALLBACK QueueTimerCallback(PVOID lpParameter, BOOLEAN TimerOrWaitFired) // OK
{
	PROTECT_START

		static CCriticalSection critical;

	critical.lock();

	switch (((int)lpParameter))
	{
	case QUEUE_TIMER_MONSTER:
		gAUTOHP.MainProc();
		gObjectManager.ObjectMonsterAndMsgProc();
		break;
	case QUEUE_TIMER_MONSTER_MOVE:
		gObjectManager.ObjectMoveProc();
		break;
	case QUEUE_TIMER_MONSTER_AI:
		CMonsterAI::MonsterAIProc();
		break;
	case QUEUE_TIMER_MONSTER_AI_MOVE:
		CMonsterAI::MonsterMoveProc();
		break;
#if XTRarityExl
	case QUEUE_TIMER_300:
		gItemManager.ProcessItemLockQueue();
		break;
#endif
	case QUEUE_TIMER_EVENT:
		gObjEventRunProc();
#if (ISPREMIUN != 3)
		gProtect.StartAuth(AUTH_SERVER_TYPE_S6_GAME_SERVER); //Them cai nay de check sau khi run
		if (!gProtect.GetSatus())
		{
			gObjAllLogOut();
		}
		if (strcmp(gServerInfo.m_CustomerName, "IGMUTEST") == 0)
		{
			if (gObjTotalUser > (WORD)gProtect.GetSafeMaxUser())
			{
				LogAdd(LOG_RED, "Max User Lic Demo - LogoutAll");

				gObjAllLogOut();
				//ExitProcess(1);
			}
		}
#endif
		break;
	case QUEUE_TIMER_VIEWPORT:
		gObjViewportProc();

		for (int n = 0; n < MAX_OBJECT_MONSTER; n++)
		{
#if FIXDAME
			if (gObj[n].Type == OBJECT_MONSTER)
			{
				gMonter.RemoveOfflinePlayersDamageForBoss(&gObj[n]);
			}

#endif
		}

		// ==========================================================
		// PHƯƠNG ÁN A: XỬ LÝ PENDING BANK 1 LẦN / TICK (KHÔNG LỒNG USER LOOP)
		// ==========================================================
		{
			DWORD now = GetTickCount();

			g_csBankPending.lock();

			for (std::map<int, BANK_PENDING_WD>::iterator it = g_BankPendingWD.begin();
				it != g_BankPendingWD.end(); )
			{
				int aIndex = it->first;
				BANK_PENDING_WD& wd = it->second;

				// pending không active thì clear luôn cho sạch
				if (wd.Active == 0)
				{
					g_BankPendingCreatedOK.erase(aIndex);
					it = g_BankPendingWD.erase(it);
					continue;
				}

				// quá 10s chưa tạo xong => timeout rollback
				if ((now - wd.Tick) > 10000)
				{
					int createdOK = 0;
					std::map<int, int>::iterator itOK = g_BankPendingCreatedOK.find(aIndex);
					if (itOK != g_BankPendingCreatedOK.end())
					{
						createdOK = itOK->second;
					}

					int remain = wd.CreateCount - createdOK;
					if (remain < 1) remain = 1;

					int refund = remain * gBCustomItemBank.Bank_GetUnitsPerItem(wd);

					// Chỉ rollback nếu aIndex còn hợp lệ & đúng user
					if (aIndex >= OBJECT_START_USER && aIndex < MAX_OBJECT &&
						gObjIsConnected(aIndex) && gObj[aIndex].Type == OBJECT_USER)
					{
						LPOBJ lpObj = &gObj[aIndex];

						gLog.Output(LOG_BANK_JEWEL,
							"[NGAN_HANG][TIMEOUT] TaiKhoan=%s NhanVat=%s | Qua 10 giay chua tao xong -> Hoan lai bank | DaTao=%d/%d | Hoan=%d (donvi) | Item=%s (%d:%d)",
							lpObj->Account, lpObj->Name,
							createdOK, wd.CreateCount,
							refund,
							gItemLevel.GetItemName(wd.MakeItemIndex, wd.MakeItemLevel),
							wd.MakeItemIndex, wd.MakeItemLevel);

						gBCustomItemBank.CongTruBank(aIndex, wd.MakeItemIndex, wd.MakeItemLevel, refund);
						gBCustomItemBank.GSSendDSSaveDataUser(aIndex, 6020);
					}
					else
					{
						// Index không còn là user hợp lệ -> không được refund vào nhầm người
						gLog.Output(LOG_HACK,
							"[NGAN_HANG][TIMEOUT][DROP_PENDING] aIndex=%d | Mất kết nối/không hợp lệ -> XÓA pending để tránh hoàn nhầm | Item=%d:%d CreateCount=%d CreatedOK=%d Refund=%d",
							aIndex, wd.MakeItemIndex, wd.MakeItemLevel, wd.CreateCount, createdOK, refund);
					}

					g_BankPendingCreatedOK.erase(aIndex);
					it = g_BankPendingWD.erase(it);
					continue;
				}

				++it;
			}

			g_csBankPending.unlock();
		}
		// ==========================================================


		for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
		{
#if(OFFLINE_MODE==TRUE)
			g_OfflineMode.PickUP(n);
			g_OfflineMode.regresar(n);
#endif


			if (gObj[n].Type != OBJECT_USER)
			{
				continue;
			}


#if(CHIEN_TRUONG_CO)
			gChienTruongCo.CheckTimeInCTC(n); //Check Time CTC
#endif

#if(HONCHIENCLASS == 1) // ok
			g_Survivor.TimePkEvent(n);
#endif

			//===Fake
#if USE_FAKE_ONLINE == TRUE
			s_FakeOnline.NhatItem(n);
			s_FakeOnline.QuayLaiToaDoGoc(n);
#endif
		}
		break;
	case QUEUE_TIMER_FIRST:
		gObjFirstProc();
		break;
	case QUEUE_TIMER_CLOSE:
		gObjCloseProc();
		break;
	case QUEUE_TIMER_MATH_AUTHENTICATOR:
		gObjMathAuthenticatorProc();

		break;
	case QUEUE_TIMER_ACCOUNT_LEVEL:
		gObjAccountLevelProc();

	/*	if (gServerInfo.DupeScanEnable && GetTickCount() - g_dwLastDupeScanTick >= gServerInfo.DupeScanIntervalMs)
		{
			gItemManager.ScanDuplicateSerials();
			g_dwLastDupeScanTick = GetTickCount();
		}*/

		break;
	case QUEUE_TIMER_PICK_COMMAND:
		gObjPickProc();
		break;
#if(PROTECT_STATE==0)
	case QUEUE_TIMER_AUTH_COMMAND:
		gObjAuthProc();
		break;
#endif // PROTECT_STATE
	}

	critical.unlock();

	//gBankJewelSyncScheduler.Process();

	PROTECT_FINAL
}
void OpenWebsiteNews()
{
	ShellExecuteA(
		NULL,
		"open",
		"https://update.IGMU.com/",
		NULL,
		NULL,
		SW_SHOWNORMAL
	);
}