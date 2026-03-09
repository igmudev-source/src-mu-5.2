#include "stdafx.h"
#include "IGMU_CustomWingModel.h"
#if(CB_ModelWing)
#include "Message.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "ItemManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Util.h"
#include "Log.h"
#include "ItemLevel.h"
#include "ObjectManager.h"
#include "Map.h"
#include "ServerInfo.h"
#include "MapServerManager.h"
#include "ItemOption.h"
#include "Viewport.h"

BCustomWingModel gBCustomWingModel;

void BCustomWingModel::Load(char* FilePath)
{
	this->BonusPlus = 0;
	SAFE_DELETE(this->m_Config);
	this->m_Config = new CUSTOM_Wing_CONFIG;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oCustomWingModel = file.child("CustomWingModel");
	this->m_Config->Enable = oCustomWingModel.attribute("Enable").as_int();
	this->m_Config->Firework = oCustomWingModel.attribute("Firework").as_int();
	this->m_Config->Notice = oCustomWingModel.attribute("Notice").as_int();
	strncpy_s(this->m_Config->Msg, oCustomWingModel.attribute("Msg").as_string(), sizeof(this->m_Config->Msg));

	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oCustomWingModel.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		CUSTOM_Wing_MESSAGE info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, CUSTOM_Wing_MESSAGE>(info.Index, info));
	}

	this->m_WingModelData.clear();
	pugi::xml_node WingModel = oCustomWingModel.child("WingModel");
	this->BonusPlus = WingModel.attribute("BonusPlus").as_int();
	for (pugi::xml_node list = WingModel.child("List"); list; list = list.next_sibling())
	{
		Wing_MODEL_DATA info;
		static int WingModeCount = 0;
		info.Index = WingModeCount;
		info.WingIndex = list.attribute("WingIndex").as_int();
		//info.Coin[0] = list.attribute("WcoinC").as_int(0);
		//info.Coin[1] = list.attribute("WcoinP").as_int(0);
		//info.Coin[2] = list.attribute("GoblinPoint").as_int(0);

		info.TypeOp[0] = list.attribute("TypeOp1").as_int(0);
		/*info.ValueOp[0] = list.attribute("ValueOp1").as_int(0);*/
		//==
		info.TypeOp[1] = list.attribute("TypeOp2").as_int(0);
		/*info.ValueOp[1] = list.attribute("ValueOp2").as_int(0);*/
		//==
		info.TypeOp[2] = list.attribute("TypeOp3").as_int(0);
		/*info.ValueOp[2] = list.attribute("ValueOp3").as_int(0);*/
		//==
		info.TypeOp[3] = list.attribute("TypeOp4").as_int(0);
		/*info.ValueOp[3] = list.attribute("ValueOp4").as_int(0);*/
		info.MaxLevel = 1;
		strncpy_s(info.NameWing, list.attribute("NameWing").as_string(), sizeof(info.NameWing));
		info.m_DataLevelWingUp.clear();
		for (pugi::xml_node LevelUp = list.child("LevelUp"); LevelUp; LevelUp = LevelUp.next_sibling())
		{
			DATA_UPLEVEL_Wing infoLevelUp;
			infoLevelUp.Level = LevelUp.attribute("Level").as_int(1);
			if (infoLevelUp.Level > info.MaxLevel) info.MaxLevel = infoLevelUp.Level;
			infoLevelUp.Coin[0] = LevelUp.attribute("WcoinC").as_int(0);
			infoLevelUp.Coin[1] = LevelUp.attribute("WcoinP").as_int(0);
			infoLevelUp.Coin[2] = LevelUp.attribute("GoblinPoint").as_int(0);
			
			infoLevelUp.ValueOp[0] = LevelUp.attribute("ValueOp1").as_int(0);
			infoLevelUp.ValueOp[1] = LevelUp.attribute("ValueOp2").as_int(0);
			infoLevelUp.ValueOp[2] = LevelUp.attribute("ValueOp3").as_int(0);
			infoLevelUp.ValueOp[3] = LevelUp.attribute("ValueOp4").as_int(0);
			info.m_DataLevelWingUp.insert(std::pair<int, DATA_UPLEVEL_Wing>(infoLevelUp.Level, infoLevelUp));
		}

		this->m_WingModelData.push_back(info);
	}

	LogAdd(LOG_BLUE, "[WingModel] Enable (%d) Load Count %d", this->m_Config->Enable, this->m_WingModelData.size());
}

