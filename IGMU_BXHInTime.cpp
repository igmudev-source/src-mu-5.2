#include "StdAfx.h"
#include "IGMU_BXHInTime.h"
#include "Monster.h"
#include "ItemManager.h"
#include "ObjectManager.h"
#include "SkillManager.h"
#include "EffectManager.h"
#include "MasterSkillTree.h"
#include "ServerInfo.h"
#include "MemScript.h"
#include "Util.h"
#include "CashShop.h"
#include "Message.h"
#include "Notice.h"
#include "Trade.h"
#include "DSProtocol.h"
#include "Log.h"
#include "ItemLevel.h"
#include "GameMain.h"
#include "CSProtocol.h"
#if(CB_CBXHINTIME)
CBBXHInTime gCBBXHInTime;

CBBXHInTime::CBBXHInTime()
{
}


CBBXHInTime::~CBBXHInTime()
{
}
void CBBXHInTime::LoadXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oCustomRanking = file.child("CustomRanking");
	//= Mess Load
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oCustomRanking.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO>(info.Index, info));
	}
	//===
	this->mDataThuongTop.clear();
	pugi::xml_node DataThuongTop = oCustomRanking.child("DataThuongTop");

	for (pugi::xml_node Nhom = DataThuongTop.child("NhomThuong"); Nhom; Nhom = Nhom.next_sibling())
	{
		DATA_DATATHUONGTOP NhomThuong = { 0 };
		NhomThuong.Group = Nhom.attribute("Group").as_int();
		NhomThuong.ListNhomThuong.clear();
		for (pugi::xml_node Top = Nhom.child("Top"); Top; Top = Top.next_sibling())
		{
			DATA_NHOMTHUONG infoTop = { 0 };
			infoTop.TopMin = Top.attribute("TopMin").as_int();
			infoTop.TopMax = Top.attribute("TopMax").as_int();

			pugi::xml_node CoinNhan = Top.child("CoinNhan");
			infoTop.WC = CoinNhan.attribute("WC").as_int();
			infoTop.WP = CoinNhan.attribute("WP").as_int();
			infoTop.GP = CoinNhan.attribute("GP").as_int();;
			infoTop.Ruud = CoinNhan.attribute("Ruud").as_int();

			infoTop.ListItemNhan.clear();
			pugi::xml_node ItemNhan = Top.child("ItemNhan");
			for (pugi::xml_node Item = ItemNhan.child("Item"); Item; Item = Item.next_sibling())
			{
				DATA_ITEMLIST ListItemInfo;
				ListItemInfo.SizeBMD = Item.attribute("SizeBMD").as_float();
				ListItemInfo.Count = Item.attribute("Count").as_int();
				ListItemInfo.IndexItem = Item.attribute("IndexItem").as_int();
				ListItemInfo.LvItem = Item.attribute("LvItem").as_int();
				ListItemInfo.Dur = Item.attribute("Dur").as_int();
				ListItemInfo.Skill = Item.attribute("Skill").as_int();
				ListItemInfo.Luck = Item.attribute("Luck").as_int();
				ListItemInfo.Opt = Item.attribute("Opt").as_int();
				ListItemInfo.Exc = Item.attribute("Exc").as_int();
				ListItemInfo.Anc = Item.attribute("Anc").as_int();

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
				infoTop.ListItemNhan.push_back(ListItemInfo);
			}
			//LogAdd(LOG_RED, "ListItemNhan %d TopMin %d ~ TopMax %d", infoTop.ListItemNhan.size(), infoTop.TopMin, infoTop.TopMax);
			NhomThuong.ListNhomThuong.push_back(infoTop);
		}
		//LogAdd(LOG_RED, "ListNhomThuong %d", NhomThuong.ListNhomThuong.size());
		this->mDataThuongTop.insert(std::pair<int, DATA_DATATHUONGTOP>(NhomThuong.Group, NhomThuong));
	}

	this->mDataTopTime.clear();
	pugi::xml_node DuaTopTime = oCustomRanking.child("DuaTopTime");

	for (pugi::xml_node Rank = DuaTopTime.child("Rank"); Rank; Rank = Rank.next_sibling())
	{
		DATA_DATATOPTIME info = { 0 };
		info.RankIndex = Rank.attribute("RankIndex").as_int();
		strcpy_s(info.TimeStart, Rank.attribute("TimeStart").as_string());
		strcpy_s(info.TimeEnd, Rank.attribute("TimeEnd").as_string());
		info.ThuongTopGroup = Rank.attribute("ThuongTopGroup").as_int();
		strcpy_s(info.TextEvent, Rank.attribute("TextEvent").as_string());
		strcpy_s(info.NamePoint, Rank.attribute("NamePoint").as_string());
		this->mDataTopTime.insert(std::pair<int, DATA_DATATOPTIME>(info.RankIndex, info));
	}
	LogAdd(LOG_BLUE, "[BXHInTime] DataNhomThuong (%d), DataTopTIme (%d)", this->mDataThuongTop.size(), this->mDataTopTime.size());
}
char* CBBXHInTime::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO>::iterator it = this->m_MessageInfoBP.find(index);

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

