#include "stdafx.h"
#include "IGMU_CustomSkinModel.h"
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


BCustomSkinModel gBCustomSkinModel;

void BCustomSkinModel::Load(char* FilePath)
{
	this->BonusPlus = 0;
	SAFE_DELETE(this->m_Config);
	this->m_Config = new CUSTOM_SKIN_CONFIG;

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oCustomSkinModel = file.child("CustomSkinModel");
	this->m_Config->Enable = oCustomSkinModel.attribute("Enable").as_int();
	this->m_Config->Firework = oCustomSkinModel.attribute("Firework").as_int();
	this->m_Config->Notice = oCustomSkinModel.attribute("Notice").as_int();
	strncpy_s(this->m_Config->Msg, oCustomSkinModel.attribute("Msg").as_string(), sizeof(this->m_Config->Msg));

	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oCustomSkinModel.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		CUSTOM_SKIN_MESSAGE info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, CUSTOM_SKIN_MESSAGE>(info.Index, info));
	}

	this->m_SkinModelData.clear();
	pugi::xml_node SkinModel = oCustomSkinModel.child("SkinModel");
	this->BonusPlus = SkinModel.attribute("BonusPlus").as_int();

	for (pugi::xml_node list = SkinModel.child("List"); list; list = list.next_sibling())
	{
		SKIN_MODEL_DATA info;
		static int SkinModeCount = 0;
		info.Index = SkinModeCount;
		info.SkinIndex = list.attribute("SkinIndex").as_int();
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
		strncpy_s(info.NameSkin, list.attribute("NameSkin").as_string(), sizeof(info.NameSkin));
		info.m_DataLevelSkinUp.clear();
		for (pugi::xml_node LevelUp = list.child("LevelUp"); LevelUp; LevelUp = LevelUp.next_sibling())
		{
			DATA_UPLEVEL_SKIN infoLevelUp;
			infoLevelUp.Level = LevelUp.attribute("Level").as_int(1);
			if (infoLevelUp.Level > info.MaxLevel) info.MaxLevel = infoLevelUp.Level;
			infoLevelUp.Coin[0] = LevelUp.attribute("WcoinC").as_int(0);
			infoLevelUp.Coin[1] = LevelUp.attribute("WcoinP").as_int(0);
			infoLevelUp.Coin[2] = LevelUp.attribute("GoblinPoint").as_int(0);
			
			infoLevelUp.ValueOp[0] = LevelUp.attribute("ValueOp1").as_int(0);
			infoLevelUp.ValueOp[1] = LevelUp.attribute("ValueOp2").as_int(0);
			infoLevelUp.ValueOp[2] = LevelUp.attribute("ValueOp3").as_int(0);
			infoLevelUp.ValueOp[3] = LevelUp.attribute("ValueOp4").as_int(0);
			info.m_DataLevelSkinUp.insert(std::pair<int, DATA_UPLEVEL_SKIN>(infoLevelUp.Level, infoLevelUp));
		}

		this->m_SkinModelData.push_back(info);
	}

	LogAdd(LOG_BLUE, "[SkinModel] Enable (%d) Load Count %d", this->m_Config->Enable, this->m_SkinModelData.size());
}

char* BCustomSkinModel::GetMessage(int index) // OK
{
	std::map<int, CUSTOM_SKIN_MESSAGE>::iterator it = this->m_MessageInfoBP.find(index);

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


void BCustomSkinModel::GDGetListBuy(int aIndex)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Skin Da Mua
	GSSENDDS_GETLISTISBUYSKIN pMsg;

	pMsg.header.set(0xD9, 0x01, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.aIndex = aIndex;
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);

	//	LogAdd(LOG_RED, "GDGetListBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);
}
//==Save
void BCustomSkinModel::GDSaveSkinBuy(int aIndex, int SkinIndex , int SkinLevel)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	//==Send DS Get Danh Sach Skin Da Mua
	GSSENDDS_SAVESKINBUY pMsg;

	pMsg.header.set(0xD9, 0x02, sizeof(pMsg));

	memcpy(pMsg.AccountID, gObj[aIndex].Account, sizeof(pMsg.AccountID));
	pMsg.SkinIndex = SkinIndex; //===Save Skin
	pMsg.SkinLevel = SkinLevel; //===Save Level
	gDataServerConnection.DataSend((BYTE*)& pMsg, pMsg.header.size);
	if(SkinLevel > 1 ) this->UpdateLevelIsSkin(aIndex, SkinIndex, SkinLevel); //update vao lv
	//	LogAdd(LOG_RED, "GDGetListBuy %d [%s]", pMsg.aIndex, pMsg.AccountID);
}

