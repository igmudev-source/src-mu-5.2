#include "StdAfx.h"
#if(MOC_RESET)
#include "IGMU_MocReset.h"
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
#include "ServerInfo.h"
#include "IGMU_CustomChoTroi.h"



gXTMocReset gMocReset;

gXTMocReset::gXTMocReset()
{
}


gXTMocReset::~gXTMocReset()
{
}

void gXTMocReset::LoadFileXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	//--
	//--
	pugi::xml_node oCustomMocNap = file.child("CustomMocReset");
	this->Enable = oCustomMocNap.attribute("Enable").as_int();
	this->Firework = oCustomMocNap.attribute("Firework").as_int();
	this->Notice = oCustomMocNap.attribute("Notice").as_int();
	//= Mess Load
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oCustomMocNap.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_MOCRS info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_MOCRS>(info.Index, info));
	}
	this->m_DataRSSeason.clear();
	pugi::xml_node ConfigMocNapThang = oCustomMocNap.child("ConfigSeason");
	int IndexMocRSThang = 1;
	for (pugi::xml_node MocNapThang = ConfigMocNapThang.child("MocResetSeason"); MocNapThang; MocNapThang = MocNapThang.next_sibling())
	{
		DATA_MOCRS infoData = { 0 };
		infoData.IndexMocRS = IndexMocRSThang++;
		infoData.GiaTriRS = MocNapThang.attribute("SRP").as_int();
		//==Coin Nhan
		pugi::xml_node CoinNhan = MocNapThang.child("CoinNhan");
		infoData.WC = CoinNhan.attribute("WC").as_int();
		infoData.WP = CoinNhan.attribute("WP").as_int();
		infoData.GP = CoinNhan.attribute("GP").as_int();
		infoData.Ruud = CoinNhan.attribute("Ruud").as_int();
		//===ItemNhan
		infoData.ListItemNhan.clear();
		pugi::xml_node ItemNhan = MocNapThang.child("ItemNhan");
		for (pugi::xml_node Item = ItemNhan.child("Item"); Item; Item = Item.next_sibling())
		{
			DATA_ITEMMOCRS ListItemInfo;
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
			infoData.ListItemNhan.push_back(ListItemInfo);
		}
		this->m_DataRSSeason.insert(std::pair<int, DATA_MOCRS>(infoData.IndexMocRS, infoData));
	}
	//====Load Data Moc Nap All
	this->m_DataRS.clear();
	pugi::xml_node ConfigMocNap = oCustomMocNap.child("ConfigMocReset");
	int IndexMocRS = 1;
	for (pugi::xml_node MocNap = ConfigMocNap.child("MocReset"); MocNap; MocNap = MocNap.next_sibling())
	{
		DATA_MOCRS infoData = { 0 };
		infoData.IndexMocRS = IndexMocRS++;
		infoData.GiaTriRS = MocNap.attribute("Resets").as_int();
		//==Coin Nhan
		pugi::xml_node CoinNhan = MocNap.child("CoinNhan");
		infoData.WC = CoinNhan.attribute("WC").as_int();
		infoData.WP = CoinNhan.attribute("WP").as_int();
		infoData.GP = CoinNhan.attribute("GP").as_int();
		infoData.Ruud = CoinNhan.attribute("Ruud").as_int();
		//===ItemNhan
		infoData.ListItemNhan.clear();
		pugi::xml_node ItemNhan = MocNap.child("ItemNhan");
		for (pugi::xml_node Item = ItemNhan.child("Item"); Item; Item = Item.next_sibling())
		{
			DATA_ITEMMOCRS ListItemInfo;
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
			infoData.ListItemNhan.push_back(ListItemInfo);
		}
		this->m_DataRS.insert(std::pair<int, DATA_MOCRS>(infoData.IndexMocRS, infoData));
	}

	LogAdd(LOG_BLUE, "[LoadMocRS] [%d] Size %d ", this->Enable, this->m_DataRS.size());
}

