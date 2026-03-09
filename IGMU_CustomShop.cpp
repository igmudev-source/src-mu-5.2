#include "StdAfx.h"
#if (SHOPITEMNEW)
#include "IGMU_CustomShop.h"
#include "DSProtocol.h"
#include "EffectManager.h"
#include "Map.h"
#include "MemScript.h"
#include "Notice.h"
#include "Util.h"
#include "ItemOptionRate.h"
#include "ObjectManager.h"
#include "Guild.h"
#include "Move.h"
#include "Monster.h"
#include "ItemBagManager.h"
#include "Party.h"
#include "CashShop.h"
#include "MapServerManager.h"
#include "GameMain.h"
#include "ServerInfo.h"
#include "CustomMenu.h"
#include "Protect.h"
#include "UserPanel.h"
#include "Log.h"
#include "ItemLevel.h"
#include "Message.h"
#include "ItemManager.h"
#include "Log.h"

char* SauGetMoneyType[4] =
{
	"Zen",//84
	"Wcoin",//83
	"WcoinP",//91
	"GP", //10
};

short m_Day;
short m_Month;
short m_Year;

SauCustomShop gSauCustomShop;

SauCustomShop::SauCustomShop()
{
}


SauCustomShop::~SauCustomShop()
{
}

void SauCustomShop::LoadFileXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	//--
	//--
	pugi::xml_node oSauShop = file.child("CustomSauShop");
	this->Enable = oSauShop.attribute("Enable").as_int();
	this->Firework = oSauShop.attribute("Firework").as_int();
	this->Notice = oSauShop.attribute("Notice").as_int();
	//= Mess Load
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oSauShop.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_SAUSHOP info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_SAUSHOP>(info.Index, info));
	}
	//====Load Data Moc Nap
	this->m_DataSauShop.clear();
	pugi::xml_node ConfigShop = oSauShop.child("ConfigShop");
	int IndexMocNap = 1;
	for (pugi::xml_node DanhMuc = ConfigShop.child("DanhMuc"); DanhMuc; DanhMuc = DanhMuc.next_sibling())
	{
		DATA_SAUSHOP infoData = { 0 };
		infoData.IndexShop = IndexMocNap++;
		strncpy_s(infoData.NameDanhMuc, DanhMuc.attribute("NameShop").as_string(), sizeof(infoData.NameDanhMuc));
		infoData.CheckLevel = DanhMuc.attribute("Level").as_int();
		//LogAdd(LOG_BLUE, "%d", infoData.CheckLevel);
		//===ItemNhan
		infoData.ListItemBan.clear();
		pugi::xml_node ItemBan = DanhMuc.child("ItemBan");
		for (pugi::xml_node Item = ItemBan.child("Item"); Item; Item = Item.next_sibling())
		{
			DATA_ITEMSAUSHOP ListItemInfo;
			strcpy_s(ListItemInfo.TimeStart, Item.attribute("TimeStart").as_string());
			strcpy_s(ListItemInfo.TimeEnd, Item.attribute("TimeEnd").as_string());
			ListItemInfo.MaxBuyDay = Item.attribute("MaxBuyDay").as_int();
			ListItemInfo.MaxBuyWeek = Item.attribute("MaxBuyWeek").as_int();
			ListItemInfo.MaxBuyMonth = Item.attribute("MaxBuyMonth").as_int();
			ListItemInfo.Sales = Item.attribute("Sales").as_int();
			ListItemInfo.SalesRate = Item.attribute("SalesRate").as_float();
			// FIX: giới hạn giá trị SalesRate tránh config sai
			if (ListItemInfo.SalesRate < 0.0f) ListItemInfo.SalesRate = 0.0f;
			if (ListItemInfo.SalesRate > 1.0f) ListItemInfo.SalesRate = 1.0f;
			ListItemInfo.SizeBMD = Item.attribute("SizeBMD").as_float();
			ListItemInfo.PosX = Item.attribute("PosX").as_float();
			ListItemInfo.PosY = Item.attribute("PosY").as_float();
			ListItemInfo.PriceType = Item.attribute("PriceType").as_int();
			ListItemInfo.Price = Item.attribute("Price").as_int();
			ListItemInfo.IndexItem = SafeGetItem(GET_ITEM(Item.attribute("Type").as_int(), Item.attribute("Index").as_int()));
			ListItemInfo.LvItem = Item.attribute("LvItem").as_int();
			ListItemInfo.Dur = Item.attribute("Dur").as_int();
			ListItemInfo.Skill = Item.attribute("Skill").as_int();
			ListItemInfo.Luck = Item.attribute("Luck").as_int();
			ListItemInfo.Opt = Item.attribute("Opt").as_int();
			ListItemInfo.Exc = Item.attribute("Exc").as_int();
			ListItemInfo.Anc = Item.attribute("Anc").as_int();
			ListItemInfo.lock = Item.attribute("Lock").as_int();

			ListItemInfo.SK[0] = Item.attribute("SK1").as_int();
			ListItemInfo.SK[1] = Item.attribute("SK2").as_int();
			ListItemInfo.SK[2] = Item.attribute("SK3").as_int();
			ListItemInfo.SK[3] = Item.attribute("SK4").as_int();
			ListItemInfo.SK[4] = Item.attribute("SK5").as_int();

			ListItemInfo.SKBonus = Item.attribute("SKBonus").as_int();
			ListItemInfo.HSD = Item.attribute("HSD").as_int();

			ListItemInfo.Class[0] = Item.attribute("DW").as_int();
			ListItemInfo.Class[1] = Item.attribute("DK").as_int();
			ListItemInfo.Class[2] = Item.attribute("ELF").as_int();
			ListItemInfo.Class[3] = Item.attribute("MG").as_int();
			ListItemInfo.Class[4] = Item.attribute("DL").as_int();
			ListItemInfo.Class[5] = Item.attribute("SUM").as_int();
			ListItemInfo.Class[6] = Item.attribute("RF").as_int();
			infoData.ListItemBan.push_back(ListItemInfo);
		}
		this->m_DataSauShop.insert(std::pair<int, DATA_SAUSHOP>(infoData.IndexShop, infoData));
	}

	LogAdd(LOG_BLUE, "[LoadSauShop] [%d] Size %d ", this->Enable, this->m_DataSauShop.size());
}