void BCustomSkinModel::RecvGDGetListBuy(CBCUSTOM_LOAD_COUNT * lpMsg)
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
		BCUSTOM_SKINMODEL_DATA* lpInfo = (BCUSTOM_SKINMODEL_DATA*)(((BYTE*)lpMsg) + sizeof(CBCUSTOM_LOAD_COUNT) + (sizeof(BCUSTOM_SKINMODEL_DATA) * n));

		this->UpdateListSkinBuy(lpMsg->aIndex, lpInfo->SkinIndex, lpInfo->SkinLevel);
		//LogAdd(LOG_RED, "RecvGDGetListBuy %d Lv %d", lpInfo->SkinIndex, lpInfo->SkinLevel);
	}
}
int BCustomSkinModel::GetVauleOpIsSkin(int aIndex, int SkinIndex, int VauleOp)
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
	int SkinLevel = -1;
	for (int n = 0; n < MAX_BUYSKIN_CB; n++)
	{
		if (lpObj->mInfoBuySkin[n].IsBuy(SkinIndex))
		{
			SkinLevel = lpObj->mInfoBuySkin[n].SkinLevel;
			break;
		}
	}

	SKIN_MODEL_DATA* GetInfoSkin = this->GetInfoSkinModel(lpObj->UserSkinPick);
	if (GetInfoSkin)
	{
		std::map<int, DATA_UPLEVEL_SKIN>::iterator it = GetInfoSkin->m_DataLevelSkinUp.find(SkinLevel);
		if (it != GetInfoSkin->m_DataLevelSkinUp.end())
		{
			return it->second.ValueOp[VauleOp];
			
		}
	}

	return 0;
}
//==== Update Vao List Khi Thao Tac Mua Skin
bool BCustomSkinModel::UpdateListSkinBuy(int aIndex, int SkinIndex, int SkinLevel)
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
	for (int n = 0; n < MAX_BUYSKIN_CB; n++)
	{
		if (lpObj->mInfoBuySkin[n].SkinIndex == -1)
		{
			lpObj->mInfoBuySkin[n].AddListBuySkin(SkinIndex, SkinLevel);
			return 1;
		}
	}
	return 0;
}
int BCustomSkinModel::GetLevelIsSkin(int aIndex, int SkinIndex)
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
	for (int n = 0; n < MAX_BUYSKIN_CB; n++)
	{
		if (lpObj->mInfoBuySkin[n].IsBuy(SkinIndex))
		{
			return lpObj->mInfoBuySkin[n].SkinLevel;
		}

	}
	return 1;
}
int BCustomSkinModel::UpdateLevelIsSkin(int aIndex, int SkinIndex, int SkinLevel)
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
	for (int n = 0; n < MAX_BUYSKIN_CB; n++)
	{
		if (lpObj->mInfoBuySkin[n].IsBuy(SkinIndex))
		{
			lpObj->mInfoBuySkin[n].SkinLevel = SkinLevel;
			break;
		}

	}
	return 1;
}
bool BCustomSkinModel::CheckSkinIsBuy(int aIndex, int SkinIndex)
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
	for (int n = 0; n < MAX_BUYSKIN_CB; n++)
	{
		if (lpObj->mInfoBuySkin[n].IsBuy(SkinIndex))
		{
			return 1;
		}

	}
	return 0;
}