// Hàm chuyển đổi chuỗi ngày thành struct tm
std::tm StringToTm(const std::string& dateString) {
	std::tm tm = {};
	std::istringstream ss(dateString);

	//int result = std::sscanf(dateString.c_str(), "%d:%d %d/%d/%d", &tm.tm_hour, &tm.tm_min, &tm.tm_mday, &tm.tm_mon, &tm.tm_year);
	int result = std::sscanf(dateString.c_str(), "%d/%d/%d", &tm.tm_mday, &tm.tm_mon, &tm.tm_year);

	tm.tm_hour = 23;
	tm.tm_min = 59;

	// Chuyển tháng từ 1-12 thành 0-11
	tm.tm_mon -= 1;

	// Chuyển năm từ năm 4 chữ số thành năm - 1900
	tm.tm_year -= 1900;

	return tm;
}

// Hàm đếm ngược số giây
long long CountdownSeconds(const std::string& targetDateString) {
	// Lấy thời gian hiện tại
	std::time_t nowTime = std::time(nullptr);

	// Lấy thời gian cụ thể từ chuỗi ngày đích
	std::tm targetTm = StringToTm(targetDateString);
	std::time_t targetTime = std::mktime(&targetTm);

	// Tính số giây còn lại
	long long secondsRemaining = std::difftime(targetTime, nowTime);

	return (secondsRemaining < 0 ? 0 : secondsRemaining);
}
int CBBXHInTime::GetTimeConLai(int TypeRank)
{
	std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(TypeRank);
	if (it != this->mDataTopTime.end())
	{
		return CountdownSeconds(it->second.TimeEnd);
	}
	return -1;
}
void CBBXHInTime::CheckTypeDuaTopInTime(int TypeRank, int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE send[8192];

	SEND_REQUEST_COUNT pMsg;

	pMsg.header.set(0xD3, 0x7F, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	pMsg.TypeRequest = eSendTextBXHInTime;

	pMsg.TypeRank = TypeRank;

	pMsg.TimeConLai = this->GetTimeConLai(TypeRank);

	std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(TypeRank);

	DATA_DATATOPTIME info;

	if (it != this->mDataTopTime.end())
	{
		info = it->second;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;

	}


	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(lpObj->Index, send, size);
}

//==0xD9 -> 0x21 (DSProtocol.cpp)
void CBBXHInTime::RecvDataServer(BYTE * Recv)
{
	if (!Recv) return;

	SEND_REQUEST_COUNT* lpMsg = (SEND_REQUEST_COUNT*)Recv;
	if (!OBJECT_RANGE(lpMsg->aIndex))
	{
		return;
	}

	if (gObjIsConnected(lpMsg->aIndex) == false)
	{
		return;
	}
	switch (lpMsg->TypeRequest)
	{
	case CBBXHInTime::eSaveBXHTop:
		break;
	case CBBXHInTime::eGetBXHTop:
	{
		LPOBJ lpObj = &gObj[lpMsg->aIndex];

		BYTE send[8192];

		SEND_REQUEST_COUNT pMsg;

		pMsg.header.set(0xD3, 0x7F, 0);

		int size = sizeof(pMsg);

		pMsg.Count = 0;

		pMsg.TypeRequest = lpMsg->TypeRequest;

		pMsg.TimeConLai = this->GetTimeConLai(lpMsg->TypeRank);

		pMsg.TypeRank = lpMsg->TypeRank;

		DATA_SEND_BXHTIME info;

		for (int n = 0; n < lpMsg->Count; n++)
		{
			DATA_SEND_BXHTIME* lpInfo = (DATA_SEND_BXHTIME*)(((BYTE*)lpMsg) + sizeof(SEND_REQUEST_COUNT) + (sizeof(DATA_SEND_BXHTIME) * n));
			info = *lpInfo;
			//LogAdd(LOG_RED, "DataTop %s %d", info.Account, info.TotalPoint);
			if ((size + sizeof(info)) >= 8192) break;
			pMsg.Count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);

		}
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		// ---
		memcpy(send, &pMsg, sizeof(pMsg));

		DataSend(lpObj->Index, send, size);
	}
	break;
	case CBBXHInTime::eNhanQuaTop:
	{

		LPOBJ lpObj = &gObj[lpMsg->aIndex];
		std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(lpMsg->TypeRank);
		if (it == this->mDataTopTime.end())
		{
			gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(0), lpMsg->TypeRank);
			return;
		}

		if (lpMsg->Count == 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(5));
			return;
		}
		else
		{
			for (int n = 0; n < lpMsg->Count; n++)
			{

				DATA_SEND_BXHTIME* lpInfo = (DATA_SEND_BXHTIME*)(((BYTE*)lpMsg) + sizeof(SEND_REQUEST_COUNT) + (sizeof(DATA_SEND_BXHTIME) * n));
				if (lpInfo->TimeNhan != 0)
				{
					gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2));
					return;
				}


				//LogAdd(LOG_RED, "Name %s Nhan Thuong TOp %d / count %d TimeNhan %d ID %d", lpInfo->Name, lpInfo->CustomRanking, lpMsg->Count, lpInfo->TimeNhan, lpInfo->SSTID);

				DATA_NHOMTHUONG* NhomThuong = this->GetDataNhomThuong(it->second.ThuongTopGroup, lpInfo->CustomRanking);
				if (!NhomThuong)
				{
					gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(3));
					return;
				}
				//===============Cong Coin
				if (NhomThuong->WC > 0 || NhomThuong->WP > 0 || NhomThuong->GP > 0)
				{
					GDSetCoinSend(lpObj->Index, NhomThuong->WC, NhomThuong->WP, NhomThuong->GP, "CoinBXHInTIme");
				}
				if (NhomThuong->Ruud > 0)
				{
					//gCashShop.GDCashShopAddPointSaveSend(lpObj->Index, 0, 0, 0, 0, NhomThuong->Ruud);
					GDSetCoinSend(lpObj->Index, 0, 0, 0, "CoinBXHInTIme");
					//-- Ruud Update
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "[Ruud] Add Coin %d", NhomThuong->Ruud);

				}
				if (NhomThuong->ListItemNhan.empty() == 0)
				{

					for (int n = 0; n < NhomThuong->ListItemNhan.size(); n++)
					{
						if (NhomThuong->ListItemNhan[n].Class[lpObj->Class] == 0) //Neu khong phai class duoc active thi bo qua
						{
							continue;
						}

						for (int count = 0; count < NhomThuong->ListItemNhan[n].Count; count++)
						{
							BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { NhomThuong->ListItemNhan[n].SK[0],NhomThuong->ListItemNhan[n].SK[1], NhomThuong->ListItemNhan[n].SK[2], NhomThuong->ListItemNhan[n].SK[3], NhomThuong->ListItemNhan[n].SK[4] };
							time_t t = time(NULL);
							localtime(&t);
							DWORD iTime = (DWORD)t + NhomThuong->ListItemNhan[n].HSD * 60;
							if (NhomThuong->ListItemNhan[n].HSD > 0)
							{
								GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, NhomThuong->ListItemNhan[n].IndexItem, NhomThuong->ListItemNhan[n].LvItem, NhomThuong->ListItemNhan[n].Dur, NhomThuong->ListItemNhan[n].Skill, NhomThuong->ListItemNhan[n].Luck, NhomThuong->ListItemNhan[n].Opt, -1, NhomThuong->ListItemNhan[n].Exc, NhomThuong->ListItemNhan[n].Anc, 0, 0, ItemSocketOption, NhomThuong->ListItemNhan[n].SKBonus, iTime);
							}
							else
							{
								GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, NhomThuong->ListItemNhan[n].IndexItem, NhomThuong->ListItemNhan[n].LvItem, NhomThuong->ListItemNhan[n].Dur, NhomThuong->ListItemNhan[n].Skill, NhomThuong->ListItemNhan[n].Luck, NhomThuong->ListItemNhan[n].Opt, -1, NhomThuong->ListItemNhan[n].Exc, NhomThuong->ListItemNhan[n].Anc, 0, 0, ItemSocketOption, NhomThuong->ListItemNhan[n].SKBonus, 0);
							}
						}
					}
				}
				//===Send DS Save lai thoi gian nhan
				this->SendSaveTimeNhanQua(lpObj->Index, lpInfo->SSTID);
				gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(7), lpInfo->CustomRanking);
				return;
			}
		}
	}
	break;
	default:
		break;
	}
}
CBBXHInTime::DATA_NHOMTHUONG* CBBXHInTime::GetDataNhomThuong(int Group, int Top)
{
	CBBXHInTime::DATA_DATATHUONGTOP* DataThuongTop = this->GetDataThuongTop(Group);

	if (!DataThuongTop) return 0;

	for (std::vector<DATA_NHOMTHUONG>::iterator itNhomThuong = DataThuongTop->ListNhomThuong.begin(); itNhomThuong != DataThuongTop->ListNhomThuong.end(); itNhomThuong++)
	{
		if (Top >= itNhomThuong->TopMin && Top <= itNhomThuong->TopMax)
		{
			return &*itNhomThuong;
		}
	}
	return 0;
}
CBBXHInTime::DATA_DATATHUONGTOP* CBBXHInTime::GetDataThuongTop(int Group)
{
	std::map<int, CBBXHInTime::DATA_DATATHUONGTOP>::iterator it = this->mDataThuongTop.find(Group);
	if (it != this->mDataThuongTop.end())
	{
		return &it->second;
	}
	return 0;
}

