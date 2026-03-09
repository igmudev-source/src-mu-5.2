#include "stdafx.h"
#if BUOCCHAN
#include "IGMU_ThueVong.h"
#include "MemScript.h"
#include "Util.h"
#include "ObjectManager.h"
#include "Notice.h"
#include "Viewport.h"
#include "DSProtocol.h"
#include "Message.h"
#include "ItemManager.h"
#include "CustomRankUser.h"
#include "GameMain.h"
#include "ServerInfo.h"
#include "CustomMenu.h"
#include "UserPanel.h"
#include "ItemOption.h"

cThueVong ThueVong;

cThueVong::cThueVong()
{
}

cThueVong::~cThueVong()
{
}

void cThueVong::LoadXML(char* FilePath) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oThueVong = file.child("ThueVong");

	this->m_DataNguyenLieu.clear();
	pugi::xml_node oDataYeuCau = oThueVong.child("DataYeuCau");
	for (pugi::xml_node oNguyenLieu = oDataYeuCau.child("NguyenLieu"); oNguyenLieu; oNguyenLieu = oNguyenLieu.next_sibling())
	{
		CACHE_DATA_NGUYEN_LIEU infoNguyenLieu;
		infoNguyenLieu.Index = oNguyenLieu.attribute("Index").as_int(-1);
		infoNguyenLieu.Zen = oNguyenLieu.attribute("Zen").as_int();
		infoNguyenLieu.WC = oNguyenLieu.attribute("WC").as_int();
		infoNguyenLieu.WP = oNguyenLieu.attribute("WP").as_int();
		infoNguyenLieu.GP = oNguyenLieu.attribute("GP").as_int();
		infoNguyenLieu.m_ItemCheck.clear();
		for (pugi::xml_node oItemCheck = oNguyenLieu.child("Item"); oItemCheck; oItemCheck = oItemCheck.next_sibling())
		{
			CACHE_NGUYENLIEUITEM_DATA infoItemCheck;
			infoItemCheck.SL = oItemCheck.attribute("SL").as_int();
			infoItemCheck.Type = oItemCheck.attribute("Type").as_int();
			infoItemCheck.IndexItem = oItemCheck.attribute("IndexItem").as_int();
			infoItemCheck.Level = oItemCheck.attribute("Level").as_int();
			infoItemCheck.Skill = oItemCheck.attribute("Skill").as_int();
			infoItemCheck.Luck = oItemCheck.attribute("Luck").as_int();
			infoItemCheck.Option = oItemCheck.attribute("Option").as_int();
			infoItemCheck.ExlOp = oItemCheck.attribute("ExlOp").as_int();
			infoNguyenLieu.m_ItemCheck.push_back(infoItemCheck);
		}
		this->m_DataNguyenLieu.insert(std::pair<int, CACHE_DATA_NGUYEN_LIEU>(infoNguyenLieu.Index, infoNguyenLieu));
	}


	

	this->m_Data.clear();
	pugi::xml_node oData = oThueVong.child("Data");
	this->BonusPlus = oData.attribute("BonusPlus").as_int();
	for (pugi::xml_node oList = oData.child("List"); oList; oList = oList.next_sibling())
	{
		THUE_VONG_DATA info;
		info.Id = this->m_Data.size();
		info.Skin = oList.attribute("Skin").as_int();
		info.AddPower = oList.attribute("AddPower").as_int();
		info.CheckBuy = 0;

		info.IndexNguyenLieu = oList.attribute("IndexNguyenLieu").as_int();
		info.TypeOp[0] = oList.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = oList.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = oList.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = oList.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = oList.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = oList.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = oList.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = oList.attribute("ValueOp4").as_int(0);
		this->m_Data.push_back(info);
	}

	LogAdd(LOG_BLUE, "[ThueVong] Data Size %d , Nguyen Lieu %d", this->m_Data.size(), this->m_DataNguyenLieu.size());

}

void cThueVong::GDGetListBuy(int aIndex)
{

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//==Send DS Get Danh Sach Skin Da Mua
	GSSENDDS_GETLISTISBUYFLAGNEW pMsg;

	pMsg.header.set(0xD9, 0x05, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Name, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);

	OnLogin(aIndex);
//		LogAdd(LOG_RED, "GDGetListBuy %d [%s]", lpObj->mInfoBuySkin, pMsg.AccountID);
}

