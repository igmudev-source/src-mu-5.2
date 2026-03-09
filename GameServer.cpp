#include "stdafx.h"
#include "Resource.h"
#include "BloodCastle.h"
#include "CastleDeep.h"
#include "CastleSiege.h"
#include "ChaosCastle.h"
#include "Crywolf.h"
#include "CustomArena.h"
#include "CustomEventDrop.h"
#include "CustomOnlineLottery.h"
#include "CustomQuiz.h"
#include "DevilSquare.h"
#include "EventGvG.h"
#include "GameServer.h"
#include "GameMain.h"
#include "IllusionTemple.h"
#include "InvasionManager.h"
#include "JSProtocol.h"
#include "Message.h"
#include "MiniDump.h"
#include "Notice.h"
#include "Protect.h"
#include "QueueTimer.h"
#include "ServerDisplayer.h"
#include "ServerInfo.h"
#include "SocketManager.h"
#include "SocketManagerUdp.h"
#include "ThemidaSDK.h"
#include "Util.h"
#include "ReiDoMU.h"
#include "EventFindPath.h"
#include "Path.h"
#include "Raklion.h"
#include "IGMU_EventThanMa.h"
#include "IGMU_GreatPK.h"
#include "IGMU_CTCMini.h"
#include "IGMU_OfflineMode.h"
#include "CustomStore.h"
#include "CustomAttack.h"
#if(ANTIHACKGGNEW)
#include "APIGameGuard.h"
#endif
#include "IGMU_LorenWar.h"

HWND hWnd;
HINSTANCE hInst;
TCHAR szTitle[MAX_LOADSTRING];
TCHAR szWindowClass[MAX_LOADSTRING];

static volatile bool g_BankFreezeForShutdown = false;

int APIENTRY WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) // OK
{
	VM_START;

	CMiniDump::Start();

	LoadString(hInstance, IDS_APP_TITLE, szTitle, MAX_LOADSTRING);
	LoadString(hInstance, IDC_GAMESERVER, szWindowClass, MAX_LOADSTRING);

	MyRegisterClass(hInstance);

	if (InitInstance(hInstance, nCmdShow) == 0)
	{
		return 0;
	}

	SetLargeRand();

	gServerInfo.ReadStartupInfo("GameServerInfo", ".\\Data\\GameServerInfo - Common.dat");

#if GAMESERVER_LICENSE == 1
#if(PROTECT_STATE==1)
#if(GAMESERVER_UPDATE>=801)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S8_GAME_SERVER);
#elif(GAMESERVER_UPDATE>=601)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S6_GAME_SERVER);
#elif(GAMESERVER_UPDATE>=401)
	gProtect.StartAuth(AUTH_SERVER_TYPE_S4_GAME_SERVER);
#else
	gProtect.StartAuth(AUTH_SERVER_TYPE_S2_GAME_SERVER);
#endif
#endif
#endif // GAMESERVER_LICENSE == 1

	char buff[256];

	wsprintf(buff, "[%s] %s (ON: %d) %s", GAMESERVER_VERSION, gServerInfo.m_ServerName, gObjTotalUser, GAMESERVER_CLIENT);

	SetWindowText(hWnd, buff);

	gServerDisplayer.Init(hWnd);

	WSADATA wsa;


	if (WSAStartup(MAKEWORD(2, 2), &wsa) == 0)
	{
		if (gSocketManager.Start((WORD)gServerInfo.m_ServerPort) == 0)
		{
			LogAdd(LOG_RED, "Could not start GameServer");
		}
		else
		{
			GameMainInit(hWnd);

			JoinServerConnect(WM_JOIN_SERVER_MSG_PROC);

			DataServerConnect(WM_DATA_SERVER_MSG_PROC);
#if(ANTIHACKGGNEW)
			XShieldServerConnect(WM_XSHIELD_SERVER_MSG_PROC);
#endif
			gSocketManagerUdp.Connect(gServerInfo.m_ConnectServerAddress, (WORD)gServerInfo.m_ConnectServerPort);

			SetTimer(hWnd, WM_TIMER_1000, 1000, 0);

			SetTimer(hWnd, WM_TIMER_10000, 10000, 0);

			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER, 100, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER_MOVE, 100, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER_AI, 100, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_MONSTER_AI_MOVE, 100, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_EVENT, 100, &QueueTimerCallback);
#if XTRarityExl
			gQueueTimer.CreateTimer(QUEUE_TIMER_300, 300, &QueueTimerCallback);
#endif
			gQueueTimer.CreateTimer(QUEUE_TIMER_VIEWPORT, 1000, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_FIRST, 1000, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_CLOSE, 1000, &QueueTimerCallback);
#if(GAMESERVER_UPDATE>=601)
			gQueueTimer.CreateTimer(QUEUE_TIMER_MATH_AUTHENTICATOR, 10000, &QueueTimerCallback);
#endif
			gQueueTimer.CreateTimer(QUEUE_TIMER_ACCOUNT_LEVEL, 60000, &QueueTimerCallback);

			gQueueTimer.CreateTimer(QUEUE_TIMER_PICK_COMMAND, 6000, &QueueTimerCallback);

#if(PROTECT_STATE==0)
			gQueueTimer.CreateTimer(QUEUE_TIMER_AUTH_COMMAND, 600000,&QueueTimerCallback);
#endif
		}
	}
	else
	{
		LogAdd(LOG_RED, "WSAStartup() failed with error: %d", WSAGetLastError());
	}

	gServerDisplayer.PaintAllInfo();

	gServerDisplayer.PaintName();

	SetTimer(hWnd, WM_TIMER_2000, 2000, 0);

	HACCEL hAccelTable = LoadAccelerators(hInstance, (LPCTSTR)IDC_GAMESERVER);

	MSG msg;

	while (GetMessage(&msg, 0, 0, 0) != 0)
	{
		if (TranslateAccelerator(msg.hwnd, hAccelTable, &msg) == 0)
		{
			TranslateMessage(&msg);
			DispatchMessageA(&msg);
		}
	}

	CMiniDump::Clean();

	VM_END

	return msg.wParam;
}