char* SauCustomShop::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_SAUSHOP>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
	{
		char Error[256];
		wsprintf(Error, "Could not find message %d!", index);
		return Error;
	}
	else
	{
		return it->second.Message;
	}
}
void SauCustomShop::UserSendClientInfo(int aIndex) //Send Danh Sach Moc Nap Ve Client
{

	if (gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0*/)
	{
		return;
	}
	BYTE send[4096];
	PMSG_SAUSHOP_SEND pMsg = { 0 };
	// ---
	pMsg.header.set(0xD5, 0x01, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;


	for (std::map<int, DATA_SAUSHOP>::iterator it = this->m_DataSauShop.begin(); it != this->m_DataSauShop.end(); it++)
	{
		if (it == this->m_DataSauShop.end())
		{
			break;
		}
		ListShopSend info;
		info.IndexShop = it->second.IndexShop;;
		memset(info.Name, 0, sizeof(info.Name));
		memcpy(info.Name, it->second.NameDanhMuc, sizeof(info.Name));
		//LogAdd(LOG_RED, " Shop %s", info.Name);
		if ((size + sizeof(info) >= 4096))
		{
			break;
		}
		pMsg.count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));
	this->GuiThongTinClient(aIndex);
	DataSend(aIndex, send, size);

	//LogAdd(LOG_RED, "SendINfo List Shop %s", gObj[aIndex].Name);
}

void SAUSHOP_ItemByteConvert(BYTE* lpMsg, DATA_ITEMSAUSHOP* Data) // OK
{

	lpMsg[0] = Data->IndexItem & 0xFF;

	lpMsg[1] = 0;
	lpMsg[1] |= Data->LvItem * 8;
	lpMsg[1] |= Data->Skill * 128;
	lpMsg[1] |= Data->Luck * 4;
	lpMsg[1] |= Data->Opt & 3;

	lpMsg[2] = Data->Dur;

	lpMsg[3] = 0;
	lpMsg[3] |= (Data->IndexItem & 0x100) >> 1;
	lpMsg[3] |= ((Data->Opt > 3) ? 0x40 : 0);
	lpMsg[3] |= Data->Exc;

	lpMsg[4] = Data->Anc;

	lpMsg[5] = 0;
	lpMsg[5] |= (Data->IndexItem & 0x1E00) >> 5;
	lpMsg[5] |= ((Data->Exc & 0x80) >> 4);
	lpMsg[5] |= ((Data->HSD & 1) << 2);

	lpMsg[6] = Data->SKBonus;

	lpMsg[7] = Data->SK[0];
	lpMsg[8] = Data->SK[1];
	lpMsg[9] = Data->SK[2];
	lpMsg[10] = Data->SK[3];
	lpMsg[11] = Data->SK[4];
}