void cThueVong::RecvGDGetListBuy(XTCUSTOM_LOAD_COUNT1 * lpMsg)
{

	if (gObjIsConnected(lpMsg->aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	for (int n = 0; n < lpMsg->count; n++)
	{
		BCUSTOM_FLAGNEW_DATA* lpInfo = (BCUSTOM_FLAGNEW_DATA*)(((BYTE*)lpMsg) + sizeof(XTCUSTOM_LOAD_COUNT1) + (sizeof(BCUSTOM_FLAGNEW_DATA) * n));

		this->UpdateListSkinBuy(lpMsg->aIndex, lpInfo->SkinIndex);
	//	LogAdd(LOG_RED, "RecvGDGetListBuy %d", lpInfo->SkinIndex);
	}
	//gBCustomSkinModel.CGListSkinModelSend(lpObj->Index);//Send List Skin
}

bool cThueVong::UpdateListSkinBuy(int aIndex, int SkinIndex)
{
	

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//==CBLoadCustom
	for (int n = 0; n < MAX_BUYVONG_CB; n++)
	{
		if (lpObj->mInfoBuyVong[n].SkinIndex == -1)
		{
			lpObj->mInfoBuyVong[n].AddListBuyVong(SkinIndex);
			return 1;
		}
	}
	return 0;
}

bool cThueVong::CheckSkinIsBuy(int aIndex, int SkinIndex)
{

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	for (int n = 0; n < MAX_BUYVONG_CB; n++)
	{
		if (lpObj->mInfoBuyVong[n].IsBuy(SkinIndex))
		{
			return 1;
		}

	}
	return 0;
}

void cThueVong::GDSaveSkinBuy(int aIndex, int SkinIndex)
{

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Skin Da Mua
	GSSENDDS_GETLISTISBUYFLAGNEW pMsg;

	pMsg.header.set(0xD9, 0x06, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Name, sizeof(pMsg.AccountID));
	pMsg.aIndex = SkinIndex; //===Save Skin Da Mua
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);
	//	LogAdd(LOG_RED, "GDSaveSkinBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);
}


void cThueVong::CGRequestRecv(BYTE* a, int aIndex)
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return;
	}

	PMSG_THUE_VONG_RECV* Data = (PMSG_THUE_VONG_RECV*)a;

	switch (Data->Type)
	{
	case 0x0:
		this->GCInfoSend(Data->Value, aIndex);
		break;
	case 0x1:
		this->BuyProc(Data->Value, aIndex);
		break;
	case 0x2:
		gObjViewportListProtocolCreate(&gObj[aIndex]);
		break;
	case 0x3:
		this->SkinState(Data->Value, aIndex);
		break;
	default:
		break;
	}
}


void cThueVong::GCInfoSend(int a, int aIndex, bool changeskin)
{
	LPOBJ lpObj = &gObj[aIndex];

	PMSG_THUE_VONG_SEND rSend;

	rSend.h.set((LPBYTE)&rSend, 0xFB, 0x96, sizeof(rSend));

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	rSend.Skin = lpObj->HoaVan;

	if (a == -1)
	{
		rSend.Data.Id = -1;
	}
	else
	{
		
		if (a < 0 || a >= this->m_Data.size())
		{
			rSend.Data.Id = -1;
		}
		else
		{
			THUE_VONG_DATA* skin = &this->m_Data[a];

			rSend.Data.Id = skin->Id;
			rSend.Data.Skin = skin->Skin;
			rSend.Data.AddPower = skin->AddPower;
			



			CACHE_DATA_NGUYEN_LIEU* DataNguyenLieu = this->GetNhomNguyenLieu(skin->IndexNguyenLieu);
			if (DataNguyenLieu)
			{
				rSend.Data.Zen = DataNguyenLieu->Zen;
				rSend.Data.WC = DataNguyenLieu->WC;
				rSend.Data.WP = DataNguyenLieu->WP;
				rSend.Data.GP = DataNguyenLieu->GP;
				rSend.Data.IndexNguyenLieu = skin->IndexNguyenLieu;
			}
			else
			{
				rSend.Data.Zen = 0;
				rSend.Data.WC = 0;
				rSend.Data.WP = 0;
				rSend.Data.GP = 0;
				rSend.Data.Power = 0;
				rSend.Data.CongHien = 0;
				rSend.Data.IndexNguyenLieu = -1;
			}
			ZeroMemory(rSend.Data.TypeOp, sizeof(rSend.Data.TypeOp));
			ZeroMemory(rSend.Data.ValueOp, sizeof(rSend.Data.ValueOp));

			for (int n = 0; n < 4; n++)
			{
				if (skin->TypeOp[n] == -1 || skin->ValueOp[n] <= 0) continue;
				rSend.Data.TypeOp[n] = skin->TypeOp[n];
				rSend.Data.ValueOp[n] = skin->ValueOp[n];
				//LogAdd(LOG_RED, "Get Opt %d Vaule %d", rSend.Data.TypeOp[n], rSend.Data.ValueOp[n]);
			}
			rSend.Data.CheckBuy = this->CheckSkinIsBuy(aIndex, skin->Skin);
		}
	}
	
	DataSend(aIndex, (LPBYTE)&rSend, sizeof(rSend));
}

