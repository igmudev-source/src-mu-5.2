#include "stdafx.h"
#if (DIEM_DANH)
#include "IGMU_DailyReward.h"
#include "Util.h"
#include "GameMain.h"
#include "MemScript.h"
#include "Util.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "Log.h"
#include "ObjectManager.h"
#include "ServerInfo.h"
#include "Message.h"
#include "CustomMenu.h"
#include "UserPanel.h"
#include "ItemManager.h"

cDailyReward DailyReward;

cDailyReward::cDailyReward()
{
}

cDailyReward::~cDailyReward()
{
	this->Users.clear();
}

void cDailyReward::OnSecondProc(int aIndex)
{
	tm today;
	time_t ltime;
	time(&ltime);
	localtime_s(&today, &ltime);
	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	cDR_User* UserInfo = FindUserByAIndex(aIndex);
	if (UserInfo == nullptr)
	{
		return;
	}

	if (UserInfo->mDay != today.tm_mday)
	{
		if (today.tm_mday == 1) 
		{ //first day of month
			for (int i = 0; i < 31; i++)
			{
				UserInfo->State[i] = 0;
			}
		}
		this->OnRequestInfo(aIndex);
		UserInfo->mDay = today.tm_mday;
	}
}


//void cDailyReward::Read(char* path)
//{
//	CMemScript* lpMemScript = new CMemScript;
//
//	if (lpMemScript == 0)
//	{
//		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR, path);
//		return;
//	}
//
//	if (lpMemScript->SetBuffer(path) == 0)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//		delete lpMemScript;
//		return;
//	}
//
//	this->m_Configs.clear();
//
//	int type = -1;
//
//	int sNum = 1;
//	int lNum = 1;
//
//	try
//	{
//		while (true)
//		{
//			if (lpMemScript->GetToken() == TOKEN_END)
//			{
//				break;
//			}
//
//			int section = lpMemScript->GetNumber();
//
//			while (true)
//			{
//				if (section == 0)
//				{
//					if (strcmp("end", lpMemScript->GetAsString()) == 0)
//					{
//						break;
//					}
//
//					cDR_Config info;
//
//					info.Day = lpMemScript->GetNumber();
//
//					info.Item = lpMemScript->GetAsNumber() * 512 + lpMemScript->GetAsNumber();
//
//					info.Level = lpMemScript->GetAsNumber();
//
//					info.Op1 = lpMemScript->GetAsNumber();
//
//					info.Op2 = lpMemScript->GetAsNumber();
//
//					info.Op3 = lpMemScript->GetAsNumber();
//
//					info.Dur = lpMemScript->GetAsNumber();
//
//					info.Ex = lpMemScript->GetAsNumber();
//
//					info.Anc = lpMemScript->GetAsNumber();
//
//					info.Sk[0] = lpMemScript->GetAsNumber();
//
//					info.Sk[1] = lpMemScript->GetAsNumber();
//
//					info.Sk[2] = lpMemScript->GetAsNumber();
//
//					info.Sk[3] = lpMemScript->GetAsNumber();
//
//					info.Sk[4] = lpMemScript->GetAsNumber();
//
//					info.Skbonus = lpMemScript->GetAsNumber();
//
//					info.Lock = lpMemScript->GetAsNumber();
//
//					info.Expire = lpMemScript->GetAsNumber();
//
//					info.Wcoin = lpMemScript->GetAsNumber();
//
//					info.Zen = lpMemScript->GetAsNumber();
//
//					info.PhiBuWC = lpMemScript->GetAsNumber();
//
//					info.NeedDay = lpMemScript->GetAsNumber();
//
//					strcpy_s(info.Text, lpMemScript->GetAsString());
//
//					info.DiemHD = lpMemScript->GetAsNumber();
//
//					info.Power = lpMemScript->GetAsNumber();
//
//					this->m_Configs.insert(std::pair<int, cDR_Config>(info.Day, info));
//				}
//				else
//				{
//					break;
//				}
//			}
//		}
//	}
//	catch (...)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//	}
//
//	delete lpMemScript;
//}