void CBBXHInTime::ItemByteConvert(BYTE * lpMsg, DATA_ITEMLIST * Data) // OK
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
void CBBXHInTime::SendSaveTimeNhanQua(int aIndex, int ID)
{
	BYTE send[4096];
	REQUEST_INFO pMsg;
	pMsg.header.set(0xD9, 0x21, 0);
	int size = sizeof(pMsg);
	memcpy(pMsg.Account, gObj[aIndex].Account, sizeof(pMsg.Account));
	memcpy(pMsg.Name, gObj[aIndex].Name, sizeof(pMsg.Name));
	pMsg.aIndex = aIndex;
	pMsg.TypeRequest = CBBXHInTime::eSaveTimeNhanQua;
	pMsg.Count = 0;

	GS_SENDSAVE_TOP info;

	info.TypeRank = -1;
	info.CountPoint = ID;

	memcpy(&send[size], &info, sizeof(info));
	size += sizeof(info);
	pMsg.Count++;

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	gDataServerConnection.DataSend(send, size);
}
void CBBXHInTime::SendSaveBXHTop(int aIndex, int TypeTop, int CountPoint) //Save Top BXH
{
	BYTE send[4096];
	REQUEST_INFO pMsg;
	pMsg.header.set(0xD9, 0x21, 0);
	int size = sizeof(pMsg);
	memcpy(pMsg.Account, gObj[aIndex].Account, sizeof(pMsg.Account));
	memcpy(pMsg.Name, gObj[aIndex].Name, sizeof(pMsg.Name));
	pMsg.aIndex = aIndex;
	pMsg.TypeRequest = CBBXHInTime::eSaveBXHTop;
	pMsg.Count = 0;

	GS_SENDSAVE_TOP info;

	info.TypeRank = TypeTop;
	info.CountPoint = CountPoint;

	memcpy(&send[size], &info, sizeof(info));
	size += sizeof(info);
	pMsg.Count++;

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	gDataServerConnection.DataSend(send, size);
}
//==0xD3 -> 0x7B (Protocol.cpp)
void CBBXHInTime::RecvClient(BYTE * Recv, int aIndex)
{
	if (!Recv) return;
	CLIENT_CGPACKET* lpMsg = (CLIENT_CGPACKET*)Recv;
	int TypeRank = lpMsg->ThaoTac;
	int Ranking = lpMsg->Rank;
	if (!OBJECT_RANGE(aIndex))
	{
		return;
	}
	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	switch (lpMsg->Type)
	{
	case CBBXHInTime::eSaveBXHTop: //Get List Item Top
	{
		if (Ranking == -1) return;
		std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(TypeRank);
		if (it == this->mDataTopTime.end())
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(0), TypeRank);
			return;
		}
		CBBXHInTime::DATA_DATATHUONGTOP* DataThuongTop = this->GetDataThuongTop(it->second.ThuongTopGroup);

		if (!DataThuongTop)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(3));
			return;
		}

		//LogAdd(LOG_RED, "GET THuong Top %d TypeRank %d", Ranking, TypeRank);

		for (std::vector<DATA_NHOMTHUONG>::iterator itNhomThuong = DataThuongTop->ListNhomThuong.begin(); itNhomThuong != DataThuongTop->ListNhomThuong.end(); itNhomThuong++)
		{
			if (Ranking >= itNhomThuong->TopMin && Ranking <= itNhomThuong->TopMax)
			{
				BYTE send[4096];
				PMSG_CBLISTTHUONG_SEND pMsg = { 0 };
				// ---
				pMsg.header.set(0xD3, 0x7E, 0);

				int size = sizeof(pMsg);

				pMsg.count = 0;

				pMsg.WC = itNhomThuong->WC;
				pMsg.WP = itNhomThuong->WP;
				pMsg.GP = itNhomThuong->GP;
				pMsg.Ruud = itNhomThuong->Ruud;
				pMsg.RankTop = Ranking;
				for (std::vector<DATA_ITEMLIST>::iterator itItem = itNhomThuong->ListItemNhan.begin(); itItem != itNhomThuong->ListItemNhan.end(); itItem++)
				{
					if (itItem == itNhomThuong->ListItemNhan.end())
					{
						break;
					}

					if (itItem->Class[gObj[aIndex].Class] == 0) //Neu khong phai class duoc active thi bo qua
					{
						continue;
					}

					LISTITEMMOCNAP_SENDINFO info;
					info.SizeBMD = itItem->SizeBMD;
					info.Count = itItem->Count;
					info.Index = itItem->IndexItem;
					info.Dur = itItem->Dur;
					this->ItemByteConvert(info.Item, &*itItem);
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

				DataSend(aIndex, send, size);
				return;
			}
		}
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4));
		return;
	}
	break;
	case CBBXHInTime::eGetBXHTop:
	{
		std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(TypeRank);
		if (it == this->mDataTopTime.end())
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(0), TypeRank);
			return;
		}
		BYTE send[4096];
		REQUEST_INFO pMsg;
		pMsg.header.set(0xD9, 0x21, 0);
		int size = sizeof(pMsg);
		memcpy(pMsg.Account, gObj[aIndex].Account, sizeof(pMsg.Account));
		memcpy(pMsg.Name, gObj[aIndex].Name, sizeof(pMsg.Name));
		pMsg.aIndex = aIndex;
		pMsg.TypeRequest = CBBXHInTime::eGetBXHTop;
		pMsg.Count = 0;

		GS_GET_BXHTOP info;

		info.TypeRank = TypeRank;
		memcpy(info.StartTime, it->second.TimeStart, sizeof(info.StartTime));
		memcpy(info.EndTime, it->second.TimeEnd, sizeof(info.EndTime));

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;

		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		// ---
		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}
	break;
	case CBBXHInTime::eNhanQuaTop:
	{
		std::map<int, DATA_DATATOPTIME>::iterator it = this->mDataTopTime.find(TypeRank);
		if (it == this->mDataTopTime.end())
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(0), TypeRank);
			return;
		}
		if (this->GetTimeConLai(TypeRank) > 0)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(6));
			return;
		}
		//===Kiem tra thung do
		if (gItemManager.CheckItemInventorySpace(&gObj[aIndex], 4, 4) == 0)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(1));
			return;
		}

		BYTE send[4096];
		REQUEST_INFO pMsg;
		pMsg.header.set(0xD9, 0x21, 0);
		int size = sizeof(pMsg);
		memcpy(pMsg.Account, gObj[aIndex].Account, sizeof(pMsg.Account));
		memcpy(pMsg.Name, gObj[aIndex].Name, sizeof(pMsg.Name));
		pMsg.aIndex = aIndex;
		pMsg.TypeRequest = CBBXHInTime::eNhanQuaTop;
		pMsg.Count = 0;

		GS_GET_BXHTOP info;

		info.TypeRank = TypeRank;
		memcpy(info.StartTime, it->second.TimeStart, sizeof(info.StartTime));
		memcpy(info.EndTime, it->second.TimeEnd, sizeof(info.EndTime));

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.Count++;

		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		// ---
		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}
	break;
	default:
		break;
	}
}
#endif