void cThueVong::SkinState(bool state, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if(lpObj->HoaVan == 0)
	{
		return;
	}


	//if (gUserPanel.buttons_active_[13] == 0)
	//{
	//	return;
	//}
	
	THUE_VONG_DATA* skin = this->FindSkin(abs(lpObj->HoaVan));

	if(skin == 0)
	{
		return;
	}
	lpObj->HoaVan *= -1;
	
	gObjViewportListProtocolCreate(lpObj);

	gObjectManager.CharacterUpdateMapEffect(lpObj);

	gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);

	this->GCInfoSend(skin->Id, aIndex);

	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2349));

}

CACHE_DATA_NGUYEN_LIEU* cThueVong::GetNhomNguyenLieu(int index) // OK
{
	std::map<int, CACHE_DATA_NGUYEN_LIEU>::iterator it = this->m_DataNguyenLieu.find(index);

	if (it == this->m_DataNguyenLieu.end())
	{
		return 0;
	}
	else
	{
		return &it->second;
	}
}

bool cThueVong::CheckItemNguyenLieu(LPOBJ lpObj, std::vector<CACHE_NGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem)
{
	bool KQCheck = true;

	for (std::vector<CACHE_NGUYENLIEUITEM_DATA>::iterator it = DataNhomNguyenLieu.begin(); it != DataNhomNguyenLieu.end(); it++)
	{

		if (it->SL > 0)
		{
			if (it->SL > gItemManager.GetItemCountInInventory(lpObj->Index, it->IndexItem, it->Level, it->ExlOp, it->Skill, it->Luck, it->Option))
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2297), it->SL, gItemManager.GetItemName(it->IndexItem));
				KQCheck = false;
				return KQCheck;
			}
		}
	}
	if (ClearItem)
	{
		//==Xoa Item
		if (KQCheck)
		{
			for (std::vector<CACHE_NGUYENLIEUITEM_DATA>::iterator it = DataNhomNguyenLieu.begin(); it != DataNhomNguyenLieu.end(); it++)
			{
				if (it->SL > 0)
				{
					gItemManager.DeleteItemsCount(lpObj->Index, it->IndexItem, it->Level, it->SL, it->ExlOp, it->Skill, it->Luck, it->Option);
				}
			}
		}
	}
	return KQCheck;
}
void cThueVong::BuyProc(int a, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	//if (gUserPanel.buttons_active_[13] == 0)
	//{
	//	return;
	//}


	if (a < 0 || a >= this->m_Data.size())
	{
		//khong co skin nay
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2350));
		return;
	}

	if (lpObj->Interface.type == INTERFACE_CHAOS_BOX
		|| lpObj->Interface.type == INTERFACE_TRADE
		|| lpObj->Interface.type == INTERFACE_PARTY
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
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(659));
		return;
	}
	THUE_VONG_DATA* skin = &this->m_Data[a];
	

	bool StatusBuy = this->CheckSkinIsBuy(aIndex, skin->Skin);

	if (!StatusBuy && skin->Id != -1) //==Check Buy Skin
	{
		
		if (skin->IndexNguyenLieu == -1)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "Không có dữ liệu !!");
			return;
		}

		CACHE_DATA_NGUYEN_LIEU* DataNguyenLieu = this->GetNhomNguyenLieu(skin->IndexNguyenLieu);

		if (!DataNguyenLieu)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "Không có dữ liệu Nguyên Liệu %d!!", skin->IndexNguyenLieu);
			return;
		}

		int ClearNguyenLieu = 0;

		if (!this->CheckItemNguyenLieu(lpObj, this->GetNhomNguyenLieu(skin->IndexNguyenLieu)->m_ItemCheck, ClearNguyenLieu)) // ItemCustom
		{
			return;
		}

		if (lpObj->Money < DataNguyenLieu->Zen)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2293), DataNguyenLieu->Zen);
			return;
		}
		if (lpObj->Coin1 < DataNguyenLieu->WC) //check tien te skin->Price;
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(834), DataNguyenLieu->WC);
			return;
		}
		if (lpObj->Coin2 < DataNguyenLieu->WP) //check tien te skin->Price;
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(835), DataNguyenLieu->WP);
			return;
		}
		if (lpObj->Coin3 < DataNguyenLieu->GP) //check tien te skin->Price;
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(836), DataNguyenLieu->GP);
			return;
		}
		
		//===Clear
		ClearNguyenLieu = true;
		this->CheckItemNguyenLieu(lpObj, this->GetNhomNguyenLieu(skin->IndexNguyenLieu)->m_ItemCheck, ClearNguyenLieu);
		if (DataNguyenLieu->Zen > 0)
		{
			lpObj->Money -= (DataNguyenLieu->Zen);

			GCMoneySend(lpObj->Index, lpObj->Money);
		}
		GDSetCoinSend(lpObj->Index, -DataNguyenLieu->WC, -DataNguyenLieu->WP, -DataNguyenLieu->GP,"MuaHoaVan");
		//lpObj->Power_BuocChan += skin->AddPower;


		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2352));
		this->GDSaveSkinBuy(aIndex, skin->Skin); //==save sql
		this->UpdateListSkinBuy(aIndex, skin->Skin);
	}

	if (skin->Skin == abs(lpObj->HoaVan))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2353));
		return;
	}
	
	lpObj->HoaVan = skin->Skin;

	gObjViewportListProtocolCreate(lpObj);

	gObjectManager.CharacterUpdateMapEffect(lpObj);

	gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);

	gObjectManager.CharacterCalcAttribute(aIndex);

	GDCharacterInfoSaveSend(lpObj->Index);

	this->GCInfoSend(skin->Id, aIndex);

	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2354));

}