char* BCustomWingModel::GetMessage(int index) // OK
{
	std::map<int, CUSTOM_Wing_MESSAGE>::iterator it = this->m_MessageInfoBP.find(index);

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


void BCustomWingModel::GDGetListBuy(int aIndex)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Wing Da Mua
	GSSENDDS_GETLISTISBUYWing pMsg;

	pMsg.header.set(0xD9, 0x03, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);
	//	LogAdd(LOG_RED, "GDGetListBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);
}
//==Save
void BCustomWingModel::GDSaveWingBuy(int aIndex, int WingIndex , int WingLevel)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Wing Da Mua
	GSSENDDS_SAVEWingBUY pMsg;

	pMsg.header.set(0xD9, 0x04, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.WingIndex = WingIndex; //===Save Wing
	pMsg.WingLevel = WingLevel; //===Save Level
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);
	if(WingLevel > 1 ) this->UpdateLevelIsWing(aIndex, WingIndex, WingLevel); //update vao lv
	//	LogAdd(LOG_RED, "GDGetListBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);
}

void BCustomWingModel::RecvGDGetListBuy(CBCUSTOM_LOAD_COUNT * lpMsg)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(lpMsg->aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[lpMsg->aIndex];

	for (int n = 0; n < lpMsg->count; n++)
	{
		BCUSTOM_WingMODEL_DATA* lpInfo = (BCUSTOM_WingMODEL_DATA*)(((BYTE*)lpMsg) + sizeof(CBCUSTOM_LOAD_COUNT) + (sizeof(BCUSTOM_WingMODEL_DATA) * n));

		this->UpdateListWingBuy(lpMsg->aIndex, lpInfo->WingIndex, lpInfo->WingLevel);
		//LogAdd(LOG_RED, "RecvGDGetListBuy %d Lv %d", lpInfo->WingIndex, lpInfo->WingLevel);
	}
	gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
}
int BCustomWingModel::GetVauleOpIsWing(int aIndex, int WingIndex, int VauleOp)
{
	if (!this->m_Config->Enable)
	{
		return 0;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//==CBLoadCustom
	int WingLevel = -1;
	for (int n = 0; n < MAX_BUYWing_CB; n++)
	{
		if (lpObj->mInfoBuyWing[n].IsBuy(WingIndex))
		{
			WingLevel = lpObj->mInfoBuyWing[n].WingLevel;
			break;
		}
	}
	Wing_MODEL_DATA* GetInfoWing = this->GetInfoWingModel(lpObj->UserWingPick);
	if (GetInfoWing)
	{
		std::map<int, DATA_UPLEVEL_Wing>::iterator it = GetInfoWing->m_DataLevelWingUp.find(WingLevel);
		if (it != GetInfoWing->m_DataLevelWingUp.end())
		{
			return it->second.ValueOp[VauleOp];
		}
	}

	return 0;
}
//==== Update Vao List Khi Thao Tac Mua Wing
bool BCustomWingModel::UpdateListWingBuy(int aIndex, int WingIndex, int WingLevel)
{
	if (!this->m_Config->Enable)
	{
		return 0;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//==CBLoadCustom
	for (int n = 0; n < MAX_BUYWing_CB; n++)
	{
		if (lpObj->mInfoBuyWing[n].WingIndex == -1)
		{
			lpObj->mInfoBuyWing[n].AddListBuyWing(WingIndex, WingLevel);
			return 1;
		}
	}
	return 0;
}
int BCustomWingModel::GetLevelIsWing(int aIndex, int WingIndex)
{
	if (!this->m_Config->Enable)
	{
		return 0;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];
	for (int n = 0; n < MAX_BUYWing_CB; n++)
	{
		if (lpObj->mInfoBuyWing[n].IsBuy(WingIndex))
		{
			return lpObj->mInfoBuyWing[n].WingLevel;
		}

	}
	return 1;
}
int BCustomWingModel::UpdateLevelIsWing(int aIndex, int WingIndex, int WingLevel)
{
	if (!this->m_Config->Enable)
	{
		return 0;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];
	for (int n = 0; n < MAX_BUYWing_CB; n++)
	{
		if (lpObj->mInfoBuyWing[n].IsBuy(WingIndex))
		{
			lpObj->mInfoBuyWing[n].WingLevel = WingLevel;
			break;
		}

	}
	return 1;
}
bool BCustomWingModel::CheckWingIsBuy(int aIndex, int WingIndex)
{
	if (!this->m_Config->Enable)
	{
		return 0;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}

	LPOBJ lpObj = &gObj[aIndex];
	for (int n = 0; n < MAX_BUYWing_CB; n++)
	{
		if (lpObj->mInfoBuyWing[n].IsBuy(WingIndex))
		{
			return 1;
		}

	}
	return 0;
}

int BCustomWingModel::GetCBWingChange(int aIndex)
{
	if (!this->m_Config->Enable)
	{
		return -1;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return -1;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//=== Set Wing CBLoad
	if (lpObj->UserWingPick > 0)
	{
		return lpObj->UserWingPick;
	}
	return -1;
}
//===Get List > Send Client
void BCustomWingModel::CGListWingModelSend(int Index)
{
	if (!this->m_Config->Enable || !this->m_WingModelData.size())
	{
		return;
	}

	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	BYTE send[4096];

	BPMSG_CUSTOM_Wing_SEND pMsg;

	pMsg.header.set(0xD3, 0x13, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	BCUSTOM_WingMODEL_DATA info;

	for (int i = 0; i < this->m_WingModelData.size(); i++)
	{
		info.WingIndex = this->m_WingModelData[i].WingIndex;

		info.StatusBuy = this->CheckWingIsBuy(Index, this->m_WingModelData[i].WingIndex);

		info.WingLevel = this->GetLevelIsWing(Index, this->m_WingModelData[i].WingIndex);

		pMsg.count++;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);

	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(Index, send, size);

	//LogAdd(LOG_RED, "SendList Model Wing OK !!");
}
Wing_MODEL_DATA* BCustomWingModel::GetInfoWingModel(int WingIndex)
{
	for (int i = 0; i < this->m_WingModelData.size(); i++)
	{
		if (this->m_WingModelData[i].WingIndex == WingIndex)
		{
			return &this->m_WingModelData[i];
		}
	}
	return 0;
}
DATA_UPLEVEL_Wing* BCustomWingModel::GetDataWingInLevel(int WingLevel, Wing_MODEL_DATA* Data)
{
	std::map<int, DATA_UPLEVEL_Wing>::iterator it = Data->m_DataLevelWingUp.find(WingLevel);
	if (it != Data->m_DataLevelWingUp.end())
	{
		return &it->second;
	}
	return 0;
}
//=== Send Info Model Select
void BCustomWingModel::CGGetInfoSelectWing(int Index, int WingIndex)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(Index) == false)
	{
		return;
	}
	
	Wing_MODEL_DATA* GetInfoWing = this->GetInfoWingModel(WingIndex);

	if (!GetInfoWing) { return; }

	BYTE send[4096];

	BPMSG_CUSTOM_Wing_SEND pMsg;

	pMsg.header.set(0xD3, 0x14, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	Wing_MODEL_DATA_SEND info;

	info.Index = GetInfoWing->Index;
	info.WingIndex = GetInfoWing->WingIndex;
	info.MaxLevel = GetInfoWing->MaxLevel;
	info.TypeOp[0] = GetInfoWing->TypeOp[0];
	info.TypeOp[1] = GetInfoWing->TypeOp[1];
	info.TypeOp[2] = GetInfoWing->TypeOp[2];
	info.TypeOp[3] = GetInfoWing->TypeOp[3];
	strncpy_s(info.NameWing, GetInfoWing->NameWing, sizeof(info.NameWing));
	//==Get Level Hien Tai 
	int LevelHienTai = this->GetLevelIsWing(Index, WingIndex);
	int LevelTiepTheo = ((LevelHienTai + 1 > GetInfoWing->MaxLevel) ? GetInfoWing->MaxLevel : LevelHienTai + 1);
	//LogAdd(LOG_RED, "CGGetInfoSelectWing %d (%d)", WingIndex, LevelHienTai);
	
	if (this->GetDataWingInLevel(LevelHienTai, GetInfoWing)) info.DataLv = *this->GetDataWingInLevel(LevelHienTai, GetInfoWing);
	if (this->GetDataWingInLevel(LevelTiepTheo, GetInfoWing))info.DataLvNext = *this->GetDataWingInLevel(LevelTiepTheo, GetInfoWing);

	pMsg.count++;

	memcpy(&send[size], &info, sizeof(info));
	size += sizeof(info);

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(Index, send, size);

	////LogAdd(LOG_RED, "SENDInfo Select !!");
}
//===Active Dmg Bonus
void BCustomWingModel::ActiveBonusWing(LPOBJ lpObj, bool flag)
{
	if (!this->m_Config->Enable)
	{
		return;
	}


	if (flag != 0)
	{
		return;
	}


	if (lpObj->UserWingPick > 0)
	{
		Wing_MODEL_DATA* GetInfoWing = this->GetInfoWingModel(lpObj->UserWingPick);
		if (!GetInfoWing) { return; }

		for (int n = 0; n < 4; n++)
		{
			gItemOption.CBInsertOption(lpObj, GetInfoWing->TypeOp[n], this->GetVauleOpIsWing(lpObj->Index, lpObj->UserWingPick,n));
		//	LogAdd(LOG_RED, "ActiveBonusWing %d [%d -> %d]", lpObj->UserWingPick, GetInfoWing->TypeOp[n], this->GetVauleOpIsWing(lpObj->Index, lpObj->UserWingPick, n));
		}
		//== Cong them cac Wing da su huu
		if (this->BonusPlus)
		{
			for (int i = 0; i < this->m_WingModelData.size(); i++)
			{
				if (this->m_WingModelData[i].WingIndex == lpObj->UserWingPick)
				{
					continue;
				}
				if (!this->CheckWingIsBuy(lpObj->Index, this->m_WingModelData[i].WingIndex))
				{
					continue;
				}
				for (int n = 0; n < 4; n++)
				{
					gItemOption.CBInsertOption(lpObj, this->m_WingModelData[i].TypeOp[n], this->GetVauleOpIsWing(lpObj->Index, this->m_WingModelData[i].WingIndex, n));
				}

			}
		}
		//====
		//LogAdd(LOG_RED, "ActiveBonusWing %d", lpObj->UserWingPick);
		//gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
	}



}
//===Thao Tac Mua & Kich Hoat Wing
void BCustomWingModel::RecvActionWing(int aIndex, int WingIndexAction)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	//LogAdd(LOG_RED, "RecvActionWing [%s] %d", lpObj->Name,WingIndexAction);
	if (WingIndexAction == -1)
	{
		goto ChangeWing;
		return;
	}
	bool StatusBuy = this->CheckWingIsBuy(aIndex, WingIndexAction);


	if (!StatusBuy && WingIndexAction != -1) //==Check Buy Wing
	{
		

		Wing_MODEL_DATA* GetInfoWing = this->GetInfoWingModel(WingIndexAction);
		if (!GetInfoWing) { return; }
		//LogAdd(LOG_RED, "Wing Chua Mua MaxLevel %d", GetInfoWing->MaxLevel);
		std::map<int, DATA_UPLEVEL_Wing>::iterator it = GetInfoWing->m_DataLevelWingUp.find(1);
		if (it == GetInfoWing->m_DataLevelWingUp.end())
		{
			return;
		}

		//===Del Coin
		if (lpObj->Coin1 < it->second.Coin[0] || lpObj->Coin2 < it->second.Coin[1] || lpObj->Coin3 < it->second.Coin[2])
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.Coin[0], it->second.Coin[1], it->second.Coin[2]);
			return;
		}
		if (lpObj->Coin1 >= it->second.Coin[0])
		{
			GDSetCoinSend(lpObj->Index, -it->second.Coin[0], 0, 0, "TruCoinMuaWing");
		}
		else if (lpObj->Coin2 >= it->second.Coin[1])
		{
			GDSetCoinSend(lpObj->Index, 0, -it->second.Coin[1], 0,  "TruCoinMuaWing");
		}
		else if (lpObj->Coin3 >= it->second.Coin[2])
		{
			GDSetCoinSend(lpObj->Index, 0, 0, -it->second.Coin[2],  "TruCoinMuaWing");
		}
		else
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
		}
		/*if (it->second.Coin[0] > 0 || it->second.Coin[1] > 0 || it->second.Coin[2] > 0)
		{
			GDSetCoinSend(lpObj->Index, -(it->second.Coin[0]), -(it->second.Coin[1]), -(it->second.Coin[2]),0, "TruCoinMuaWing");
		}*/
		//==Send Effect
		if (this->m_Config->Firework == 1)
		{
			GCServerCommandSend(lpObj->Index, 0, lpObj->X, lpObj->Y);
		}
		else if (this->m_Config->Firework == 2)
		{
			GCServerCommandSend(lpObj->Index, 2, lpObj->X, lpObj->Y);
		}
		else if (this->m_Config->Firework == 3)
		{
			GCServerCommandSend(lpObj->Index, 58, SET_NUMBERHB(lpObj->Index), SET_NUMBERLB(lpObj->Index));
		}
		char tmp[255];
		char tmp2[255];
		if (this->m_Config->Notice == 1) { //Thong Bao trong Sub
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->m_Config->Msg, lpObj->Name, GetInfoWing->NameWing);
		}
		else if (this->m_Config->Notice == 2)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->m_Config->Msg, lpObj->Name, GetInfoWing->NameWing);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
		}
		else if (this->m_Config->Notice == 3)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->m_Config->Msg, lpObj->Name, GetInfoWing->NameWing);
			wsprintf(tmp2, "%s %s", gServerInfo.m_ServerName, tmp);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp2);
		}

		this->UpdateListWingBuy(aIndex, WingIndexAction,1); //=== them vao list da mua
		this->GDSaveWingBuy(aIndex, WingIndexAction); //==save sql
		this->CGListWingModelSend(aIndex);//==Lam moi list
	}