void cDailyReward::LoadXML(const char* path)
{
	pugi::xml_document doc;
	pugi::xml_parse_result res = doc.load_file(path);

	if (!res)
	{
		ErrorMessageBox("DailyReward XML Load Failed [%s]: %s", path, res.description());
		return;
	}

	this->m_Configs.clear();

	pugi::xml_node main = doc.child("DailyReward");

	for (pugi::xml_node reward = main.child("Reward"); reward; reward = reward.next_sibling("Reward"))
	{
		cDR_Config info;

		info.Day = reward.attribute("Day").as_int();
		int type = reward.attribute("Index").as_int();
		int index = reward.attribute("Type").as_int();
		info.Item = type * 512 + index;
		info.Level = reward.attribute("Level").as_int();
		info.Op1 = reward.attribute("Op1").as_int();
		info.Op2 = reward.attribute("Op2").as_int();
		info.Op3 = reward.attribute("Op3").as_int();
		info.Dur = reward.attribute("Dur").as_int();
		info.Ex = reward.attribute("Ex").as_int();
		info.Anc = reward.attribute("Anc").as_int();

		info.Sk[0] = reward.attribute("Sk1").as_int();
		info.Sk[1] = reward.attribute("Sk2").as_int();
		info.Sk[2] = reward.attribute("Sk3").as_int();
		info.Sk[3] = reward.attribute("Sk4").as_int();
		info.Sk[4] = reward.attribute("Sk5").as_int();

		info.Skbonus = reward.attribute("Skbonus").as_int();
		info.Lock = reward.attribute("Lock").as_int();
		info.Expire = reward.attribute("Expire").as_int();
		info.Wcoin = reward.attribute("Wcoin").as_int();
		info.Zen = reward.attribute("Zen").as_int();
		info.PhiBuWC = reward.attribute("PhiBuWC").as_int();
		info.NeedDay = reward.attribute("NeedDay").as_int();
		info.DiemHD = reward.attribute("DiemHD").as_int();
		info.Power = reward.attribute("Power").as_int();

		const char* text = reward.attribute("Text").as_string();
		if (text != NULL)
		{
			strncpy(info.Text, text, sizeof(info.Text) - 1);
			info.Text[sizeof(info.Text) - 1] = 0;
		}

		this->m_Configs.insert(std::make_pair(info.Day, info));
	}

	LogAdd(LOG_BLUE, "[DailyReward] Loaded %d configs", this->m_Configs.size());
}

void cDailyReward::CharZero(int aIndex)
{
	int rIndex = aIndex - OBJECT_START_USER;

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}
	this->Users[rIndex].aIndex = -1;
	this->Users[rIndex].mDay = 0;

	for (int i = 0; i < 31; i++)
	{
		this->Users[rIndex].State[i] = 0;
	}

}

void cDailyReward::DGDailyInfo(LPBYTE buf)
{
	SDHP_DAILY_REWARD_INFO_RECV* Data = (SDHP_DAILY_REWARD_INFO_RECV*)buf;

	int rIndex = Data->index - OBJECT_START_USER;

	if (!OBJECT_USER_RANGE(Data->index))
	{
		//LogAdd(LOG_RED, "Invalid user index: %d", Data->index);
		return;
	}

	tm today;
	time_t ltime;
	time(&ltime);
	localtime_s(&today, &ltime);

	bool found = false;

	std::map<int, cDR_User>::iterator it;
	for (it = this->Users.begin(); it != this->Users.end(); ++it)
	{
		if (it->second.aIndex == Data->index)
		{
			// Cập nhật thông tin người dùng đã tồn tại
			it->second.mDay = today.tm_mday;
			for (int i = 0; i < 31; i++)
			{
				it->second.State[i] = Data->Status[i];
			}

			found = true;
			//LogAdd(LOG_RED, "Updated user info: Index=%d, aIndex=%d", it->first, it->second.aIndex);
			break;
		}
	}

	if (!found)
	{
		cDR_User info;
		info.Index = this->Users.size() + 1;
		info.aIndex = Data->index;
		info.mDay = today.tm_mday;

		for (int i = 0; i < 31; i++)
		{
			info.State[i] = Data->Status[i];
		}

		this->Users.insert(std::pair<int, cDR_User>(info.Index, info));
		//LogAdd(LOG_RED, "Inserted new user: Index=%d, aIndex=%d", info.Index, info.aIndex);
	}

	//// In danh sách user hiện có
	//for (it = this->Users.begin(); it != this->Users.end(); ++it)
	//{
	//	LogAdd(LOG_RED, "User Entry: Index=%d, aIndex=%d", it->first, it->second.aIndex);
	//}

	// Gửi lại thông tin về client
	this->OnRequestInfo(Data->index);
}