void SauCustomShop::SendListShop(int aIndex, int Shop) //Send List SendListNhanThuong
{
	if (!this->Enable)
	{
		//gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(0)); //
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 41");
		return;
	}

	if (gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0*/)
	{
		return;
	}

	BYTE send[8192];
	PMSG_LISTITEMSHOP_SEND pMsg = { 0 };
	// ---
	pMsg.header.set(0xD5, 0x02, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	std::map<int, DATA_SAUSHOP>::iterator it = this->m_DataSauShop.find(Shop);

	if (it == this->m_DataSauShop.end())
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1)); //Khong co thong tin cua moc nap
		return;
	}

	if (it->second.CheckLevel > gObj[aIndex].Level)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(8)); //Khong co thong tin cua moc nap
		return;
	}


	for (std::vector<DATA_ITEMSAUSHOP>::iterator itItem = it->second.ListItemBan.begin(); itItem != it->second.ListItemBan.end(); itItem++)
	{
		if (itItem == it->second.ListItemBan.end())
		{
			break;
		}

		LISTITEMSAUSHOP_SENDINFO info;
		info.MaxBuyDay = itItem->MaxBuyDay;
		info.MaxBuyWeek = itItem->MaxBuyWeek;
		info.MaxBuyMonth = itItem->MaxBuyMonth;
		info.Sales = itItem->Sales;
		info.SalesRate = itItem->SalesRate;
		info.SizeBMD = itItem->SizeBMD;
		info.PosX = itItem->PosX;
		info.PosY = itItem->PosY;
		info.PriceType = itItem->PriceType;
		info.Price = itItem->Price;
		for (int n = 0; n < MAX_CLASS; n++)
		{
			info.Class[n] = gItemManager.CheckItemRequireClassUnick2(n, itItem->IndexItem);
			//LogAdd(LOG_RED, "SendINfo List Vong Quay %d", info.Class[n]);
		}
		info.Index = itItem->IndexItem;
		info.Dur = itItem->Dur;
		SAUSHOP_ItemByteConvert(info.Item, &*itItem);
		time_t t = time(NULL);
		localtime(&t);
		DWORD iTime = (DWORD)t + itItem->HSD * 60;
		if ((itItem->HSD) > 0)
		{
			info.PeriodTime = iTime;
		}
		else
		{
			info.PeriodTime = itItem->HSD;
		}
		if ((size + sizeof(info) >= 8192))
		{
			break;

		}
		pMsg.count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));
	//LogAdd(LOG_RED, "SendINfo List Vong Quay %d", gItemManager.CheckItemRequireClassUnick2(1, 0));
	DataSend(aIndex, send, size);
	// ✅ Gửi luôn dữ liệu `mListGioiHanMua` để UI hiển thị đúng ngay khi mở shop
	this->GuiThongTinClient(aIndex);
}



int compareDates(const char* date1, const char* date2)
{
	int day1, month1, year1;
	int day2, month2, year2;

	sscanf(date1, "%d/%d/%d", &day1, &month1, &year1);
	sscanf(date2, "%d/%d/%d", &day2, &month2, &year2);

	if (year1 > year2) return 1;
	if (year1 < year2) return -1;
	if (month1 > month2) return 1;
	if (month1 < month2) return -1;
	if (day1 > day2) return 1;
	if (day1 < day2) return -1;

	return 0;
}