ChangeWing:
	lpObj->UserWingPick = (WingIndexAction == -1) ? 0 : WingIndexAction;
	gObjectManager.CharacterCalcAttribute(aIndex);
	////===Update Wing Character
	//lpObj->Change = WingIndexAction;

	gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
	gViewport.GCViewportSimplePlayerSend(lpObj);
	lpObj->CacheLoadWingPick = 1;
}

void BCustomWingModel::RecvProtocol(int aIndex, BYTE* aRecv)
{
	if (!aRecv) return;

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}
	if (!this->m_Config->Enable)
	{
		return;
	}

	XULY_CGPACKET_Wing* lpMsg = (XULY_CGPACKET_Wing*)aRecv;

	LPOBJ lpObj = &gObj[aIndex];

	switch (lpMsg->Type)
	{
	case BCustomWingModel::eGetListModel:
	{
		gBCustomWingModel.CGListWingModelSend(aIndex);

	}
		break;
	case BCustomWingModel::eGetInfoWing:
	{
		int WingIndex = lpMsg->ThaoTac;
		if (!WingIndex) { return; }
		gBCustomWingModel.CGGetInfoSelectWing(aIndex, WingIndex);

	}
		break;
	case BCustomWingModel::eChangeWing:
	{
		int WingIndex = lpMsg->ThaoTac;
		//if (!WingIndex) { return; }
		gBCustomWingModel.RecvActionWing(aIndex, WingIndex);

	}
		break;
	case BCustomWingModel::eUpLevelWing:
	{
		int WingIndex = lpMsg->ThaoTac;
		if (!WingIndex) { return; }
		gBCustomWingModel.UpLevelWing(aIndex, WingIndex);

	}
	break;
	default:
		break;
	}
}