ATOM MyRegisterClass(HINSTANCE hInstance) // OK
{
	WNDCLASSEX wcex;

	wcex.cbSize = sizeof(WNDCLASSEX);

	wcex.style = CS_HREDRAW | CS_VREDRAW;
	wcex.lpfnWndProc = (WNDPROC)WndProc;
	wcex.cbClsExtra = 0;
	wcex.cbWndExtra = 0;
	wcex.hInstance = hInstance;
	wcex.hIcon = LoadIcon(hInstance, (LPCTSTR)IDI_GAMESERVER);
	wcex.hCursor = LoadCursor(0, IDC_ARROW);
	wcex.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
	wcex.lpszMenuName = (LPCSTR)IDC_GAMESERVER;
	wcex.lpszClassName = szWindowClass;
	wcex.hIconSm = LoadIcon(wcex.hInstance, (LPCTSTR)IDI_SMALL);

	return RegisterClassEx(&wcex);
}

BOOL InitInstance(HINSTANCE hInstance, int nCmdShow) // OK
{
	hInst = hInstance;

	hWnd = CreateWindow(szWindowClass, szTitle, WS_OVERLAPPEDWINDOW | WS_THICKFRAME, CW_USEDEFAULT, 0, 980, 750, 0, 0, hInstance, 0);

	if (hWnd == 0)
	{
		return 0;
	}

	ShowWindow(hWnd, nCmdShow);
	UpdateWindow(hWnd);
	return 1;
}