void SauCustomShop::MuaItem(int aIndex, int Shop, int ViTri)
{

	LPOBJ lpObj = &gObj[aIndex];

	//tm today;
	//time_t ltime;
	//time(&ltime);
	//localtime_s(&today, &ltime);

	//m_Day = today.tm_mday;
	//m_Month = today.tm_mon + 1;
	//m_Year = today.tm_year + 1900;

	//char currentDate[11];
	//sprintf(currentDate, "%02d/%02d/%04d", m_Day, m_Month, m_Year);

	// --- ngày hiện tại (C++98) ---
	char currentDate[11] = { 0 };
	{
		time_t t = time(NULL);
		tm* p = localtime(&t);
		if (p == NULL)
			lpObj->Transaction = 0;
		sprintf(currentDate, "%02d/%02d/%04d", p->tm_mday, p->tm_mon + 1, p->tm_year + 1900);
	}

	if (!this->Enable || lpObj->Interface.type != INTERFACE_NONE || gObj[aIndex].Type != OBJECT_USER || gObjIsConnected(aIndex) == false || gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0/* || gObj[aIndex].IsFakeOnline != 0*/)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(0));
		return;
	}

	if (lpObj->Transaction == 1)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(2));
		return;
	}

	if (lpObj->Interface.type == INTERFACE_CHAOS_BOX
		|| lpObj->Interface.type == INTERFACE_TRADE
		|| lpObj->Interface.type == INTERFACE_WAREHOUSE
		|| lpObj->Interface.type == INTERFACE_PERSONAL_SHOP
		|| lpObj->Interface.type == INTERFACE_CASH_SHOP
		|| lpObj->Interface.type == INTERFACE_TRAINER
		|| lpObj->Interface.use != 0
		|| lpObj->State == OBJECT_DELCMD
		|| lpObj->DieRegen != 0
		|| lpObj->Teleport != 0
		|| lpObj->PShopOpen != 0
		|| lpObj->ChaosLock != 0
		|| lpObj->SkillSummonPartyTime != 0)
	{
		return;
	}

	if (lpObj->Interface.use == 1 && lpObj->Interface.type == INTERFACE_CASH_SHOP)
	{
		lpObj->Interface.use = 0;
		lpObj->Interface.type = INTERFACE_NONE;
		lpObj->Interface.state = 0;

	}


	lpObj->Transaction = 1; // KHÓA giao dịch

	if ((GetTickCount() - lpObj->ClickClientSend) < 1000)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, gMessage.GlobalText(963));//
		lpObj->Transaction = 0;
		return;
	}


	if (gItemManager.ChaosBoxHasItem(lpObj) || gItemManager.TradeHasItem(lpObj))
	{
		lpObj->Transaction = 0;
		return;
	}
	//===================================================


  // --- lấy config shop ---
	std::map<int, DATA_SAUSHOP>::iterator it = this->m_DataSauShop.find(Shop);

	if (it == this->m_DataSauShop.end()) 
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));
		lpObj->Transaction = 0;
		return;
	}
	if (ViTri < 0 || ViTri >= (int)it->second.ListItemBan.size()) 
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));
		lpObj->Transaction = 0;
		return;
	}

	const DATA_ITEMSAUSHOP& item = it->second.ListItemBan[ViTri];

	// --- hết hạn?
	const int cmp = compareDates(currentDate, item.TimeEnd);

	if (cmp > 0)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(9));
		lpObj->Transaction = 0;
		return;
	}

	//================ Add Item
	if (it->second.ListItemBan.empty() == 0)
	{
		if (it->second.ListItemBan[ViTri].MaxBuyDay > 0)
		{
			for (int i = 0; i < 100; i++)
			{
				if (lpObj->LimitShopData[i].IndexItem == it->second.ListItemBan[ViTri].IndexItem && lpObj->LimitShopData[i].ItemLevel == it->second.ListItemBan[ViTri].LvItem)
				{
					if (it->second.ListItemBan[ViTri].MaxBuyDay <= lpObj->LimitShopData[i].ItemCountDay)
					{
						gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(7), lpObj->LimitShopData[i].ItemCountDay, it->second.ListItemBan[ViTri].MaxBuyDay);
						lpObj->Transaction = 0;
						return;
					}
				}

			}
		}

		if (it->second.ListItemBan[ViTri].MaxBuyWeek > 0)
		{
			for (int i = 0; i < 100; i++)
			{
				if (lpObj->LimitShopData[i].IndexItem == it->second.ListItemBan[ViTri].IndexItem && lpObj->LimitShopData[i].ItemLevel == it->second.ListItemBan[ViTri].LvItem)
				{
					if (it->second.ListItemBan[ViTri].MaxBuyWeek <= lpObj->LimitShopData[i].ItemCountWeek)
					{
						gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(7), lpObj->LimitShopData[i].ItemCountWeek, it->second.ListItemBan[ViTri].MaxBuyWeek);
						lpObj->Transaction = 0;
						return;
					}
				}

			}
		}

		if (it->second.ListItemBan[ViTri].MaxBuyMonth > 0)
		{
			for (int i = 0; i < 100; i++)
			{
				if (lpObj->LimitShopData[i].IndexItem == it->second.ListItemBan[ViTri].IndexItem && lpObj->LimitShopData[i].ItemLevel == it->second.ListItemBan[ViTri].LvItem)
				{
					if (it->second.ListItemBan[ViTri].MaxBuyMonth <= lpObj->LimitShopData[i].ItemCountMonth)
					{
						gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(7), lpObj->LimitShopData[i].ItemCountMonth, it->second.ListItemBan[ViTri].MaxBuyMonth);
						lpObj->Transaction = 0;
						return;
					}
				}

			}
		}

		// ✅ KIỂM TRA SỐ DƯ TRƯỚC KHI TRỪ
		DATA_ITEMSAUSHOP& item = it->second.ListItemBan[ViTri];
		//int price = (item.Sales == 1) ? item.Price * (1.0 - item.SalesRate) : item.Price;

		int price = item.Price;

		if (item.Sales == 1)
		{
			double rate = item.SalesRate; // 0.5 = 50%

			if (rate < 0.0) rate = 0.0;
			if (rate > 1.0) rate = 1.0;

			double factor = 1.0 - rate;

			price = (int)(item.Price * factor + 0.5);
		}

		if (price < 0) price = 0;

		bool isEnoughMoney = false;

		switch (item.PriceType)
		{
		case 0: // Zen
			if (lpObj->Money >= price) { isEnoughMoney = true; }
			break;
		case 1: // Wcoin
			if (lpObj->Coin1 >= price) { isEnoughMoney = true; }
			break;
		case 2: // WcoinP
			if (lpObj->Coin2 >= price) { isEnoughMoney = true; }
			break;
		case 3: // GoblinPoint
			if (lpObj->Coin3 >= price) { isEnoughMoney = true; }
			break;
		default:
			break;
		}

		if (!isEnoughMoney)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3), BNumberFormat(price), SauGetMoneyType[item.PriceType]);
			lpObj->Transaction = 0;
			return;
		}

		EFFECT_INFO* lpInfo = gEffectManager.GetInfoByItem(it->second.ListItemBan[ViTri].IndexItem);

		if (lpInfo != 0)
		{
			if (gEffectManager.GetEffect(lpObj, lpInfo->Index) != 0)
			{
				//LogAdd(LOG_GREEN, "%s - Đã tồn tài Buff [%d], chờ hết thời gian", lpObj->Name, lpInfo->Index);

				gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(4));
				lpObj->Transaction = 0;
				return;
			}
		}
		else
		{
			//===Kiem tra thung do
			if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
			{
				gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(6));
				lpObj->Transaction = 0;
				return;
			}
		}

		// ✅ TIẾN HÀNH TRỪ TIỀN (KHÔNG QUA DATASERVER)
		switch (item.PriceType)
		{
		case 0:
			lpObj->Money -= price;
			GCMoneySend(lpObj->Index, lpObj->Money);
			break;
		case 1:
			GDSetCoinSend(lpObj->Index, -price, 0, 0, "Mua Item Shop");
			break;
		case 2:
			GDSetCoinSend(lpObj->Index, 0, -price, 0, "Mua Item Shop");
			break;
		case 3:
			GDSetCoinSend(lpObj->Index, 0, 0, -price, "Mua Item Shop");
			break;

		default:
			break;
		}

		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { it->second.ListItemBan[ViTri].SK[0], it->second.ListItemBan[ViTri].SK[1], it->second.ListItemBan[ViTri].SK[2], it->second.ListItemBan[ViTri].SK[3], it->second.ListItemBan[ViTri].SK[4] };
		/*time_t t = time(NULL);
		localtime(&t);
		DWORD iTime = (DWORD)t + it->second.ListItemBan[ViTri].HSD * 60;*/

		time_t t = time(NULL);
		DWORD iTime = (DWORD)t + item.HSD * 60; // nếu hệ thống mong epoch

		if (lpInfo != 0)
		{
			gEffectManager.AddEffect(lpObj, 1, lpInfo->Index, iTime, 0, 0, 0, 0);
		}
		else
		{
			if (it->second.ListItemBan[ViTri].HSD > 0)
			{
				GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem, it->second.ListItemBan[ViTri].Dur, it->second.ListItemBan[ViTri].Skill, it->second.ListItemBan[ViTri].Luck, it->second.ListItemBan[ViTri].Opt, -1, it->second.ListItemBan[ViTri].Exc, it->second.ListItemBan[ViTri].Anc, 0, 0, ItemSocketOption, it->second.ListItemBan[ViTri].SKBonus, iTime);
			}
			else
			{
				GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem, it->second.ListItemBan[ViTri].Dur, it->second.ListItemBan[ViTri].Skill, it->second.ListItemBan[ViTri].Luck, it->second.ListItemBan[ViTri].Opt, -1, it->second.ListItemBan[ViTri].Exc, it->second.ListItemBan[ViTri].Anc, 0, 0, ItemSocketOption, it->second.ListItemBan[ViTri].SKBonus, 0, it->second.ListItemBan[ViTri].lock);
			}

		}

		if (compareDates(currentDate, it->second.ListItemBan[ViTri].TimeEnd) < 0)
		{
			if (it->second.ListItemBan[ViTri].MaxBuyDay > 0)
			{
				if (this->UpdateListItemBuy(lpObj->Index, it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem, 1, it->second.ListItemBan[ViTri].TimeEnd) == 1)
				{
					this->GuiThongTinClient(lpObj->Index);

				}
			}

		}

		if (compareDates(currentDate, it->second.ListItemBan[ViTri].TimeEnd) < 0)
		{
			if (it->second.ListItemBan[ViTri].MaxBuyWeek > 0)
			{
				if (this->UpdateListItemBuy(lpObj->Index, it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem, 1, it->second.ListItemBan[ViTri].TimeEnd) == 1)
				{
					this->GuiThongTinClient(lpObj->Index);

				}
			}

		}

		if (compareDates(currentDate, it->second.ListItemBan[ViTri].TimeEnd) < 0)
		{
			if (it->second.ListItemBan[ViTri].MaxBuyMonth > 0)
			{
				if (this->UpdateListItemBuy(lpObj->Index, it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem, 1, it->second.ListItemBan[ViTri].TimeEnd) == 1)
				{
					this->GuiThongTinClient(lpObj->Index);

				}
			}

		}


		gLog.Output(LOG_CustomShop, "[CustomShop] Chúc mừng [%s] vừa mua Item [%s] LV: [%d] Dur: [%d] Skill: [%d] Luck: [%d] Opt: [%d] Exc: [%d] Anc: [%d] Lock: [%d] - PriceType: %d / Price: %d",
			lpObj->Name, gItemManager.GetItemName(it->second.ListItemBan[ViTri].IndexItem), it->second.ListItemBan[ViTri].LvItem, it->second.ListItemBan[ViTri].Dur, it->second.ListItemBan[ViTri].Skill,
			it->second.ListItemBan[ViTri].Luck, it->second.ListItemBan[ViTri].Opt, it->second.ListItemBan[ViTri].Exc, it->second.ListItemBan[ViTri].Anc, it->second.ListItemBan[ViTri].lock, it->second.ListItemBan[ViTri].PriceType, it->second.ListItemBan[ViTri].Price);


		lpObj->Transaction = 0;

		//UserSendClientInfo(aIndex);//Update lai thong tin list
		//==Send Effect
		if (this->Firework == 1)
		{
			GCServerCommandSend(lpObj->Index, 0, lpObj->X, lpObj->Y);
		}
		else if (this->Firework == 2)
		{
			GCServerCommandSend(lpObj->Index, 2, lpObj->X, lpObj->Y);
		}
		else if (this->Firework == 3)
		{
			GCServerCommandSend(lpObj->Index, 58, SET_NUMBERHB(lpObj->Index), SET_NUMBERLB(lpObj->Index));
		}
		char tmp[255];
		char tmp2[255];
		wsprintf(tmp, this->GetMessage(5), lpObj->Name, gItemLevel.GetItemName(it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem));
		if (this->Notice == 1) { //Thong Bao trong Sub
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, tmp);
		}
		else if (this->Notice == 2)
		{ //Thong Bao Toan Sub

			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
		}
		else if (this->Notice == 3)
		{ //Thong Bao Toan Sub
			wsprintf(tmp2, "%s %s", gServerInfo.m_ServerName, tmp);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp2);
		}

		
		SendThongTinSaveCustomShop(lpObj->Index);
		GDCharacterInfoSaveSend(lpObj->Index);
		//GCNewCharacterInfoSend(lpObj);
	//	gLog.Output(LOG_SAUSHOP, "[%s] Mua Item[%s] Voi Gia [%d] [%s]", lpObj->Name, gItemManager.GetItemName2(it->second.ListItemBan[ViTri].IndexItem, it->second.ListItemBan[ViTri].LvItem),it->second.ListItemBan[ViTri].Price , SauGetMoneyType[it->second.ListItemBan[ViTri].PriceType]);
		lpObj->ClickClientSend = GetTickCount();
	}
}