void BCustomWingModel::UpLevelWing(int aIndex, int WingIndexAction)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];

	bool StatusBuy = this->CheckWingIsBuy(aIndex, WingIndexAction);
	if (!StatusBuy) //==Check Buy Wing
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(2));
		return;
	}


	Wing_MODEL_DATA* GetInfoWing = this->GetInfoWingModel(WingIndexAction);
	if (!GetInfoWing) { return; }

	int LevelHienTai = this->GetLevelIsWing(aIndex, WingIndexAction);
	//LogAdd(LOG_RED, "(Truoc) UpLevelWing [%s] %d Lv %d", lpObj->Name, WingIndexAction, LevelHienTai);

	if (LevelHienTai >= GetInfoWing->MaxLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(3));
		return;
	}

	std::map<int, DATA_UPLEVEL_Wing>::iterator it = GetInfoWing->m_DataLevelWingUp.find(LevelHienTai+1);
	if (it == GetInfoWing->m_DataLevelWingUp.end())
	{
		return;
	}

	//===Del Coin
	if (lpObj->Coin1 < it->second.Coin[0] || lpObj->Coin2 < it->second.Coin[1] || lpObj->Coin3 < it->second.Coin[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.Coin[0], it->second.Coin[1], it->second.Coin[2]);
		return;
	}

	if (lpObj->Coin1 >= it->second.Coin[0])
	{
		GDSetCoinSend(lpObj->Index, -it->second.Coin[0], 0, 0,  "TruCoinUpWing");
	}
	else if (lpObj->Coin2 >= it->second.Coin[1])
	{
		GDSetCoinSend(lpObj->Index, 0, -it->second.Coin[1], 0, "TruCoinUpWing");
	}
	else if (lpObj->Coin3 >= it->second.Coin[2])
	{
		GDSetCoinSend(lpObj->Index, 0, 0, -it->second.Coin[2],  "TruCoinUpWing");
	}
	else
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
	}

	/*if (it->second.Coin[0] > 0 || it->second.Coin[1] > 0 || it->second.Coin[2] > 0)
	{
		GDSetCoinSend(lpObj->Index, -(it->second.Coin[0]), -(it->second.Coin[1]), -(it->second.Coin[2]), 0,"TruCoinUpWing");
	}*/
	//==Send Effect
	if (this->m_Config->Firework == 1)
	{
		GCServerCommandSend(lpObj->Index, 0, lpObj->X, lpObj->Y);
	}
	else if (this->m_Config->Firework == 2)
	{
		GCServerCommandSend(lpObj->Index, 2, lpObj->X, lpObj->Y);
	}
	else if (this->m_Config->Firework == 3)
	{
		GCServerCommandSend(lpObj->Index, 58, SET_NUMBERHB(lpObj->Index), SET_NUMBERLB(lpObj->Index));
	}

	//==Thong Bao
	gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(4), GetInfoWing->NameWing, LevelHienTai+1);

	this->GDSaveWingBuy(aIndex, WingIndexAction, LevelHienTai+1); //==save sql
	this->CGListWingModelSend(aIndex);//==Lam moi list
	gBCustomWingModel.CGGetInfoSelectWing(aIndex, WingIndexAction);

	LevelHienTai = this->GetLevelIsWing(aIndex, WingIndexAction);
	gObjectManager.CharacterCalcAttribute(aIndex);
}
#endif