THUE_VONG_DATA* cThueVong::FindSkin(int id)
{
	for (int i = 0; i < this->m_Data.size(); i++)
	{
		if (this->m_Data[i].Skin== id)
		{
			return &this->m_Data[i];
		}
	}
	return 0;
}

void cThueVong::OnLogin(int aIndex)
{
	//if (!gUserPanel.buttons_active_[13])
	//{
	//	return;
	//}

	LPOBJ lpObj = &gObj[aIndex];

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	THUE_VONG_DATA* data = this->FindSkin(abs(lpObj->HoaVan));
	if (data != 0)
	{
		gObjViewportListProtocolCreate(lpObj);

		gObjectManager.CharacterUpdateMapEffect(lpObj);
		return;
	}
}
#include "ServerInfo.h"
void cThueVong::CharacterCalc(int aIndex,bool flag)
{

	if (flag != 0)
	{
		return;
	}

	//if (gUserPanel.buttons_active_[13] == 0)
	//{
	//	return;
	//}

	LPOBJ lpObj = &gObj[aIndex];

	//if (lpObj->Map == 101 || lpObj->Map == 107 || lpObj->Map == 108 || lpObj->Map == 109)
	//{
	//	return;
	//}

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

#if(EVENT_END_LESS)
if (lpObj->Map != gBEventEndLess.mEventConfigMAP->EventMap&& lpObj->CB_Status != 0) 
	{//đoạn này xử lý khi nhật vật thoát game sẽ về devias
		return;
	}
#endif

	THUE_VONG_DATA* data = this->FindSkin(abs(lpObj->HoaVan));
	if (data == 0)
	{
		return;
	}

	 THUE_VONG_DATA* skin = &this->m_Data[aIndex];

	 for (std::vector<THUE_VONG_DATA>::iterator it = ThueVong.m_Data.begin(); it != ThueVong.m_Data.end(); it++)
	 {
		  for (int n = 0; n < this->BonusPlus; n++)
			{

				if (lpObj->mInfoBuyVong[n].IsBuy(it->Skin))
				{
					for (int n = 0; n < 4; n++)
					{
						if (it->TypeOp[n] == -1 || it->ValueOp[n] <= 0) continue;
						gItemOption.CBInsertOption(lpObj, it->TypeOp[n], it->ValueOp[n]);
					}
				}

			}
	 }

}



#endif