char* gXTMocReset::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_MOCRS>::iterator it = this->m_MessageInfoBP.find(index);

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
void gXTMocReset::UserSendClientInfo(int aIndex, int TypeMocNap) //Send Danh Sach Moc Nap Ve Client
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
	PMSG_MOCRS_SEND pMsg = { 0 };
	// ---
	pMsg.header.set(0xD3, 0x9D, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;
	switch (TypeMocNap)
	{
	/*case gXTMocReset::eNhanMocNgay:
	{
		pMsg.NhanMocRS = gObj[aIndex].NhanMocRSNgay;
		pMsg.TongRS = gObj[aIndex].TongNapNgay;

		for (std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSNgay.begin(); it != this->m_DataRSNgay.end(); it++)
		{
			if (it == this->m_DataRSNgay.end())
			{
				break;
			}
			ListMocRSSend info;
			info.IndexMocRS = it->second.IndexMocRS;;
			info.GiaTriRS = it->second.GiaTriRS;
			if ((size + sizeof(info) >= 4096))
			{
				break;
			}
			pMsg.count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}
	}
	break;
	case gXTMocReset::eNhanMocTuan:
	{
		pMsg.NhanMocRS = gObj[aIndex].NhanMocRSTuan;
		pMsg.TongRS = gObj[aIndex].TongRSTuan;

		for (std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSTuan.begin(); it != this->m_DataRSTuan.end(); it++)
		{
			if (it == this->m_DataRSTuan.end())
			{
				break;
			}
			ListMocRSSend info;
			info.IndexMocRS = it->second.IndexMocRS;;
			info.GiaTriRS = it->second.GiaTriRS;
			if ((size + sizeof(info) >= 4096))
			{
				break;
			}
			pMsg.count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}
	}
	break;*/
	case gXTMocReset::eNhanMocRS:
	{
		pMsg.NhanMocRS = gObj[aIndex].NhanMocRS;
		pMsg.TongRS = gObj[aIndex].Reset;

		for (std::map<int, DATA_MOCRS>::iterator it = this->m_DataRS.begin(); it != this->m_DataRS.end(); it++)
		{
			if (it == this->m_DataRS.end())
			{
				break;
			}
			ListMocRSSend info;
			info.IndexMocRS = it->second.IndexMocRS;;
			info.GiaTriRS = it->second.GiaTriRS;
			if ((size + sizeof(info) >= 4096))
			{
				break;
			}
			pMsg.count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}
	}
	break;
	case gXTMocReset::eNhanMocSeason:
	{
		pMsg.NhanMocRS = gObj[aIndex].NhanMocRSSeason;
		pMsg.TongRS = gObj[aIndex].TongRSSeason;

		for (std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSSeason.begin(); it != this->m_DataRSSeason.end(); it++)
		{
			if (it == this->m_DataRSSeason.end())
			{
				break;
			}
			ListMocRSSend info;
			info.IndexMocRS = it->second.IndexMocRS;;
			info.GiaTriRS = it->second.GiaTriRS;
			if ((size + sizeof(info) >= 4096))
			{
				break;
			}
			pMsg.count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}
	}
	break;
	
	default:
		break;
	}

	if (pMsg.count == 0) return;

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
	//LogAdd(LOG_RED, "SendINfo List Moc Nap %s", gObj[aIndex].Name);
}

