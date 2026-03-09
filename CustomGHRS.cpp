#include "stdafx.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Util.h"
#include "Message.h"
#include "User.h"
#include "Path.h"
#include "ServerInfo.h"
#include "MemScript.h"
#include "CustomGHRS.h"
#include "Notice.h"
#if (GHRS_TOP1_NEW)

CCustomGHRS gCustomGHRS;
DWORD WINAPI Sync1(LPVOID lpParam);

CCustomGHRS::CCustomGHRS() 
{
	this->serverStart = false;
	this->Day = 0;
	CreateThread(NULL, 0, &Sync1, NULL, 0, NULL);
}
CCustomGHRS::~CCustomGHRS() 
{
};

//void CCustomGHRS::Load(char* path) 
//{
//	this->GHRS_WEEK[1] = GetPrivateProfileInt("WEEK", "Monday", 10, path);
//	this->GHRS_WEEK[2] = GetPrivateProfileInt("WEEK", "Tuesday", 10, path);
//	this->GHRS_WEEK[3] = GetPrivateProfileInt("WEEK", "Wednesday", 10, path);
//	this->GHRS_WEEK[4] = GetPrivateProfileInt("WEEK", "Thursday", 10, path);
//	this->GHRS_WEEK[5] = GetPrivateProfileInt("WEEK", "Friday", 10, path);
//	this->GHRS_WEEK[6] = GetPrivateProfileInt("WEEK", "Saturday", 15, path);
//	this->GHRS_WEEK[0] = GetPrivateProfileInt("WEEK", "Sunday", 15, path);
//	this->Update_Hour = GetPrivateProfileInt("TIMEUPDATE", "Hour", 0, path);
//	this->Update_Min = GetPrivateProfileInt("TIMEUPDATE", "Min", 0, path);
//	this->Update_Sec = GetPrivateProfileInt("TIMEUPDATE", "Sec", 0, path);
//};

void CCustomGHRS::LoadXML(const char* path)
{
	pugi::xml_document doc;
	pugi::xml_parse_result res = doc.load_file(path);

	if (!res)
	{
		ErrorMessageBox("CustomGHRS XML Load Failed [%s]: %s", path, res.description());
		return;
	}

	pugi::xml_node root = doc.child("CustomGHRS");
	pugi::xml_node week = root.child("Week");

	this->GHRS_WEEK[1] = week.child("Monday").text().as_int(10);
	this->GHRS_WEEK[2] = week.child("Tuesday").text().as_int(10);
	this->GHRS_WEEK[3] = week.child("Wednesday").text().as_int(10);
	this->GHRS_WEEK[4] = week.child("Thursday").text().as_int(10);
	this->GHRS_WEEK[5] = week.child("Friday").text().as_int(10);
	this->GHRS_WEEK[6] = week.child("Saturday").text().as_int(15);
	this->GHRS_WEEK[0] = week.child("Sunday").text().as_int(15);

	pugi::xml_node time = root.child("TimeUpdate");

	this->Update_Hour = time.attribute("Hour").as_int();
	this->Update_Min = time.attribute("Min").as_int();
	this->Update_Sec = time.attribute("Sec").as_int();

	LogAdd(LOG_BLUE, "[CustomGHRS] Loaded successfully from XML");
}


void CCustomGHRS::GDCustomGHRSReq()
{
	if (!gServerInfo.ActiveGHRS)
	{
		return;
	}

	time_t t = time(NULL) + 7 * 3600;
	localtime(&t);
	struct tm* ServerT;
	ServerT = gmtime(&t);

	if (!this->Compare(ServerT->tm_hour, ServerT->tm_min, ServerT->tm_sec)) 
	{
		t = time(NULL) - 17 * 3600;
		localtime(&t);
		ServerT = gmtime(&t);
	}


	SDHP_CUSTOM_GHRS_SEND pMsg;

	pMsg.header.set(0xF8, sizeof(pMsg));

	pMsg.time = (ServerT->tm_year + 1900) * 10000 + (ServerT->tm_mon + 1) * 100 + ServerT->tm_mday;

	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);
}

void CCustomGHRS::GDCustomGHRSRecv(SDHP_CUSTOM_GHRS_RECV* lpMsg)
{
	if (lpMsg == NULL)
	{
		return;
	}

	if (!gServerInfo.ActiveGHRS)
	{
		return;
	}

	time_t t = time(NULL) + 7 * 3600;
	localtime(&t);
	struct tm* ServerT;
	ServerT = gmtime(&t);

	if (!this->Compare(ServerT->tm_hour, ServerT->tm_min, ServerT->tm_sec)) 
	{
		t = time(NULL) - 17 * 3600;
		localtime(&t);
		ServerT = gmtime(&t);
	}

	int curTime = (ServerT->tm_year + 1900) * 10000 + (ServerT->tm_mon + 1) * 100 + ServerT->tm_mday;

	this->maxResets = lpMsg->resets + this->GHRS_WEEK[ServerT->tm_wday];
	this->Day = lpMsg->time;


	LogAdd(LOG_BLUE, "[%02d:%02d:%04d][GHRS] Cap nhat GHRS hom nay: %d (Top 1 00h duoc reset +%d)",
			ServerT->tm_mday, ServerT->tm_mon + 1, ServerT->tm_year + 1900, this->maxResets, this->GHRS_WEEK[ServerT->tm_wday]);

}

bool CCustomGHRS::Compare(int H, int M, int S) 
{
	if (H * 10000 + M * 100 + S >= this->Update_Hour * 10000 + this->Update_Min * 100 + this->Update_Sec)
		return true;
	return false;
}

DWORD WINAPI Sync1(LPVOID lpParam) 
{
	while (!gCustomGHRS.serverStart)
	{
		Sleep(250);
	}

	Sleep(1000);

	/*if (gServerInfo.ActiveGHRS)
	{
		gCustomGHRS.GDCustomGHRSReq();
	}*/

	time_t t = time(NULL) + 7 * 3600;
	localtime(&t);
	struct tm* ServerT;
	ServerT = gmtime(&t);
	int curTime = 1;
	while (true)
	{
		Sleep(10 * 1000);
		//---
		t = time(NULL) + 7 * 3600;
		localtime(&t);
		ServerT = gmtime(&t);

		curTime = (ServerT->tm_year + 1900) * 10000 + (ServerT->tm_mon + 1) * 100 + ServerT->tm_mday;

		// Biến tĩnh lưu trữ ngày cuối cùng đã ghi log
		static int lastLogDay = 0;

		// Chỉ ghi log nếu ngày hiện tại khác ngày đã ghi log trước đó
		if (lastLogDay != curTime)
		{
			gCustomGHRS.GDCustomGHRSReq();

			// Cập nhật lastLogDay để tránh ghi log trùng lặp trong cùng 1 ngày
			lastLogDay = curTime;
		}

		/*if (!gCustomGHRS.Day || gCustomGHRS.Day < curTime)
		{
			gCustomGHRS.GDCustomGHRSReq();
		}*/

		//LogAdd(LOG_BLUE, "curTime %d", curTime);
	}
	return 1;
}

#endif