LRESULT CALLBACK WndProc(HWND hWnd, UINT message, WPARAM wParam, LPARAM lParam) // OK
{
	const char ClassName[] = "MainWindowClass";

	HWND hWndStatusBar;

	switch (message)
	{
	case WM_CREATE:
	{
		hWndStatusBar = CreateWindowEx(0, STATUSCLASSNAME, NULL, WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | CCS_BOTTOM, 0, 0, 0, 0, hWnd, (HMENU)IDC_STATUSBAR, (HINSTANCE)GetWindowLong(hWnd, GWL_HINSTANCE), NULL);

		int iStatusWidths[] = { 190,270,360,450,580, -1 };

		char text[256];

		SendMessage(hWndStatusBar, SB_SETPARTS, 6, (LPARAM)iStatusWidths);

		if (strcmp(gServerInfo.m_CustomerName, "IGMUTEST") == 0)
		{
			wsprintf(text, "Gameserver Free - Update %d ", GAMESERVER_CLIENTE_UPDATE);
		}
		else
		{
			wsprintf(text, "Gameserver %s - Update %d ", GAMESERVER_NAME, GAMESERVER_CLIENTE_UPDATE);

		}

		SendMessage(hWndStatusBar, SB_SETTEXT, 0, (LPARAM)text);

		wsprintf(text, "OffStore: %d", gObjOffStore);

		SendMessage(hWndStatusBar, SB_SETTEXT, 1, (LPARAM)text);

		wsprintf(text, "OffAttack: %d", gObjOffAttack);

		SendMessage(hWndStatusBar, SB_SETTEXT, 2, (LPARAM)text);

		wsprintf(text, "Bots Buffer: %d", gObjTotalBot);

		SendMessage(hWndStatusBar, SB_SETTEXT, 3, (LPARAM)text);

		wsprintf(text, "Monsters: %d/%d", gObjTotalMonster, MAX_OBJECT_MONSTER);

		SendMessage(hWndStatusBar, SB_SETTEXT, 4, (LPARAM)text);

		SendMessage(hWndStatusBar, SB_SETTEXT, 5, (LPARAM)NULL);

		ShowWindow(hWndStatusBar, SW_SHOW);
	}
	case WM_COMMAND:
		switch (LOWORD(wParam))
		{
		case IDM_ONLINEUSERS:
			DialogBox(hInst, (LPCTSTR)IDD_ONLINEUSER, hWnd, (DLGPROC)UserOnline);
			break;
		case IDM_ABOUT:
			DialogBox(hInst, (LPCTSTR)IDD_ABOUTBOX, hWnd, (DLGPROC)About);
			break;
		case IDM_EXIT:
			if (MessageBox(0, "Are you sure to terminate GameServer?", "Ask terminate server", MB_YESNO | MB_ICONQUESTION) == IDYES)
			{
				DestroyWindow(hWnd);
			}
			break;
		case IDM_FILE_ALLUSERLOGOUT:
			gObjAllLogOut();
			break;
		case IDM_FILE_ALLUSERDISCONNECT:
			gObjAllDisconnect();
			break;
		case IDM_FILE_1MINUTESERVERCLOSE:
			if (gCloseMsg == 0)
			{
				g_BankFreezeForShutdown = true; // 🔒 CHẶN NGAY
				gCloseMsg = 1;
				gCloseMsgTime = 60;
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(487));
			}
			break;
		case IDM_FILE_3MINUTESERVERCLOSE:
			if (gCloseMsg == 0)
			{
				g_BankFreezeForShutdown = true; // 🔒 CHẶN NGAY
				gCloseMsg = 1;
				gCloseMsgTime = 180;
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(488));
			}
			break;
		case IDM_FILE_5MINUTESERVERCLOSE:
			if (gCloseMsg == 0)
			{
				g_BankFreezeForShutdown = true; // 🔒 CHẶN NGAY
				gCloseMsg = 1;
				gCloseMsgTime = 300;
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(489));
			}
			break;
			gServerInfo.ReadCashShopInfo();
			break;
		case IDM_RELOAD_RELOADCHAOSMIX:
			gServerInfo.ReadChaosMixInfo();
			break;
		case IDM_RELOAD_RELOADCHARACTER:
			gServerInfo.ReadCharacterInfo();
			break;
		case IDM_RELOAD_RELOADCOMMAND:
			gServerInfo.ReadCommandInfo();
			break;
		case IDM_RELOAD_RELOADCOMMON:
			gServerInfo.ReadCommonInfo();
			break;
		case IDM_RELOAD_RELOADCUSTOM:
			gServerInfo.ReadCustomInfo();
			break;
		case IDM_RELOAD_RELOADEVENT:
			gServerInfo.ReadEventInfo();
			break;
		case IDM_RELOAD_RELOADEVENTITEMBAG:
			gServerInfo.ReadEventItemBagInfo();
			break;
		case IDM_RELOAD_RELOADHACK:
			gServerInfo.ReadHackInfo();
			break;
		case IDM_RELOAD_RELOADITEM:
			gServerInfo.ReadItemInfo();
			break;
		case IDM_RELOAD_RELOADMONSTER:
			gServerInfo.ReloadMonsterInfo();
			break;
		case IDM_RELOAD_RELOADMOVE:
			gServerInfo.ReadMoveInfo();
			break;
		case IDM_RELOAD_RELOADQUEST:
			gServerInfo.ReadQuestInfo();
			break;
		case IDM_RELOAD_RELOADSHOP:
			gServerInfo.ReadShopInfo();
			break;
		case IDM_RELOAD_RELOADSKILL:
			gServerInfo.ReadSkillInfo();
			break;
		case IDM_RELOAD_RELOADUTIL:
			gServerInfo.ReadUtilInfo();
			break;
		case IDM_RELOAD_RELOADBOTS: //MC bots
			gServerInfo.ReloadBotInfo(); //MC bots
			break;
		case IDM_RELOAD_RELOADALL:
			gServerInfo.ReloadAll();
			break;
		case IDM_STARTONLINELOTTERY_LORENCIA:
			gCustomOnlineLottery.StartNow(0);
			break;
		case IDM_STARTONLINELOTTERY_DEVIAS:
			gCustomOnlineLottery.StartNow(2);
			break;
		case IDM_STARTONLINELOTTERY_NORIA:
			gCustomOnlineLottery.StartNow(3);
			break;
		case IDM_STARTONLINELOTTERY_ELBELAND:
			gCustomOnlineLottery.StartNow(51);
			break;
		case IDM_STARTBC:
			gBloodCastle.StartBC();
			break;
		case IDM_STARTDS:
			gDevilSquare.StartDS();
			break;
		case IDM_STARTCC:
			gChaosCastle.StartCC();
			break;
		case IDM_STARTIT:
			gIllusionTemple.StartIT();
			break;
		case IDM_STARTQUIZ:
			gCustomQuiz.StartQuiz();
			break;
		case IDM_STARTDROP:
			gCustomEventDrop.StartDrop();
			break;
		case IDM_STARTKING:
			gReiDoMU.StartKing();
			break;