cDR_User* cDailyReward::FindUserByAIndex(int aIndex)
{
	std::map<int, cDR_User>::iterator it;
	for (it = this->Users.begin(); it != this->Users.end(); ++it)
	{
		if (it->second.aIndex == aIndex)
		{
			return &(it->second);
		}
	}
	return NULL; // Không tìm thấy
}


void cDailyReward::GDDailySave(int aIndex,int Type)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	SDHP_DAILY_REWARD_INFO_RECV pMsg;

	pMsg.header.set(0x68, sizeof(pMsg));

	pMsg.index = lpObj->Index;

	memcpy(pMsg.acc, lpObj->Account, sizeof(pMsg.acc));

	memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));

	pMsg.result = 1;

	cDR_User* UserInfo = FindUserByAIndex(aIndex);
	if (UserInfo == nullptr)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2300));
		return;
	}
	for (int i = 0; i < 31; i++)
	{
		pMsg.Status[i] = UserInfo->State[i];
	}
	gDataServerConnection.DataSend((BYTE*)&pMsg, sizeof(pMsg));

	if (Type == 1)
	{
		std::map<int, cDR_User>::iterator it;
		for (it = this->Users.begin(); it != this->Users.end(); ++it)
		{
			if (it->second.aIndex == aIndex)
			{
				//LogAdd(LOG_RED, "[DailyReward] Removed user aIndex=%d, Index=%d", it->second.aIndex, it->second.Index);
				this->Users.erase(it);
				break;
			}
		}
	}
}

void cDailyReward::CGRequest(BYTE* a, int aIndex)
{
	//LogAdd(LOG_RED, "CGRequest");

	LPOBJ lpObj = &gObj[aIndex];

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	PMSG_DAILY_REWARD_RECV* Data = (PMSG_DAILY_REWARD_RECV*)a;



	switch (Data->Type)
	{
	case 0x0:
		this->OnRequestInfo(aIndex);
		break;
	case 0x1:
		this->GCDailyInfo(Data->Value, aIndex);
		break;
	case 0x2:
		this->OnRequestRecvGift(Data->Value, aIndex);
		break;
	default:
		break;
	}
}

unsigned char last_day_of_month(int year, unsigned char month)
{
	return month != 2 ? ((month ^ (month >> 3))) | 30 :
		year % 4 ? 29 : 28;
}

void cDailyReward::GCDailyUserInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	if (gUserPanel.buttons_active_[1] == 0)
	{
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}

	tm today;
	time_t ltime;
	time(&ltime);
	localtime_s(&today, &ltime);

	tm fmday = { 0, 0, 0, 1, today.tm_mon, today.tm_year };
	time_t time_temp = mktime(&fmday);
	tm* tmonth = localtime(&time_temp);

	PMSG_DAILY_REWARD_USER_INFO_SEND rSend;

	rSend.h.set((LPBYTE)&rSend, 0xFB, 0x05, sizeof(rSend));

	rSend.CurDay = today.tm_mday;
	rSend.MaxDay = last_day_of_month(today.tm_year + 190, today.tm_mon + 1);
	rSend.FWday = tmonth->tm_wday;

	cDR_User* UserInfo = FindUserByAIndex(aIndex);
	if (UserInfo == nullptr)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2300));
		return;
	}

	for (int i = 0; i < 31; i++)
	{
		rSend.State[i] = UserInfo->State[i];
	}

	rSend.Timer = (DWORD)ltime;

	//LogAdd(LOG_RED, "GCDailyUserInfo");

	DataSend(aIndex, (LPBYTE)&rSend, sizeof(rSend));
}