void CBMONAP_ItemByteConvert(BYTE* lpMsg, DATA_ITEMMOCRS* Data) // OK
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
DATA_MOCRS* gXTMocReset::GetDataMocNap(int TypeMocNap, int MocNap)
{
	switch (TypeMocNap)
	{
	//case gXTMocReset::eNhanMocNgay:
	//	{
	//		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSNgay.find(MocNap);

	//		if (it != this->m_DataRSNgay.end())
	//		{
	//			return &it->second;
	//		}
	//	}
	//	break;
	//case gXTMocReset::eNhanMocTuan:
	//{
	//	std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSTuan.find(MocNap);

	//	if (it != this->m_DataRSTuan.end())
	//	{
	//		return &it->second;
	//	}
	//}
	//break;
	case gXTMocReset::eNhanMocRS:
	{
		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRS.find(MocNap);

		if (it != this->m_DataRS.end())
		{
			return &it->second;
		}
	}
	break;

	case gXTMocReset::eNhanMocSeason:
	{
		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSSeason.find(MocNap);

		if (it != this->m_DataRSSeason.end())
		{
			return &it->second;
		}
	}
	break;
	
	default:
		break;
	}
	return 0;
}
void gXTMocReset::SendListNhanThuong(int aIndex, int MocNap,int TypeMocNap) //Send List SendListNhanThuong
{
	if (!this->Enable)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(0)); //
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 45");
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
	BYTE send[4096];
	PMSG_LISTTHUONGRS_SEND pMsg = { 0 };
	// ---
	pMsg.header.set(0xD3, 0x9E, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	DATA_MOCRS* DataMocNapGet = this->GetDataMocNap(TypeMocNap,MocNap);


	pMsg.WC = DataMocNapGet->WC;
	pMsg.WP = DataMocNapGet->WP;
	pMsg.GP = DataMocNapGet->GP;
	pMsg.Ruud = DataMocNapGet->Ruud;

	for (std::vector<DATA_ITEMMOCRS>::iterator itItem = DataMocNapGet->ListItemNhan.begin(); itItem != DataMocNapGet->ListItemNhan.end(); itItem++)
	{
		if (itItem == DataMocNapGet->ListItemNhan.end())
		{
			break;
		}

		if (itItem->Class[gObj[aIndex].Class] == 0) //Neu khong phai class duoc active thi bo qua
		{
			continue;
		}
		LISTITEMMOCRS_SENDINFO info;
		info.SizeBMD = itItem->SizeBMD;
		info.Count = itItem->Count;
		info.Index = itItem->IndexItem;
		info.Dur = itItem->Dur;
		CBMONAP_ItemByteConvert(info.Item, &*itItem);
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
	////LogAdd(LOG_RED, "SENDList Phan Thuong Moc Nap %s", gObj[aIndex].Name);
}
bool gXTMocReset::ActionNhanThuong(LPOBJ lpObj, int MocNap,int NhanMocRS,int TongNap, DATA_MOCRS* DataMocNapNhan)
{
	int aIndex = lpObj->Index;

	if ((MocNap - NhanMocRS) > 1)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(2), MocNap - 1); //Nhan MOc Nho hon truoc
		return 0;
	}
	//===Lay Thong Tin Moc Nap

	if (DataMocNapNhan->GiaTriRS > TongNap)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3), BNumberFormat(DataMocNapNhan->GiaTriRS)); //Yeu cau gia tri nap
		return 0;
	}
	if (DataMocNapNhan->IndexMocRS <= NhanMocRS)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(4)); //da nhan roi
		return 0;
	}
	

	//===Set Va thong bao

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
	wsprintf(tmp, this->GetMessage(5), lpObj->Name, BNumberFormat(DataMocNapNhan->GiaTriRS));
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
	//===============Cong Coin
	if (DataMocNapNhan->WC > 0 || DataMocNapNhan->WP > 0 || DataMocNapNhan->GP > 0 || DataMocNapNhan->Ruud > 0)
	{
		GDSetCoinSend(lpObj->Index, DataMocNapNhan->WC, DataMocNapNhan->WP, DataMocNapNhan->GP, "CoinMocRS");
	}

	

	//=====
	//================ Add Item
	if (DataMocNapNhan->ListItemNhan.empty() == 0)
	{
		for (int n = 0; n < DataMocNapNhan->ListItemNhan.size(); n++)
		{
			
			if (DataMocNapNhan->ListItemNhan[n].Class[gObj[aIndex].Class] == 0) //Neu khong phai class duoc active thi bo qua
			{
				continue;
			}

			for (int count = 0; count < DataMocNapNhan->ListItemNhan[n].Count; count++)
			{
				BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { DataMocNapNhan->ListItemNhan[n].SK[0], DataMocNapNhan->ListItemNhan[n].SK[1], DataMocNapNhan->ListItemNhan[n].SK[2], DataMocNapNhan->ListItemNhan[n].SK[3], DataMocNapNhan->ListItemNhan[n].SK[4] };
				time_t t = time(NULL);
				localtime(&t);
				DWORD iTime = (DWORD)t + DataMocNapNhan->ListItemNhan[n].HSD * 60;
				if (DataMocNapNhan->ListItemNhan[n].HSD > 0)
				{
					GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, DataMocNapNhan->ListItemNhan[n].IndexItem, DataMocNapNhan->ListItemNhan[n].LvItem, DataMocNapNhan->ListItemNhan[n].Dur, DataMocNapNhan->ListItemNhan[n].Skill, DataMocNapNhan->ListItemNhan[n].Luck, DataMocNapNhan->ListItemNhan[n].Opt, -1, DataMocNapNhan->ListItemNhan[n].Exc, DataMocNapNhan->ListItemNhan[n].Anc, 0, 0, ItemSocketOption, DataMocNapNhan->ListItemNhan[n].SKBonus, iTime);
				}
				else
				{
					GDCreateItemSendLock(lpObj->Index, 0xEB, (BYTE)lpObj->X, (BYTE)lpObj->Y, DataMocNapNhan->ListItemNhan[n].IndexItem, DataMocNapNhan->ListItemNhan[n].LvItem, DataMocNapNhan->ListItemNhan[n].Dur, DataMocNapNhan->ListItemNhan[n].Skill, DataMocNapNhan->ListItemNhan[n].Luck, DataMocNapNhan->ListItemNhan[n].Opt, -1, DataMocNapNhan->ListItemNhan[n].Exc, DataMocNapNhan->ListItemNhan[n].Anc, 0, 0, ItemSocketOption, DataMocNapNhan->ListItemNhan[n].SKBonus, 0);
				}
			}
		}
	}

	//GDCharacterInfoSaveSend(lpObj->Index);

	return 1;
}