#if(CongThanhMini)
		case IDM_STARTCTCMINI:
			gCTCMini.StartCTCMini();
			break;
#endif
		case IDM_STARTGVG:
			gGvGEvent.StartGvG();
			break;
		case IDM_STARTFINDPATHTONPC:
#ifdef EVENT_FIND_PATH_NPC_CLIK
			gEventFindPath.CommandEventStart();
#endif // EVENT_FIND_PATH_NPC_CLIK
			break;
		case IDM_STAT_RAKLION:
			gRaklion.StartBossNhen();
			break;
#if (BATTLEZOMBIE)
		case IDM_START_BATTLEROYALE:
			g_pBattleRoyale.Start();
			break;
		case IDM_START_BATTLEZOMBIE:
			g_pBattleZombie.Start();
			break;
#endif
#if(THANMA)
		case ID_EVENTS_STARTTHANMACHIEN:

			gThanMaChien.StartTM();
			break;
#endif
#if(XT_EventGuildPvP)
		case ID_EVENTS_STARTGUILDPVP: //
			gXTGuildPvP.StartEvent();
			break;
#endif
#if(GPK)
		case IDM_STAT_GPK:
			gGreatPK.StartTM();
			break;
#endif
		case IDM_INVASION0:
			gInvasionManager.StartInvasion(0);
			break;
		case IDM_INVASION1:
			gInvasionManager.StartInvasion(1);
			break;
		case IDM_INVASION2:
			gInvasionManager.StartInvasion(2);
			break;
		case IDM_INVASION3:
			gInvasionManager.StartInvasion(3);
			break;
		case IDM_INVASION4:
			gInvasionManager.StartInvasion(4);
			break;
		case IDM_INVASION5:
			gInvasionManager.StartInvasion(5);
			break;
		case IDM_INVASION6:
			gInvasionManager.StartInvasion(6);
			break;
		case IDM_INVASION7:
			gInvasionManager.StartInvasion(7);
			break;
		case IDM_INVASION8:
			gInvasionManager.StartInvasion(8);
			break;
		case IDM_INVASION9:
			gInvasionManager.StartInvasion(9);
			break;
		case IDM_INVASION10:
			gInvasionManager.StartInvasion(10);
			break;
		case IDM_INVASION11:
			gInvasionManager.StartInvasion(11);
			break;
		case IDM_INVASION12:
			gInvasionManager.StartInvasion(12);
			break;
		case IDM_INVASION13:
			gInvasionManager.StartInvasion(13);
			break;
		case IDM_CA0:
			gCustomArena.StartCustomArena(0);
			break;
		case IDM_CA1:
			gCustomArena.StartCustomArena(1);
			break;
		case IDM_CA2:
			gCustomArena.StartCustomArena(2);
			break;
		case IDM_CA3:
			gCustomArena.StartCustomArena(3);
			break;
		case IDM_CA4:
			gCustomArena.StartCustomArena(4);
			break;
		case IDM_CA5:
			gCustomArena.StartCustomArena(5);
			break;
		case IDM_CA6:
			gCustomArena.StartCustomArena(6);
			break;
		case IDM_CA7:
			gCustomArena.StartCustomArena(7);
			break;
		case IDM_CA8:
			gCustomArena.StartCustomArena(8);
			break;
		case IDM_CA9:
			gCustomArena.StartCustomArena(9);
			break;
		case IDM_CA10:
			gCustomArena.StartCustomArena(10);
			break;
		case IDM_CA11:
			gCustomArena.StartCustomArena(11);
			break;
		case IDM_CA12:
			gCustomArena.StartCustomArena(12);
			break;
		case IDM_CA13:
			gCustomArena.StartCustomArena(13);
			break;
		case IDM_STARTCS:
#if(GAMESERVER_TYPE==1)
			gCastleSiege.StartCS();
#endif
			break;
		case IDM_STARTCW:
			gCrywolf.StartCW();
			break;
		case IDM_STARTLD:
			gCastleDeep.StartLD();
			break;
		case ID_TOOLS_EXPORTITEM:
			gServerInfo.ExportItemBMD();
			break;
		case ID_TOOLS_EXPORTXML:
			gServerInfo.ExportItemXML();
			break;
#if (ANTIHACKGGNEW)
		case ID_VIEWLOGHACK:
			DialogBox(hInst, (LPCTSTR)IDD_LOGHACK, hWnd, (DLGPROC)ViewLogHack);
			break;
#endif
		default:
			return DefWindowProc(hWnd, message, wParam, lParam);
		}
		break;
	case WM_CLOSE:
		if (MessageBox(0, "Close GameServer?", "GameServer", MB_OKCANCEL) == IDOK)
		{
				gObjAllLogOut(); 
				gObjAllDisconnect(); 
				DestroyWindow(hWnd);
		}
		break;
	case WM_TIMER:
		switch (wParam)
		{
		case WM_TIMER_1000:
			GJServerUserInfoSend();
			ConnectServerInfoSend();
			break;
		case WM_TIMER_2000:
			gObjCountProc();
			gServerDisplayer.Run();
			break;
		case WM_TIMER_10000:
			JoinServerReconnect(hWnd, WM_JOIN_SERVER_MSG_PROC);
			DataServerReconnect(hWnd, WM_DATA_SERVER_MSG_PROC);
#if(ANTIHACKGGNEW)
			XShieldServerReconnect(hWnd, WM_XSHIELD_SERVER_MSG_PROC);
#endif
			break;
		}
		break;
	case WM_JOIN_SERVER_MSG_PROC:
		JoinServerMsgProc(wParam, lParam);
		break;
	case WM_DATA_SERVER_MSG_PROC:
		DataServerMsgProc(wParam, lParam);
		break;
#if(ANTIHACKGGNEW)
	case WM_XSHIELD_SERVER_MSG_PROC:
		XShieldServerMsgProc(wParam, lParam);
		break;
#endif	

	case WM_DESTROY:
		PostQuitMessage(0);
		break;
	default:
		return DefWindowProc(hWnd, message, wParam, lParam);
	}

	return 0;
}

LRESULT CALLBACK About(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) // OK
{
	switch (message)
	{
	case WM_INITDIALOG:
		return 1;
	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return 1;
		}
		break;
	}

	return 0;
}

LRESULT CALLBACK UserOnline(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) // OK
{
	switch (message)
	{
	case WM_INITDIALOG:

		hWndComboBox = GetDlgItem(hDlg, IDC_LIST1);

		if (!hWndComboBox)
		{
			MessageBox(hDlg, "Could not create the combo box", "Failed Control Creation", MB_OK);
			return FALSE;
		}

		for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
		{
			if (gObj[n].Connected >= OBJECT_LOGGED && gObj[n].Type == OBJECT_USER)
			{
				char fulltext[30];
				wsprintf(fulltext, "%s (%s)", gObj[n].Account, gObj[n].Name);

				int pos = SendMessage(hWndComboBox, LB_ADDSTRING, 0, reinterpret_cast<LPARAM>((LPCTSTR)fulltext));
				SendMessage(hWndComboBox, LB_SETITEMDATA, pos, (LPARAM)gObj[n].Account);
			}
		}

		return 1;
	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return 1;
		}

		switch (LOWORD(wParam))
		{
		case IDC_BUTTONDC:

			int itemIndex = (int)SendMessage(hWndComboBox, LB_GETCURSEL, (WPARAM)0, (LPARAM)0);

			if (itemIndex == LB_ERR)
			{
				return 0;
			}

			// Getdata
			char* s = (char*)SendMessage(hWndComboBox, LB_GETITEMDATA, itemIndex, 0);

			for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
			{
				if (gObj[n].Connected >= OBJECT_LOGGED && strcmp(gObj[n].Account, s) == 0)
				{
					LPOBJ lpObj = &gObj[n];

					gObjUserKill(lpObj->Index);

					gCustomAttack.OnAttackAlreadyConnected(lpObj);

					gCustomStore.OnPShopAlreadyConnected(lpObj);

					g_OfflineMode.OnHelperpAlreadyConnected(lpObj);

					CloseClient(lpObj->Index);

					MessageBox(hDlg, "Account disconnect sucefully", "Confirm", MB_OK);
					break;
				}
			}

			return 1;
		}
		break;
	}

	return 0;
}