cDR_Config* cDailyReward::GetInfo(int day) // OK
{
	std::map<int, cDR_Config>::iterator it = this->m_Configs.find(day);

	if (it != this->m_Configs.end())
	{
		return &it->second;
	}
	return 0;
}

void cDailyReward::GCDailyInfo(int day, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	PMSG_DAILY_REWARD_DAY_INFO_SEND rSend;
	rSend.h.set((LPBYTE)&rSend, 0xFB, 0x06, sizeof(rSend));

	cDR_Config* Day = this->GetInfo(day);

	if (Day == 0)
	{
		return;
	}

	rSend.Day = Day->Day;
	rSend.Type = Day->Item;
	rSend.Dur = Day->Dur;
	rSend.Level = Day->Level;
	rSend.Lock = Day->Lock;
	this->ItemByteConvert(rSend.Item, day);
	rSend.PeriodTime = Day->Expire;
	rSend.Wcoin = Day->Wcoin;
	rSend.Zen = Day->Zen;
	rSend.Cost = Day->PhiBuWC;
	memcpy_s(rSend.Text, sizeof(rSend.Text), Day->Text, sizeof(rSend.Text));
	rSend.CostMUC = Day->DiemHD;
	rSend.DiemHD = lpObj->DiemHD;
	rSend.Power = Day->Power;

	//LogAdd(LOG_RED, "GCDailyInfo");

	DataSend(aIndex, (LPBYTE)&rSend, sizeof(rSend));
}

void cDailyReward::OnRequestInfo(int aIndex)
{

	tm today;
	time_t ltime;
	time(&ltime);
	localtime_s(&today, &ltime);

	this->GCDailyUserInfo(aIndex);
	this->GCDailyInfo(today.tm_mday, aIndex);

}

void cDailyReward::ItemByteConvert(BYTE* lpMsg, int day) // OK
{
	cDR_Config* Day = this->GetInfo(day);
	if (Day == 0)
	{
		return;
	}
	lpMsg[0] = Day->Item & 0xFF;

	lpMsg[1] = 0;
	lpMsg[1] |= Day->Level * 8;
	lpMsg[1] |= Day->Op1 * 128;
	lpMsg[1] |= Day->Op2 * 4;
	lpMsg[1] |= Day->Op3 & 3;

	lpMsg[2] = Day->Dur;

	lpMsg[3] = 0;
	lpMsg[3] |= (Day->Item & 0x100) >> 1;
	lpMsg[3] |= ((Day->Op3 > 3) ? 0x40 : 0);
	lpMsg[3] |= Day->Ex;

	lpMsg[4] = Day->Anc;

	lpMsg[5] = 0;
	lpMsg[5] |= (Day->Item & 0x1E00) >> 5;
	lpMsg[5] |= ((Day->Ex & 0x80) >> 4);
	lpMsg[5] |= ((Day->Expire & 1) << 2);

	lpMsg[6] = Day->Skbonus;

	lpMsg[7] = Day->Sk[0];
	lpMsg[8] = Day->Sk[1];
	lpMsg[9] = Day->Sk[2];
	lpMsg[10] = Day->Sk[3];
	lpMsg[11] = Day->Sk[4];
}

bool cDailyReward::IsItemAlreadyReceived(int aIndex, int day)
{
	if (!OBJECT_USER_RANGE(aIndex))
	{
		return false;
	}

	cDR_User* UserInfo = FindUserByAIndex(aIndex);

	if (UserInfo == nullptr)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2300));
		return false;
	}

	return (UserInfo->State[day - 1] != 0);
}