void SauCustomShop::LayThongTinListItem(int aIndex)
{


	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Skin Da Mua
	GSSENDDS_GETLIMIT pMsg;

	pMsg.header.set(0xD3, 0x04, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);
	//LogAdd(LOG_RED, "GDGetListBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);

}


void SauCustomShop::NhanThongTinList(CBCUSTOM_LOAD_COUNT* lpMsg) //Nhan KQ tu DS va Cache Info 0xD9, 0x18
{

	if (gObjIsConnected(lpMsg->aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	for (int n = 0; n < lpMsg->count; n++)
	{
		LIMITSHOP_DATA* lpInfo = (LIMITSHOP_DATA*)(((BYTE*)lpMsg) + sizeof(CBCUSTOM_LOAD_COUNT) + (sizeof(LIMITSHOP_DATA) * n));

		lpObj->LimitShopData[n].IndexItem = lpInfo->IndexItem;
		lpObj->LimitShopData[n].ItemLevel = lpInfo->ItemLevel;
		lpObj->LimitShopData[n].ItemCountDay = lpInfo->ItemCountDay;
		lpObj->LimitShopData[n].ItemCountWeek = lpInfo->ItemCountWeek;
		lpObj->LimitShopData[n].ItemCountMonth = lpInfo->ItemCountMonth;
		memcpy(lpObj->LimitShopData[n].DayEnd, lpInfo->DayEnd, sizeof(lpObj->LimitShopData[n].DayEnd));

		//LogAdd(LOG_BLUE, "Set ItemShopLimit (%d) Item (%d) %d ~ %d %s", n, lpObj->LimitShopData[n].IndexItem, lpObj->LimitShopData[n].ItemCountDay, lpObj->LimitShopData[n].ItemLevel, lpObj->LimitShopData[n].DayEnd);

	}

}

bool SauCustomShop::UpdateListItemBuy(int aIndex, int ItemIndex, int Level, int count, const char* Day)
{
	if (!gObjIsConnected(aIndex))
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	// Kiểm tra và cập nhật dữ liệu nếu vật phẩm đã tồn tại
	for (int i = 0; i < 100; i++)
	{
		if (lpObj->LimitShopData[i].IndexItem == ItemIndex && lpObj->LimitShopData[i].ItemLevel == Level)
		{
			lpObj->LimitShopData[i].ItemCountDay += count;
			lpObj->LimitShopData[i].ItemCountWeek += count;
			lpObj->LimitShopData[i].ItemCountMonth += count;
			strncpy(lpObj->LimitShopData[i].DayEnd, Day, sizeof(lpObj->LimitShopData[i].DayEnd) - 1);
			lpObj->LimitShopData[i].DayEnd[sizeof(lpObj->LimitShopData[i].DayEnd) - 1] = '\0'; // Đảm bảo kết thúc chuỗi
			return true;
		}
	}

	// Tìm slot trống để lưu dữ liệu mới
	for (int n = 0; n < 100; n++)
	{
		if (lpObj->LimitShopData[n].IndexItem == -1)
		{
			lpObj->LimitShopData[n].IndexItem = ItemIndex;
			lpObj->LimitShopData[n].ItemLevel = Level;
			lpObj->LimitShopData[n].ItemCountDay = count;
			lpObj->LimitShopData[n].ItemCountWeek = count;
			lpObj->LimitShopData[n].ItemCountMonth = count;
			strncpy(lpObj->LimitShopData[n].DayEnd, Day, sizeof(lpObj->LimitShopData[n].DayEnd) - 1);
			lpObj->LimitShopData[n].DayEnd[sizeof(lpObj->LimitShopData[n].DayEnd) - 1] = '\0'; // Đảm bảo kết thúc chuỗi
			return true;
		}
	}

	// Không có slot trống để thêm dữ liệu
	return false;
}

void SauCustomShop::SendThongTinSaveCustomShop(int aIndex) // Gửi dữ liệu đến DataServer
{
	// ✅ Kiểm tra điều kiện trước khi thực hiện
	if (!this->Enable || gObjIsConnected(aIndex) == false || gObj[aIndex].Type != OBJECT_USER || gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0)
	{
		return;
	}

	BYTE send[4096]; // ✅ Đảm bảo không vượt quá kích thước tối đa
	GSSENDDS_COUNT_SHOP pMsg;
	pMsg.header.set(0xD3, 0x05, 0);
	int size = sizeof(pMsg);

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	pMsg.Count = 0;

	LIMITSHOP_DATA info;

	// ✅ Duyệt qua danh sách item để gửi dữ liệu
	for (int n = 0; n < 100; n++)
	{
		if (gObj[aIndex].LimitShopData[n].IndexItem == -1)
		{
			continue; // ✅ Bỏ qua item không hợp lệ
		}

		// ✅ Kiểm tra trước khi thêm dữ liệu vào bộ đệm
		if (size + sizeof(info) >= sizeof(send))
		{
			break; // ✅ Dừng lại nếu vượt quá bộ nhớ đệm
		}

		// ✅ Sao chép dữ liệu vào cấu trúc `info`
		info.IndexItem = gObj[aIndex].LimitShopData[n].IndexItem;
		info.ItemLevel = gObj[aIndex].LimitShopData[n].ItemLevel;
		info.ItemCountDay = gObj[aIndex].LimitShopData[n].ItemCountDay;
		info.ItemCountWeek = gObj[aIndex].LimitShopData[n].ItemCountWeek;
		info.ItemCountMonth = gObj[aIndex].LimitShopData[n].ItemCountMonth;
		memcpy(info.DayEnd, gObj[aIndex].LimitShopData[n].DayEnd, sizeof(info.DayEnd));

		pMsg.Count++; // ✅ Tăng số lượng item đã gửi
		memcpy(&send[size], &info, sizeof(info)); // ✅ Sao chép dữ liệu vào bộ đệm
		size += sizeof(info);
	}

	// ✅ Cập nhật kích thước gói tin
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	// ✅ Gửi dữ liệu đến DataServer
	gDataServerConnection.DataSend(send, size);
}

void SauCustomShop::GuiThongTinClient(int aIndex) // Gửi thông tin về client
{
	// ✅ Kiểm tra điều kiện trước khi thực hiện
	if (!gObjIsConnected(aIndex) || gObj[aIndex].Type != OBJECT_USER || gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0)
	{
		return;
	}

	BYTE send[4096]; // ✅ Bộ nhớ đệm an toàn
	PMSG_NEW_HEALTH_BAR_SEND pMsg;
	pMsg.header.set(0xFA, 0x21, 0);

	int size = sizeof(pMsg);
	pMsg.count = 0;

	LIMITSHOP_DATA info;

	// ✅ Lặp qua danh sách item với kiểm tra giới hạn bộ nhớ đệm
	for (int n = 0; n < 100; n++)
	{
		if (gObj[aIndex].LimitShopData[n].IndexItem == -1)
		{
			continue;
		}

		// ✅ Kiểm tra trước khi thêm dữ liệu vào bộ đệm
		if (size + sizeof(info) >= sizeof(send))
		{
			break;
		}
		//	LogAdd(LOG_RED, " %d IndexItem", info.IndexItem);
			// ✅ Sao chép dữ liệu item vào cấu trúc `info`
		info.IndexItem = gObj[aIndex].LimitShopData[n].IndexItem;
		info.ItemLevel = gObj[aIndex].LimitShopData[n].ItemLevel;
		info.ItemCountDay = gObj[aIndex].LimitShopData[n].ItemCountDay;
		info.ItemCountWeek = gObj[aIndex].LimitShopData[n].ItemCountWeek;
		info.ItemCountMonth = gObj[aIndex].LimitShopData[n].ItemCountMonth;
		memcpy(info.DayEnd, gObj[aIndex].LimitShopData[n].DayEnd, sizeof(info.DayEnd));

		pMsg.count++; // ✅ Tăng số lượng item đã gửi
		memcpy(&send[size], &info, sizeof(info)); // ✅ Sao chép dữ liệu vào bộ đệm
		size += sizeof(info);
	}

	// ✅ Cập nhật kích thước gói tin
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	memcpy(send, &pMsg, sizeof(pMsg));

	// ✅ Gửi dữ liệu đến client
	DataSend(aIndex, send, size);
}

void SauCustomShop::ResetShopLimits(LPOBJ lpObj, int type)
{
	if (lpObj == NULL)
	{
		LogAdd(LOG_RED, "[ERROR] ResetShopLimits: lpObj is NULL.");
		return;
	}

	const char* resetType = "";

	if (type == 1) resetType = gMessage.GlobalText(2870);
	else if (type == 2) resetType = gMessage.GlobalText(2871);
	else if (type == 3) resetType = gMessage.GlobalText(2870);

	// Kiểm tra dữ liệu LimitShopData trước khi truy cập
	if (lpObj->LimitShopData == NULL)
	{
		LogAdd(LOG_RED, "[CustomShop] Lỗi: LimitShopData NULL cho người chơi %s, tiến hành cấp phát dữ liệu.", lpObj->Name);

		lpObj->LimitShopData = new LIMITSHOP_DATA[100]; // Cấp phát dữ liệu nếu NULL
		memset(lpObj->LimitShopData, 0, sizeof(LIMITSHOP_DATA) * 100);
	}

	for (int n = 0; n < 100; n++) // Duyệt danh sách vật phẩm đã mua
	{
		// Kiểm tra tính hợp lệ của dữ liệu vật phẩm
		if (lpObj->LimitShopData[n].IndexItem < 0 || lpObj->LimitShopData[n].IndexItem >= MAX_ITEM)
		{
			//LogAdd(LOG_RED, "[CustomShop] Lỗi: Vật phẩm không hợp lệ (Index: %d) cho người chơi [%s]",
				//lpObj->LimitShopData[n].IndexItem, lpObj->Name);
			continue; // Bỏ qua vật phẩm không hợp lệ
		}

		if (type == 1) lpObj->LimitShopData[n].ItemCountDay = 0;
		else if (type == 2) lpObj->LimitShopData[n].ItemCountWeek = 0;
		else if (type == 3) lpObj->LimitShopData[n].ItemCountMonth = 0;
	}

	GDCharacterInfoSaveSend(lpObj->Index);
	LogAdd(LOG_GREEN, "[CustomShop] Đã gửi yêu cầu lưu nhân vật [%s] (Index: %d)", lpObj->Name, lpObj->Index);

	GCNewCharacterInfoSend(lpObj);
	LogAdd(LOG_GREEN, "[CustomShop] Đã gửi cập nhật nhân vật [%s]", lpObj->Name);

	SendThongTinSaveCustomShop(lpObj->Index);

	// Gửi cập nhật chỉ đến `lpObj`
	this->GuiThongTinClient(lpObj->Index);

	LogAdd(LOG_BLUE, "[CustomShop] Reset %s cho người chơi [%s].", resetType, lpObj->Name);
}

void SauCustomShop::CheckAndResetShopLimits(LPOBJ lpObj)
{
	if (lpObj == NULL)
	{
		LogAdd(LOG_RED, "[ERROR] lpObj is NULL in CheckAndResetShopLimits");
		return;
	}

	/*if (lpObj->Index < 0 || lpObj->Index >= MAX_OBJECT)
	{
		LogAdd(LOG_RED, "[ERROR] lpObj->Index (%d) out of range in CheckAndResetShopLimits", lpObj->Index);
		return;
	}*/

	static int lastResetDay[MAX_OBJECT] = { -1 };
	static int lastResetWeek[MAX_OBJECT] = { -1 };
	static int lastResetMonth[MAX_OBJECT] = { -1 };

	time_t now = time(0);
	struct tm t;
	localtime_s(&t, &now);

	LogAdd(LOG_BLUE, "[CustomShop] Checking reset for [%s] - Date: %02d/%02d/%04d (WeekDay: %d, YearDay: %d)",
		lpObj->Name, t.tm_mday, t.tm_mon + 1, t.tm_year + 1900, t.tm_wday, t.tm_yday);

	// Kiểm tra reset hàng ngày
	if (t.tm_mday != lastResetDay[lpObj->Index])
	{
		LogAdd(LOG_GREEN, "[CustomShop] Reset daily limits for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetDay[lpObj->Index], t.tm_mday);

		lastResetDay[lpObj->Index] = t.tm_mday;
		lpObj->NhanMocNapNgay = 0;
		lpObj->TongNapNgay = 0;
		this->ResetShopLimits(lpObj, 1); // Reset Ngày
	}
	else
	{
		LogAdd(LOG_BLUE, "[CustomShop] Daily reset not required for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetDay[lpObj->Index], t.tm_mday);
	}

	// Kiểm tra reset hàng tuần (Thứ Hai)
	if (t.tm_wday == 1 && lastResetWeek[lpObj->Index] != t.tm_yday)
	{
		LogAdd(LOG_GREEN, "[CustomShop] Reset weekly limits for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetWeek[lpObj->Index], t.tm_yday);

		lastResetWeek[lpObj->Index] = t.tm_yday;
		lpObj->TongNapTuan = 0;
		this->ResetShopLimits(lpObj, 2); // Reset Tuần
	}
	else
	{
		LogAdd(LOG_BLUE, "[CustomShop] Weekly reset not required for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetWeek[lpObj->Index], t.tm_yday);
	}

	// Kiểm tra reset hàng tháng (Ngày 1)
	if (t.tm_mday == 1 && lastResetMonth[lpObj->Index] != t.tm_mon)
	{
		LogAdd(LOG_GREEN, "[CustomShop] Reset monthly limits for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetMonth[lpObj->Index], t.tm_mon);

		lastResetMonth[lpObj->Index] = t.tm_mon;
		lpObj->TongNapThang = 0;
		this->ResetShopLimits(lpObj, 3); // Reset Tháng
	}
	else
	{
		LogAdd(LOG_BLUE, "[CustomShop] Monthly reset not required for [%s] (Last: %d, Now: %d)",
			lpObj->Name, lastResetMonth[lpObj->Index], t.tm_mon);
	}
}

#endif