int BCustomSkinModel::GetCBSkinChange(int aIndex)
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
	//=== Set Skin CBLoad
	if (lpObj->UserSkinPick > 0)
	{
		return lpObj->UserSkinPick;
	}
	return -1;
}
//===Get List > Send Client
void BCustomSkinModel::CGListSkinModelSend(int Index)
{
	if (!this->m_Config->Enable || !this->m_SkinModelData.size())
	{
		return;
	}

	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	BYTE send[4096];

	BPMSG_CUSTOM_SKIN_SEND pMsg;

	pMsg.header.set(0xD3, 0x11, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	BCUSTOM_SKINMODEL_DATA info;

	for (int i = 0; i < this->m_SkinModelData.size(); i++)
	{
		info.SkinIndex = this->m_SkinModelData[i].SkinIndex;

		info.StatusBuy = this->CheckSkinIsBuy(Index, this->m_SkinModelData[i].SkinIndex);

		info.SkinLevel = this->GetLevelIsSkin(Index, this->m_SkinModelData[i].SkinIndex);

		pMsg.count++;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);

	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(Index, send, size);

	//LogAdd(LOG_RED, "SendList Model Skin OK !!");
}
SKIN_MODEL_DATA* BCustomSkinModel::GetInfoSkinModel(int SkinIndex)
{
	for (int i = 0; i < this->m_SkinModelData.size(); i++)
	{
		if (this->m_SkinModelData[i].SkinIndex == SkinIndex)
		{
			return &this->m_SkinModelData[i];
		}
	}
	return 0;
}
DATA_UPLEVEL_SKIN* BCustomSkinModel::GetDataSkinInLevel(int SkinLevel, SKIN_MODEL_DATA* Data)
{
	std::map<int, DATA_UPLEVEL_SKIN>::iterator it = Data->m_DataLevelSkinUp.find(SkinLevel);
	if (it != Data->m_DataLevelSkinUp.end())
	{
		return &it->second;
	}
	return 0;
}
//=== Send Info Model Select
void BCustomSkinModel::CGGetInfoSelectSkin(int Index, int SkinIndex)
{
	if (!this->m_Config->Enable)
	{
		return;
	}

	if (gObjIsConnected(Index) == false)
	{
		return;
	}
	
	SKIN_MODEL_DATA* GetInfoSkin = this->GetInfoSkinModel(SkinIndex);

	if (!GetInfoSkin) { return; }

	BYTE send[4096];

	BPMSG_CUSTOM_SKIN_SEND pMsg;

	pMsg.header.set(0xD3, 0x12, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	SKIN_MODEL_DATA_SEND info;

	info.Index = GetInfoSkin->Index;
	info.SkinIndex = GetInfoSkin->SkinIndex;
	info.MaxLevel = GetInfoSkin->MaxLevel;
	info.TypeOp[0] = GetInfoSkin->TypeOp[0];
	info.TypeOp[1] = GetInfoSkin->TypeOp[1];
	info.TypeOp[2] = GetInfoSkin->TypeOp[2];
	info.TypeOp[3] = GetInfoSkin->TypeOp[3];
	strncpy_s(info.NameSkin, GetInfoSkin->NameSkin, sizeof(info.NameSkin));
	//==Get Level Hien Tai 
	int LevelHienTai = this->GetLevelIsSkin(Index, SkinIndex);
	int LevelTiepTheo = ((LevelHienTai + 1 > GetInfoSkin->MaxLevel) ? GetInfoSkin->MaxLevel : LevelHienTai + 1);
	//LogAdd(LOG_RED, "CGGetInfoSelectSkin %d (%d)", SkinIndex, LevelHienTai);
	
	if (this->GetDataSkinInLevel(LevelHienTai, GetInfoSkin)) info.DataLv = *this->GetDataSkinInLevel(LevelHienTai, GetInfoSkin);
	if (this->GetDataSkinInLevel(LevelTiepTheo, GetInfoSkin))info.DataLvNext = *this->GetDataSkinInLevel(LevelTiepTheo, GetInfoSkin);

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
void BCustomSkinModel::ActiveBonusSkin(LPOBJ lpObj, bool flag)
{
	if (flag != 0)
	{
		return;
	}

	//if (lpObj->Map == g_pBattleRoyale.EventMap || lpObj->Map == g_pBattleZombie.EventMap || lpObj->Map == gBEventEndLess.mEventConfigMAP->EventMap)
	//{
	//	//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GetMessage(2255));
	//	return;
	//}

	if (lpObj->UserSkinPick > 0)
	{
		SKIN_MODEL_DATA* GetInfoSkin = this->GetInfoSkinModel(lpObj->UserSkinPick);
		if (!GetInfoSkin) { return; }

		for (int n = 0; n < 4; n++)
		{
			gItemOption.CBInsertOption(lpObj, GetInfoSkin->TypeOp[n], this->GetVauleOpIsSkin(lpObj->Index, lpObj->UserSkinPick,n));
			//LogAdd(LOG_RED, "Active Opt KSin %d +%d", GetInfoSkin->TypeOp[n], this->GetVauleOpIsSkin(lpObj->Index, lpObj->UserSkinPick,n));
		}
		//== Cong them cac skin da su huu
		if (this->BonusPlus)
		{
			for (int i = 0; i < this->m_SkinModelData.size(); i++)
			{
				if (this->m_SkinModelData[i].SkinIndex == lpObj->UserSkinPick)
				{
					continue;
				}
				if (!this->CheckSkinIsBuy(lpObj->Index, this->m_SkinModelData[i].SkinIndex))
				{
					continue;
				}
				for (int n = 0; n < 4; n++)
				{
					gItemOption.CBInsertOption(lpObj, this->m_SkinModelData[i].TypeOp[n], this->GetVauleOpIsSkin(lpObj->Index, this->m_SkinModelData[i].SkinIndex, n));
				}

			}
		}
		//====
	}

	//LogAdd(LOG_RED, "ActiveBonusSkin");
}
//===Thao Tac Mua & Kich Hoat Skin
void BCustomSkinModel::RecvActionSkin(int aIndex, int SkinIndexAction)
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
	//LogAdd(LOG_RED, "RecvActionSkin [%s] %d", lpObj->Name,SkinIndexAction);
	if (SkinIndexAction == -1)
	{
		goto ChangeSkin;
		return;
	}
	bool StatusBuy = this->CheckSkinIsBuy(aIndex, SkinIndexAction);


	if (!StatusBuy && SkinIndexAction != -1) //==Check Buy Skin
	{
		

		SKIN_MODEL_DATA* GetInfoSkin = this->GetInfoSkinModel(SkinIndexAction);
		if (!GetInfoSkin) { return; }
		//LogAdd(LOG_RED, "Skin Chua Mua MaxLevel %d", GetInfoSkin->MaxLevel);
		std::map<int, DATA_UPLEVEL_SKIN>::iterator it = GetInfoSkin->m_DataLevelSkinUp.find(1);
		if (it == GetInfoSkin->m_DataLevelSkinUp.end())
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
			GDSetCoinSend(lpObj->Index, -it->second.Coin[0], 0, 0,  "TruCoinMuaSkin");
		}
		else if (lpObj->Coin2 >= it->second.Coin[1])
		{
			GDSetCoinSend(lpObj->Index, 0, -it->second.Coin[1], 0,  "TruCoinMuaSkin");
		}
		else if (lpObj->Coin3 >= it->second.Coin[2])
		{
			GDSetCoinSend(lpObj->Index, 0, 0, -it->second.Coin[2], "TruCoinMuaSkin");
		}
		else
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
		}

		/*if (it->second.Coin[0] > 0 || it->second.Coin[1] > 0 || it->second.Coin[2] > 0)
		{
			GDSetCoinSend(lpObj->Index, -(it->second.Coin[0]), -(it->second.Coin[1]), -(it->second.Coin[2]),0, "TruCoinMuaSkin");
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
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->m_Config->Msg, lpObj->Name, GetInfoSkin->NameSkin);
		}
		else if (this->m_Config->Notice == 2)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->m_Config->Msg, lpObj->Name, GetInfoSkin->NameSkin);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
		}
		else if (this->m_Config->Notice == 3)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->m_Config->Msg, lpObj->Name, GetInfoSkin->NameSkin);
			wsprintf(tmp2, "%s %s", gServerInfo.m_ServerName, tmp);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp2);
		}

		this->UpdateListSkinBuy(aIndex, SkinIndexAction,1); //=== them vao list da mua
		this->GDSaveSkinBuy(aIndex, SkinIndexAction); //==save sql
		this->CGListSkinModelSend(aIndex);//==Lam moi list
	}
ChangeSkin:
	lpObj->UserSkinPick = (SkinIndexAction == -1) ? 0 : SkinIndexAction;
	gObjectManager.CharacterCalcAttribute(aIndex);
	//===Update Skin Character
	lpObj->Change = SkinIndexAction;
	gObjViewportListProtocolCreate(lpObj);
	gObjectManager.CharacterUpdateMapEffect(lpObj);
	//lpObj->CacheLoadWingPick = 1;
}

void BCustomSkinModel::RecvProtocol(int aIndex, BYTE* aRecv)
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

	XULY_CGPACKET_SKIN* lpMsg = (XULY_CGPACKET_SKIN*)aRecv;

	LPOBJ lpObj = &gObj[aIndex];

	switch (lpMsg->Type)
	{
	case BCustomSkinModel::eGetListModel:
	{
		gBCustomSkinModel.CGListSkinModelSend(aIndex);

	}
		break;
	case BCustomSkinModel::eGetInfoSkin:
	{
		int SkinIndex = lpMsg->ThaoTac;
		if (!SkinIndex) { return; }
		gBCustomSkinModel.CGGetInfoSelectSkin(aIndex, SkinIndex);

	}
		break;
	case BCustomSkinModel::eChangeSkin:
	{
		int SkinIndex = lpMsg->ThaoTac;
		//if (!SkinIndex) { return; }
		gBCustomSkinModel.RecvActionSkin(aIndex, SkinIndex);

	}
		break;
	case BCustomSkinModel::eUpLevelSkin:
	{
		int SkinIndex = lpMsg->ThaoTac;
		if (!SkinIndex) { return; }
		gBCustomSkinModel.UpLevelSkin(aIndex, SkinIndex);

	}
	break;
	default:
		break;
	}
}

void BCustomSkinModel::UpLevelSkin(int aIndex, int SkinIndexAction)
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

	bool StatusBuy = this->CheckSkinIsBuy(aIndex, SkinIndexAction);
	if (!StatusBuy) //==Check Buy Skin
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(2));
		return;
	}


	SKIN_MODEL_DATA* GetInfoSkin = this->GetInfoSkinModel(SkinIndexAction);
	if (!GetInfoSkin) { return; }

	int LevelHienTai = this->GetLevelIsSkin(aIndex, SkinIndexAction);
	//LogAdd(LOG_RED, "(Truoc) UpLevelSkin [%s] %d Lv %d", lpObj->Name, SkinIndexAction, LevelHienTai);

	if (LevelHienTai >= GetInfoSkin->MaxLevel)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(3));
		return;
	}

	std::map<int, DATA_UPLEVEL_SKIN>::iterator it = GetInfoSkin->m_DataLevelSkinUp.find(LevelHienTai+1);
	if (it == GetInfoSkin->m_DataLevelSkinUp.end())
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
		GDSetCoinSend(lpObj->Index, -it->second.Coin[0], 0, 0,  "TruCoinUpSkin");
	}
	else if (lpObj->Coin2 >= it->second.Coin[1])
	{
		GDSetCoinSend(lpObj->Index, 0, -it->second.Coin[1], 0, "TruCoinUpSkin");
	}
	else if (lpObj->Coin3 >= it->second.Coin[2])
	{
		GDSetCoinSend(lpObj->Index, 0, 0, -it->second.Coin[2],  "TruCoinUpSkin");
	}
	else
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2465));
	}

	/*if (it->second.Coin[0] > 0 || it->second.Coin[1] > 0 || it->second.Coin[2] > 0)
	{
		GDSetCoinSend(lpObj->Index, -(it->second.Coin[0]), -(it->second.Coin[1]), -(it->second.Coin[2]),0, "TruCoinUpSkin");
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
	gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(4), GetInfoSkin->NameSkin, LevelHienTai+1);

	this->GDSaveSkinBuy(aIndex, SkinIndexAction, LevelHienTai+1); //==save sql
	this->CGListSkinModelSend(aIndex);//==Lam moi list
	gBCustomSkinModel.CGGetInfoSelectSkin(aIndex, SkinIndexAction);

	LevelHienTai = this->GetLevelIsSkin(aIndex, SkinIndexAction);
}