void gXTMocReset::NhanThuongMocNap(int aIndex, int MocNap, int TypeMocNap)
{
	if (!this->Enable)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(0)); //
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 46");
		return;
	}

	if (gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if (gObj[aIndex].IsBot >= 1 ||gObjIsConnected(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	//===Kiem tra thung do
	if (gItemManager.CheckItemInventorySpace(lpObj, 5, 5) == 0)
	{
		//LogAdd(LOG_RED, "[CHECK ERRRO] CheckItemInventorySpace");
		gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(6));
		return;
	}

	//===KIem tra trang thai co duoc add item khong
	if (lpObj->Interface.type != INTERFACE_NONE || lpObj->Interface.use != 0 || lpObj->Transaction == 1 /*|| lpObj->CB_Status == 1*/)
	{
		return;
	}

	if (gItemManager.ChaosBoxHasItem(lpObj) || gItemManager.TradeHasItem(lpObj))
	{
		return;
	}

	//===================================================
	switch (TypeMocNap)
	{
	//case gXTMocReset::eNhanMocNgay:
	//	{
	//		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSNgay.find(MocNap);

	//		if (it == this->m_DataRSNgay.end())
	//		{
	//			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1)); //Khong co thong tin cua moc nap
	//			return;
	//		}

	//		if (this->ActionNhanThuong(lpObj, MocNap, lpObj->NhanMocRSNgay, lpObj->TongNapNgay, &it->second))
	//		{
	//			lpObj->NhanMocRSNgay = MocNap; //Save Moc Nhan
	//		}

	//	}
	//	break;
	//case gXTMocReset::eNhanMocTuan:
	//{
	//	std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSTuan.find(MocNap);

	//	if (it == this->m_DataRSTuan.end())
	//	{
	//		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1)); //Khong co thong tin cua moc nap
	//		return;
	//	}

	//	if (this->ActionNhanThuong(lpObj, MocNap, lpObj->NhanMocRSTuan, lpObj->TongNapTuan, &it->second))
	//	{
	//		lpObj->NhanMocRSTuan = MocNap; //Save Moc Nhan
	//	}

	//}
	//break;

	case gXTMocReset::eNhanMocRS:
	{
		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRS.find(MocNap);

		if (it == this->m_DataRS.end())
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1)); //Khong co thong tin cua moc nap
			return;
		}

		if (this->ActionNhanThuong(lpObj, MocNap, lpObj->NhanMocRS, lpObj->Reset, &it->second))
		{
			lpObj->NhanMocRS = MocNap; //Save Moc Nhan

			LogAdd(LOG_RED, "NhanMocRS %d ~ %d (RS: %d)",lpObj->NhanMocRS, MocNap, lpObj->Reset);
		}

	}
	break;
	case gXTMocReset::eNhanMocSeason:
	{
		std::map<int, DATA_MOCRS>::iterator it = this->m_DataRSSeason.find(MocNap);

		if (it == this->m_DataRSSeason.end())
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1)); //Khong co thong tin cua moc nap
			return;
		}

		if (this->ActionNhanThuong(lpObj, MocNap, lpObj->NhanMocRSSeason, lpObj->TongRSSeason, &it->second))
		{
			lpObj->NhanMocRSSeason = MocNap; //Save Moc Nhan

			LogAdd(LOG_RED, "NhanMocRSSeason %d ~ %d (RS: %d)", lpObj->NhanMocRSSeason, MocNap, lpObj->NhanMocRSSeason);
		}

	}
	break;
	default:
		break;
	}

	GDCharacterInfoSaveSend(lpObj->Index);

	UserSendClientInfo(aIndex, TypeMocNap);//Update lai thong tin list

}

#endif