void cDailyReward::OnRequestRecvGift(int day, int aIndex)
{
	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (!lpObj)
	{
		return;
	}

	if (gUserPanel.buttons_active_[1] == 0)
	{
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}

	if (IsItemAlreadyReceived(aIndex, day))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2888));
		return;
	}


	cDR_Config* Day = this->GetInfo(day);

	if (Day == 0)
	{
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2300));
		return;
	}

	int rIndex = aIndex - OBJECT_START_USER;

	cDR_User* UserInfo = FindUserByAIndex(aIndex);
	if (UserInfo == nullptr)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2300));
		return;
	}
	

	if (day > 0 && day <= 31)
	{
		if( UserInfo->State[day - 1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2301));
			return;
		}
		/*if (Users[rIndex].State[day - 1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2301));
			return;
		}*/
		if (Day->NeedDay != 0)
		{
			if (lpObj->CountDaily < Day->NeedDay)
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2484), Day->NeedDay);
				return;
			}
		}
		

		if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2302));
			return;
		}

		

            if (UserInfo->mDay == day)
			{
				if (lpObj->DiemHD < Day->DiemHD)
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2303));
					return;
				}
				else
				{
					lpObj->DiemHD = 0;

				/*	if (Day->Power > 0)
					{
						lpObj->POWER_DIEMDANH += Day->Power;
					}*/
					
					gLog.Output(LOG_DiemDanh, "[Điểm Danh]: [%s] [%s] đã điểm danh ngày: %d, số điểm HD %d (tổng %d)", lpObj->Account, lpObj->Name, day, Day->DiemHD, lpObj->DiemHD);
				}

				
			}


			if (UserInfo->mDay != day)
			{
				if (lpObj->Coin1 < Day->PhiBuWC)
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2304));
					return;
				}
				else
				{
					/*if (Day->Power > 0)
					{
						lpObj->POWER_DIEMDANH += Day->Power;
					}*/

					GDSetCoinSend(lpObj->Index, -Day->PhiBuWC, 0, 0,"WC DailyReward");

					gLog.Output(LOG_DiemDanh, "[Điểm Danh]: [%s] [%s] đã điểm danh bù ngày %d, WC %d (tổng %d)", lpObj->Account, lpObj->Name, Day->Day, Day->PhiBuWC, lpObj->Coin1);
				}
				
			}
		//trao qua
		if (Day->Item != -1)
		{

			//check range ...
			BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { Day->Sk[0], Day->Sk[1], Day->Sk[2], Day->Sk[3], Day->Sk[4] };
			GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, Day->Item, Day->Level, Day->Dur, Day->Op1, Day->Op2, Day->Op3, -1, Day->Ex, Day->Anc, 0, 0, ItemSocketOption, Day->Skbonus, Day->Expire, Day->Lock);
		}
		if (Day->Zen > 0)
		{
			if (gObjCheckMaxMoney(lpObj->Index, Day->Zen) == 0)
			{
				lpObj->Money = MAX_MONEY;
			}
			else
			{
				lpObj->Money += Day->Zen;
			}

			GCMoneySend(lpObj->Index, lpObj->Money);
		}

		if (Day->Wcoin > 0 && lpObj->Coin1 >= Day->Wcoin)
		{
			GDSetCoinSend(lpObj->Index, Day->Wcoin, 0, 0, "DailyReward");
		}


		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2305));
		UserInfo->State[day - 1] = 1;
		OnRequestInfo(aIndex);
		lpObj->CountDaily += 1;
		lpObj->DaNhanDaily = 1;

		gObjectManager.CharacterCalcAttribute(lpObj->Index);
		GDCharacterInfoSaveSend(lpObj->Index);


#if(DIEM_DANH)
		// nhan xog r save
		DailyReward.GDDailySave(aIndex);
#endif

	}
}


#endif