#if (ANTIHACKGGNEW)
LRESULT CALLBACK ViewLogHack(HWND hDlg, UINT message, WPARAM wParam, LPARAM lParam) // OK
{
	if (message == WM_TIMER && wParam == WM_TIMER_VIEWHACKLOG)
	{
		SetClassLong(hDlg, GCL_HICON, (long)LoadIcon(0, IDI_APPLICATION));
		char WindowName[100];
		sprintf(WindowName, "%s", XTAntihackGetWinTitle().c_str());
		SetWindowText(hDlg, WindowName);
		RECT rect;

		GetClientRect(hDlg, &rect);

		HDC hdc = GetDC(hDlg);

		int OldBkMode = SetBkMode(hdc, TRANSPARENT);


		HWND hWndButton = GetDlgItem(hDlg, IDC_HACK_RELOAD);
		//HWND hWndButton2 = GetDlgItem(hDlg, IDC_HACK_AUTO);

		int newX = rect.left + 5;
		int newY = rect.bottom - 50;

		SetWindowPos(hWndButton, NULL, newX, newY, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
		rect.bottom = rect.bottom - 60;
		HBRUSH BGColor = CreateSolidBrush(RGB(255, 255, 255));
		FillRect(hdc, &rect, BGColor);

		HFONT OldFont = (HFONT)SelectObject(hdc, gServerDisplayer.m_font3);

		int line = 0;

		int count = (((gServerDisplayer.m_countHack - 1) >= 0) ? (gServerDisplayer.m_countHack - 1) : (MAX_LOG_TEXT_LINE - 1));

		int lineHeight = 15;
		int textMargin = 18;
		int maxWidth = rect.right - rect.left;
		for (int n = 0; n < MAX_LOG_TEXT_LINE; n++)
		{
			switch (gServerDisplayer.m_logHack[count].color)
			{
			case LOG_BLACK:
#if(GAMESERVER_NOMBRE == 1)
				SetTextColor(hdc, RGB(0, 0, 0));
#else
				SetTextColor(hdc, RGB(255, 255, 255));
#endif
				break;
			case LOG_RED:
				SetTextColor(hdc, RGB(239, 0, 0));
				break;
			case LOG_GREEN:
				SetTextColor(hdc, RGB(255, 79, 135));
				break;
			case LOG_BLUE:
				SetTextColor(hdc, RGB(177, 25, 247));
				break;
			case LOG_ALERT:
				SetTextColor(hdc, RGB(247, 173, 25));
				break;
			}

			int size = strlen(gServerDisplayer.m_logHack[count].text);

			WCHAR text_unicode[255];

			int nn = MultiByteToWideChar(CP_UTF8, 0, gServerDisplayer.m_logHack[count].text, size, text_unicode, 255);

			if (nn > 1)
			{

				RECT textRect;
				textRect.left = rect.left;
				textRect.top = rect.bottom - textMargin - (line * lineHeight);
				textRect.right = rect.right;
				textRect.bottom = textRect.top + lineHeight;
				DrawTextW(hdc, text_unicode, nn, &textRect, DT_LEFT | DT_SINGLELINE);
				line++;
			}

			count = (((--count) >= 0) ? count : (MAX_LOG_TEXT_LINE - 1));
		}

		SelectObject(hdc, OldFont);
		ReleaseDC(hDlg, hdc);
	}
	switch (message)
	{
	case WM_INITDIALOG:
	{
		SetTimer(hDlg, WM_TIMER_VIEWHACKLOG, 2000, 0);

	}
	break;
	case WM_COMMAND:
		if (LOWORD(wParam) == IDOK || LOWORD(wParam) == IDCANCEL)
		{
			EndDialog(hDlg, LOWORD(wParam));
			return 1;
		}
		else if (LOWORD(wParam) == IDC_HACK_RELOAD)
		{

			XTAntihackLoadXML();
			return 1;
		}
		break;
		//IDC_HACK_RELOAD
	}

	return 0;
}
#endif
