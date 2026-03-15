// CustomStore.cpp: implementation of the CCustomStore class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CustomStore.h"
#include "CashShop.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "MasterSkillTree.h"
#include "Message.h"
#include "Notice.h"
#include "PcPoint.h"
#include "ServerInfo.h"
#include "SocketManager.h"
#include "Util.h"
#include "IGMU_CustomItemBank.h"
#include "TransactionSafeSystem.h"
#include "InventoryLock.h"

CCustomStore gCustomStore;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCustomStore::CCustomStore() // OK
{

}

CCustomStore::~CCustomStore() // OK
{

}

void CCustomStore::ReadCustomStoreInfo(char* section, char* path) // OK
{
	this->m_CustomStoreMapZone = GetPrivateProfileInt(section,"CustomStoreMapZone",0,path);

	this->m_CustomStoreTime[0] = GetPrivateProfileInt(section, "CustomStoreTime_AL0", 0, path);

	this->m_CustomStoreTime[1] = GetPrivateProfileInt(section, "CustomStoreTime_AL1", 0, path);

	this->m_CustomStoreTime[2] = GetPrivateProfileInt(section, "CustomStoreTime_AL2", 0, path);

	this->m_CustomStoreTime[3] = GetPrivateProfileInt(section, "CustomStoreTime_AL3", 0, path);

	GetPrivateProfileString(section, "CustomStoreCommandJoBSyntax", "", this->m_CustomStoreCommandJoBSyntax, sizeof(this->m_CustomStoreCommandJoBSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandJoSSyntax", "", this->m_CustomStoreCommandJoSSyntax, sizeof(this->m_CustomStoreCommandJoSSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandJoCSyntax", "", this->m_CustomStoreCommandJoCSyntax, sizeof(this->m_CustomStoreCommandJoCSyntax), path);

#if(GAMESERVER_UPDATE>=501)

	GetPrivateProfileString(section, "CustomStoreCommandWCCSyntax", "", this->m_CustomStoreCommandWCCSyntax, sizeof(this->m_CustomStoreCommandWCCSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandWCPSyntax", "", this->m_CustomStoreCommandWCPSyntax, sizeof(this->m_CustomStoreCommandWCPSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandWCGSyntax", "", this->m_CustomStoreCommandWCGSyntax, sizeof(this->m_CustomStoreCommandWCGSyntax), path);

#else

	GetPrivateProfileString(section, "CustomStoreCommandWCCSyntax", "", this->m_CustomStoreCommandWCCSyntax, sizeof(this->m_CustomStoreCommandWCCSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandWCPSyntax", "", this->m_CustomStoreCommandWCPSyntax, sizeof(this->m_CustomStoreCommandWCPSyntax), path);

	GetPrivateProfileString(section, "CustomStoreCommandPCPSyntax", "", this->m_CustomStoreCommandWCGSyntax, sizeof(this->m_CustomStoreCommandWCGSyntax), path);

#endif

	GetPrivateProfileString(section, "CustomStoreJoBName", "", this->m_CustomStoreJoBName, sizeof(this->m_CustomStoreJoBName), path);

	GetPrivateProfileString(section, "CustomStoreJoSName", "", this->m_CustomStoreJoSName, sizeof(this->m_CustomStoreJoSName), path);

	GetPrivateProfileString(section, "CustomStoreJoCName", "", this->m_CustomStoreJoCName, sizeof(this->m_CustomStoreJoCName), path);

#if(GAMESERVER_UPDATE>=501)

	GetPrivateProfileString(section, "CustomStoreWCCName", "", this->m_CustomStoreWCCName, sizeof(this->m_CustomStoreWCCName), path);

	GetPrivateProfileString(section, "CustomStoreWCPName", "", this->m_CustomStoreWCPName, sizeof(this->m_CustomStoreWCPName), path);

	GetPrivateProfileString(section, "CustomStoreWCGName", "", this->m_CustomStoreWCGName, sizeof(this->m_CustomStoreWCGName), path);

#else

	GetPrivateProfileString(section, "CustomStoreWCCName", "", this->m_CustomStoreWCCName, sizeof(this->m_CustomStoreWCCName), path);

	GetPrivateProfileString(section, "CustomStoreWCPName", "", this->m_CustomStoreWCPName, sizeof(this->m_CustomStoreWCPName), path);

	GetPrivateProfileString(section, "CustomStorePCPName", "", this->m_CustomStoreWCGName, sizeof(this->m_CustomStoreWCGName), path);

#endif

}

bool CCustomStore::BeginStoreTransaction(int aIndex)
{
	if (gTransaction[aIndex].ShopProcessing )
	{
	//	LogAdd(LOG_RED, "BeginStoreTransaction");
		return false;
	}

	gTransaction[aIndex].ShopProcessing = true;
	return true;
}

void CCustomStore::EndStoreTransaction(int aIndex)
{
	//LogAdd(LOG_RED, "EndStoreTransaction");
	gTransaction[aIndex].ShopProcessing = false;
}


bool CCustomStore::CommandCustomStore(LPOBJ lpObj, char* arg) // OK
{
	char mode[32] = { 0 };

	gCommandManager.GetString(arg, mode, sizeof(mode), 0);

	if (strcmp(mode, "") != 0)
	{
		if (strcmp(mode, this->m_CustomStoreCommandJoBSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 0) != 0)
			{
				return 1;
			}
		}
		else if (strcmp(mode, this->m_CustomStoreCommandJoSSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 1) != 0)
			{
				return 1;
			}
		}
		else if (strcmp(mode, this->m_CustomStoreCommandJoCSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 2) != 0)
			{
				return 1;
			}
		}
		else if (strcmp(mode, this->m_CustomStoreCommandWCCSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 3) != 0)
			{
				return 1;
			}
		}
		else if (strcmp(mode, this->m_CustomStoreCommandWCPSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 4) != 0)
			{
				return 1;
			}
		}
		else if (strcmp(mode, this->m_CustomStoreCommandWCGSyntax) == 0)
		{
			if (this->OpenCustomStore(lpObj, 5) != 0)
			{
				return 1;
			}
		}
	}
	return 0;
}

bool CCustomStore::CommandCustomStoreOffline(LPOBJ lpObj, char* arg) // OK
{
	if (lpObj->Interface.use != 0)
	{
		return 0;
	}

	if (lpObj->TradeDuel != 0)
	{
		return 0;
	}

	if (lpObj->PShopOpen == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(787));
		return 0;
	}

	if (gServerInfo.OpenStoreZonePK && gMap[lpObj->Map].CheckAttr(lpObj->X, lpObj->Y, 1) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		return 0;
	}

	if (CC_MAP_RANGE(lpObj->Map) != 0 || IT_MAP_RANGE(lpObj->Map) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		return 0;
	}
	// Kiểm tra điều kiện bản đồ
	if (gMapManager.GetMapOffTradeEnable(lpObj->Map) == 0 ||
		(this->m_CustomStoreMapZone != -1 && this->m_CustomStoreMapZone != lpObj->Map))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		return 0;
	}

	if (gMapManager.GetMapCustomStore(lpObj->Map) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(36));
		return 0;
	}

#if (JEWELBANKVER2)
	gBCustomItemBank.GSSendDSSaveDataUser(lpObj->Index, 4);
#endif

	//GCCloseClientSend(lpObj->Index, 4);

		// Chuyển đổi chế độ cửa hàng thành offline
	lpObj->Socket = INVALID_SOCKET;
	lpObj->PShopCustomOffline = 1;
	lpObj->PShopCustomOfflineTime = 0;

#if (ANTIHACKGGNEW)
	lpObj->StatusNotCheck = 1; //Đoạn này thêm để khi treo offline antihack không cần check !, nếu src không có thì thôi
#endif
	// Thiết lập thời gian cửa hàng tùy theo cấp tài khoản
	const int storeTime = this->m_CustomStoreTime[lpObj->AccountLevel] * 60;
	lpObj->PShopCustomTime = storeTime;

	gLog.Output(LOG_COMMAND, "[%s][%s] CommandCustomStoreOffline", lpObj->Account, lpObj->Name);

	// Đóng kết nối mạng
	closesocket(lpObj->PerSocketContext->Socket);

	return 1;
}

bool CCustomStore::OpenCustomStore(LPOBJ lpObj, int type) // OK
{
	if (gServerInfo.m_PersonalShopSwitch == 0)
	{
		return 0;
	}

	if (lpObj->TradeDuel != 0)
	{
		return 0;
	}

	if (lpObj->Interface.use != 0)
	{
		return 0;
	}

	if (lpObj->PShopOpen != 0)
	{
		gPersonalShop.GCPShopOpenSend(lpObj->Index, 0, 0);
		return 0;
	}

	if (gServerInfo.OpenStoreZonePK && gMap[lpObj->Map].CheckAttr(lpObj->X, lpObj->Y, 1) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		return 0;
	}

	if (CC_MAP_RANGE(lpObj->Map) != 0 || IT_MAP_RANGE(lpObj->Map) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		return 0;
	}

	//if(this->m_CustomStoreMapZone != -1 && this->m_CustomStoreMapZone != lpObj->Map)
	//{
	//	gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(779));
	//	return 0;
	//}

	

	if (gMapManager.GetMapCustomStore(lpObj->Map) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(36));
		return 0;
	}

	if (gPersonalShop.CheckPersonalShopOpen(lpObj->Index) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(780));
		return 0;
	}

	if (lpObj->Level <= 5)
	{
		gPersonalShop.GCPShopOpenSend(lpObj->Index, 2, 0);
		return 0;
	}

	lpObj->PShopOpen = 1;

	lpObj->Interface.use = 1;

	lpObj->PShopCustom = 1;

	lpObj->PShopCustomType = type;

	lpObj->PShopCustomOffline = 0;

	lpObj->PShopCustomOfflineTime = 0;

	lpObj->PShopCustomTime = this->m_CustomStoreTime[lpObj->AccountLevel] * 60;

	if (this->m_CustomStoreTime[lpObj->AccountLevel] > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(788), this->m_CustomStoreTime[lpObj->AccountLevel]);
	}

	switch (type)
	{
	case 0:
		memcpy(lpObj->PShopText, this->m_CustomStoreJoBName, sizeof(lpObj->PShopText));
		break;
	case 1:
		memcpy(lpObj->PShopText, this->m_CustomStoreJoSName, sizeof(lpObj->PShopText));
		break;
	case 2:
		memcpy(lpObj->PShopText, this->m_CustomStoreJoCName, sizeof(lpObj->PShopText));
		break;
	case 3:
		memcpy(lpObj->PShopText, this->m_CustomStoreWCCName, sizeof(lpObj->PShopText));
		break;
	case 4:
		memcpy(lpObj->PShopText, this->m_CustomStoreWCPName, sizeof(lpObj->PShopText));
		break;
	case 5:
		memcpy(lpObj->PShopText, this->m_CustomStoreWCGName, sizeof(lpObj->PShopText));
		break;
	}

	gPersonalShop.GCPShopOpenSend(lpObj->Index, 0x03, type);

	PMSG_PSHOP_TEXT_CHANGE_SEND pMsg;

	pMsg.header.set(0x3F, 0x10, sizeof(pMsg));

	pMsg.index[0] = SET_NUMBERHB(lpObj->Index);

	pMsg.index[1] = SET_NUMBERLB(lpObj->Index);

	memcpy(pMsg.text, lpObj->PShopText, sizeof(pMsg.text));

	memcpy(pMsg.name, lpObj->Name, sizeof(pMsg.name));

	DataSend(lpObj->Index, (BYTE*)&pMsg, pMsg.header.size);

	this->GCOffActiveSend(lpObj->Index, 1);

	return 1;
}

bool CCustomStore::OnPShopOpen(LPOBJ lpObj) // OK
{
	return ((lpObj->PShopCustom == 0) ? 0 : 1);
}

void CCustomStore::OnPShopClose(LPOBJ lpObj) // OK
{
	if (lpObj->PShopCustom != 0)
	{
		lpObj->PShopCustom = 0;
		lpObj->PShopCustomType = 0;
		lpObj->Interface.use = 0;
	}

	if (lpObj->PShopCustomOffline == 1)
	{
		lpObj->PShopCustomOffline = 2;
		lpObj->PShopCustomOfflineTime = 5;
	}

	gPersonalShop.GCPShopCloseSend(lpObj->Index, 1);

	lpObj->PShopCustomTime = 0;
	lpObj->PShopOpen = 0;
	memset(lpObj->PShopText, 0, sizeof(lpObj->PShopText));

	//this->GCOffActiveSend(lpObj->Index,0);
}

void CCustomStore::OnPShopSecondProc(LPOBJ lpObj) // OK
{
	if (lpObj->PShopCustomOffline != 0)
	{
		if (lpObj->PShopCustomOffline == 2)
		{
			if ((--lpObj->PShopCustomOfflineTime) == 0)
			{
				gObjDel(lpObj->Index);
				lpObj->PShopCustomOffline = 0;
				lpObj->PShopCustomOfflineTime = 0;
			}
		}

		lpObj->CheckSumTime = GetTickCount();
		lpObj->ConnectTickCount = GetTickCount();
		lpObj->OnlineRewardCoin1 = ((gServerInfo.m_OnlineRewardOfflineSystems == 0) ? GetTickCount() : lpObj->OnlineRewardCoin1);
		lpObj->OnlineRewardCoin2 = ((gServerInfo.m_OnlineRewardOfflineSystems == 0) ? GetTickCount() : lpObj->OnlineRewardCoin2);
		lpObj->OnlineRewardCoin3 = ((gServerInfo.m_OnlineRewardOfflineSystems == 0) ? GetTickCount() : lpObj->OnlineRewardCoin3);
	}

	if (lpObj->PShopOpen == 1)
	{
		if (gServerInfo.OpenStoreZonePK && gMap[lpObj->Map].CheckAttr(lpObj->X, lpObj->Y, 1) == 0)
		{
			this->OnPShopClose(lpObj);
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(779));
		}

		if (gMapManager.GetMapCustomStore(lpObj->Map) == 0)
		{
			this->OnPShopClose(lpObj);
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(36));
		}
	}

	if (lpObj->PShopCustomTime > 0)
	{
		if ((--lpObj->PShopCustomTime) == 0)
		{
			LogAdd(LOG_BLACK, "[Store][%s][%s] Timeout", lpObj->Account, lpObj->Name);
		gPersonalShop.GCPShopCloseSend(lpObj->Index, 1);

		lpObj->PShopOpen = 0;
		memset(lpObj->PShopText, 0, sizeof(lpObj->PShopText));
			this->OnPShopClose(lpObj);

			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(789));
			return;
		}
	}
}

void CCustomStore::OnPShopAlreadyConnected(LPOBJ lpObj) // OK
{
	if (lpObj->PShopCustomOffline != 0)
	{
		gObjDel(lpObj->Index);
		lpObj->PShopCustomOffline = 0;
		lpObj->PShopCustomOfflineTime = 0;
	}
}

void CCustomStore::OnPShopItemList(LPOBJ lpObj, LPOBJ lpTarget) // OK
{
	if (lpTarget->PShopCustom != 0)
	{
		switch (lpTarget->PShopCustomType)
		{
		case 0:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(781));
			break;
		case 1:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(782));
			break;
		case 2:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(783));
			break;
		case 3:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(784));
			break;
		case 4:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(785));
			break;
		case 5:
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(786));
			break;
		}
	}
}

void CCustomStore::StaticPShopBuyItemCallbackRecv(LPOBJ lpObj, LPOBJ lpTarget, DWORD slot, DWORD WCoinC, DWORD WCoinP, DWORD GoblinPoint)
{
	gCustomStore.OnPShopBuyItemCallbackRecv(lpObj, lpTarget, slot, WCoinC, WCoinP, GoblinPoint);
}

//bool CCustomStore::OnPShopBuyItemRecv(PMSG_PSHOP_BUY_ITEM_RECV* lpMsg, int aIndex) // OK
//{
//	LPOBJ lpObj = &gObj[aIndex];
//
//	if (gObjIsConnectedGP(aIndex) == 0 || !BeginStoreTransaction(aIndex))
//	{
//		//LogAdd(LOG_BLACK, "[OnPShopBuyItemRecv][%s][%s] BeginStoreTransaction", lpObj->Account, lpObj->Name);
//		EndStoreTransaction(aIndex);
//		return 1;
//	}
//
//	int bIndex = MAKE_NUMBERW(lpMsg->index[0], lpMsg->index[1]);
//
//	// BOT_STORE
//	if (!gObjIsConnectedGP(bIndex) && gObj[bIndex].IsBot != 6)
//	{
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	LPOBJ lpTarget = &gObj[bIndex];
//
//	if (lpTarget->PShopOpen == 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 3);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	if (lpTarget->PShopCustom == 0)
//	{
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 0;
//	}
//
//	if (lpTarget->PShopTransaction != 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 4);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	if (INVENTORY_SHOP_RANGE(lpMsg->slot) == 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 5);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	gObjFixInventoryPointer(aIndex);
//
//	if (lpObj->Transaction == 1)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	char name[11] = { 0 };
//
//	memcpy(name, lpMsg->name, sizeof(lpMsg->name));
//
//	if (strcmp(name, lpTarget->Name) != 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	if (lpTarget->Inventory[lpMsg->slot].IsItem() == 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	if (lpTarget->Inventory[lpMsg->slot].m_PShopValue <= 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//#if (FIXBUGCOIN)
//	DWORD gPShopWCCValue = (lpTarget->PShopCustomType == 3) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//	DWORD gPShopWCPValue = (lpTarget->PShopCustomType == 4) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//	DWORD gPShopWGPValue = (lpTarget->PShopCustomType == 5) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//
//	DWORD now = GetTickCount();
//
//	if ((now - lpObj->ClickClientSend) < 3000)
//	{
//		//this->RollbackBuyItem(aIndex, bIndex);
//		EndStoreTransaction(aIndex);
//		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2422));
//		return 1;
//	}
//
//	lpObj->ClickClientSend = now;
//
//	if (gPShopWCCValue > lpObj->Coin1 || gPShopWCPValue > lpObj->Coin2 || gPShopWGPValue > lpObj->Coin3)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 7);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//#endif
//
//#if(GAMESERVER_UPDATE>=501)
//	if (lpTarget->PShopCustomType >= 3 && lpTarget->PShopCustomType <= 5)
//	{
//		gCashShop.GDCashShopRecievePointSend(aIndex, (DWORD)&CCustomStore::StaticPShopBuyItemCallbackRecv, (DWORD)&gObj[bIndex], lpMsg->slot);
//		EndStoreTransaction(aIndex);
//		////this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//#else
//	if (lpTarget->PShopCustomType == 3 || lpTarget->PShopCustomType == 4 || lpTarget->PShopCustomType == 5)
//	{
//		gPcPoint.GDPcPointRecievePointSend(aIndex, (DWORD)&CCustomStore::OnPShopBuyItemCallbackRecv, (DWORD)&gObj[bIndex], lpMsg->slot);
//		return 1;
//	}
//#endif
//
//	// Xử lý Jewel giao dịch
//	int PShopJoBValue = (lpTarget->PShopCustomType == 0) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//	int PShopJoSValue = (lpTarget->PShopCustomType == 1) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//	int PShopJoCValue = (lpTarget->PShopCustomType == 2) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
//
//	if ((PShopJoBValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 7181, 0) < PShopJoBValue)
//		|| (PShopJoSValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 7182, 0) < PShopJoSValue)
//		|| (PShopJoCValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 6159, 0) < PShopJoCValue))
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 7);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	//BOT_STORE
//	if (gObj[bIndex].IsBot != 6)
//	{
//		lpTarget->PShopTransaction = 1;
//	}
//
//	BYTE result = gItemManager.InventoryInsertItem(aIndex, lpTarget->Inventory[lpMsg->slot]);
//
//	if (result == 0xFF)
//	{
//		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 8);
//		lpTarget->PShopTransaction = 0;
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return 1;
//	}
//
//	gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, result, 1);
//
//	GDCharacterInfoSaveSend(aIndex);
//
//	if (PShopJoSValue > 0)
//	{
//		gBCustomItemBank.CongTruBank(aIndex, 7182, 0, -PShopJoSValue);
//		gBCustomItemBank.CongTruBank(bIndex, 7182, 0, PShopJoSValue);
//	}
//	if (PShopJoCValue > 0)
//	{
//		gBCustomItemBank.CongTruBank(aIndex, 6159, 0, -PShopJoCValue);
//		gBCustomItemBank.CongTruBank(bIndex, 6159, 0, PShopJoCValue);
//	}
//
//	gLog.Output(LOG_TRADE, "[SellBotStoreShopItem][%s][%s] - (Account: %s, Name: %s, JoBValue: %d, JoSValue: %d, JoCValue: %d, Index: %04d, Level: %02d, Serial: %08X, Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmonyOption: %03d, ItemOptionEx: %03d, SocketOption: %03d, %03d, %03d, %03d, %03d)", lpTarget->Account, lpTarget->Name, lpObj->Account, lpObj->Name, PShopJoBValue, PShopJoSValue, PShopJoCValue, lpTarget->Inventory[lpMsg->slot].m_Index, lpTarget->Inventory[lpMsg->slot].m_Level, lpTarget->Inventory[lpMsg->slot].m_Serial, lpTarget->Inventory[lpMsg->slot].m_Option1, lpTarget->Inventory[lpMsg->slot].m_Option2, lpTarget->Inventory[lpMsg->slot].m_Option3, lpTarget->Inventory[lpMsg->slot].m_NewOption, lpTarget->Inventory[lpMsg->slot].m_JewelOfHarmonyOption, lpTarget->Inventory[lpMsg->slot].m_ItemOptionEx, lpTarget->Inventory[lpMsg->slot].m_SocketOption[0], lpTarget->Inventory[lpMsg->slot].m_SocketOption[1], lpTarget->Inventory[lpMsg->slot].m_SocketOption[2], lpTarget->Inventory[lpMsg->slot].m_SocketOption[3], lpTarget->Inventory[lpMsg->slot].m_SocketOption[4]);
//
//	if (lpTarget->IsBot != 6)
//	{
//		gPersonalShop.GCPShopSellItemSend(bIndex, aIndex, lpMsg->slot);
//		gItemManager.InventoryDelItem(bIndex, lpMsg->slot);
//		gItemManager.GCItemDeleteSend(bIndex, lpMsg->slot, 1);
//		GDCharacterInfoSaveSend(bIndex);
//
//		if (gPersonalShop.CheckPersonalShop(bIndex) == 0)
//		{
//			lpTarget->PShopItemChange = 1;
//		}
//		else
//		{
//			lpTarget->PShopOpen = 0;
//			memset(lpTarget->PShopText, 0, sizeof(lpTarget->PShopText));
//			gPersonalShop.GCPShopCloseSend(bIndex, 1);
//			this->OnPShopClose(lpTarget);
//		}
//	}
//
//	lpTarget->PShopTransaction = 0;
//	EndStoreTransaction(aIndex);
//	return 1;
//}

bool CCustomStore::OnPShopBuyItemRecv(PMSG_PSHOP_BUY_ITEM_RECV* lpMsg, int aIndex) // OK (patched with InventoryLock)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0 || !BeginStoreTransaction(aIndex))
	{
		EndStoreTransaction(aIndex);
		return 1;
	}

	int bIndex = MAKE_NUMBERW(lpMsg->index[0], lpMsg->index[1]);

	// BOT_STORE
	if (!gObjIsConnectedGP(bIndex) && gObj[bIndex].IsBot != 6)
	{
		EndStoreTransaction(aIndex);
		return 1;
	}

	LPOBJ lpTarget = &gObj[bIndex];

	if (lpTarget->PShopOpen == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 3);
		EndStoreTransaction(aIndex);
		return 1;
	}

	if (lpTarget->PShopCustom == 0)
	{
		EndStoreTransaction(aIndex);
		return 0;
	}

	if (lpTarget->PShopTransaction != 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 4);
		EndStoreTransaction(aIndex);
		return 1;
	}

	if (INVENTORY_SHOP_RANGE(lpMsg->slot) == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 5);
		EndStoreTransaction(aIndex);
		return 1;
	}

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
		EndStoreTransaction(aIndex);
		return 1;
	}

	char name[11] = { 0 };
	memcpy(name, lpMsg->name, sizeof(lpMsg->name));

	if (strcmp(name, lpTarget->Name) != 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
		EndStoreTransaction(aIndex);
		return 1;
	}

	if (lpTarget->Inventory[lpMsg->slot].IsItem() == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
		EndStoreTransaction(aIndex);
		return 1;
	}

	if (lpTarget->Inventory[lpMsg->slot].m_PShopValue <= 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
		EndStoreTransaction(aIndex);
		return 1;
	}

#if (FIXBUGCOIN)
	DWORD gPShopWCCValue = (lpTarget->PShopCustomType == 3) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
	DWORD gPShopWCPValue = (lpTarget->PShopCustomType == 4) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
	DWORD gPShopWGPValue = (lpTarget->PShopCustomType == 5) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;

	DWORD now = GetTickCount();

	if ((now - lpObj->ClickClientSend) < 3000)
	{
		EndStoreTransaction(aIndex);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2422));
		return 1;
	}

	lpObj->ClickClientSend = now;

	if (gPShopWCCValue > lpObj->Coin1 || gPShopWCPValue > lpObj->Coin2 || gPShopWGPValue > lpObj->Coin3)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 7);
		EndStoreTransaction(aIndex);
		return 1;
	}
#endif

#if(GAMESERVER_UPDATE>=501)
	if (lpTarget->PShopCustomType >= 3 && lpTarget->PShopCustomType <= 5)
	{
		gCashShop.GDCashShopRecievePointSend(aIndex, (DWORD)&CCustomStore::StaticPShopBuyItemCallbackRecv, (DWORD)&gObj[bIndex], lpMsg->slot);
		EndStoreTransaction(aIndex);
		return 1;
	}
#else
	if (lpTarget->PShopCustomType == 3 || lpTarget->PShopCustomType == 4 || lpTarget->PShopCustomType == 5)
	{
		gPcPoint.GDPcPointRecievePointSend(aIndex, (DWORD)&CCustomStore::OnPShopBuyItemCallbackRecv, (DWORD)&gObj[bIndex], lpMsg->slot);
		return 1;
	}
#endif

	// Xử lý Jewel giao dịch (bank)
	int PShopJoBValue = (lpTarget->PShopCustomType == 0) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
	int PShopJoSValue = (lpTarget->PShopCustomType == 1) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;
	int PShopJoCValue = (lpTarget->PShopCustomType == 2) ? lpTarget->Inventory[lpMsg->slot].m_PShopValue : 0;

	if ((PShopJoBValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 7181, 0) < PShopJoBValue)
		|| (PShopJoSValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 7182, 0) < PShopJoSValue)
		|| (PShopJoCValue > 0 && gBCustomItemBank.CheckCountItemBank(aIndex, 6159, 0) < PShopJoCValue))
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 7);
		EndStoreTransaction(aIndex);
		return 1;
	}

	// ============================================================
	//                BẮT ĐẦU GIAO DỊCH — THÊM KHOÁ
	// ============================================================
	bool buyerLocked = false, sellerLocked = false;

	// Bật cờ giao dịch
	if (gObj[bIndex].IsBot != 6)
	{
		lpTarget->PShopTransaction = 1;
	}

	// Ưu tiên khoá SELLER (tránh tranh slot)
	if (lpTarget->IsBot != 6)
	{
		if (!gInventoryLock.TryLock(bIndex, "PShopSell"))
		{
			gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 4); // người bán bận
			lpTarget->PShopTransaction = 0;
			EndStoreTransaction(aIndex);
			return 1;
		}
		sellerLocked = true;
	}

	if (!gInventoryLock.TryLock(aIndex, "PShopBuy"))
	{
		if (sellerLocked) gInventoryLock.Unlock(bIndex, "PShopBuy");
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6); // bạn bận
		lpTarget->PShopTransaction = 0;
		EndStoreTransaction(aIndex);
		return 1;
	}
	buyerLocked = true;

	// Re-validate sau khi đã khoá (chống TOCTOU)
	if (gObjIsConnectedGP(aIndex) == 0 || (!gObjIsConnectedGP(bIndex) && lpTarget->IsBot != 6))
	{
		goto FAIL_FORCE_UNLOCK;
	}
	if (lpTarget->PShopOpen == 0 || INVENTORY_SHOP_RANGE(lpMsg->slot) == 0 || lpTarget->Inventory[lpMsg->slot].IsItem() == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 6);
		goto FAIL_FORCE_UNLOCK;
	}

	// Chèn item vào túi người mua
	BYTE result = gItemManager.InventoryInsertItem(aIndex, lpTarget->Inventory[lpMsg->slot]);

	if (result == 0xFF)
	{
		gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, 0, 8);
		goto FAIL_FORCE_UNLOCK;
	}

	// OK cho buyer
	gPersonalShop.GCPShopBuyItemSend(aIndex, bIndex, result, 1);
	GDCharacterInfoSaveSend(aIndex);

	// Trừ/ cộng bank jewel nếu có
	if (PShopJoSValue > 0)
	{
		gBCustomItemBank.CongTruBank(aIndex, 7182, 0, -PShopJoSValue);
		gBCustomItemBank.CongTruBank(bIndex, 7182, 0, PShopJoSValue);
	}
	if (PShopJoCValue > 0)
	{
		gBCustomItemBank.CongTruBank(aIndex, 6159, 0, -PShopJoCValue);
		gBCustomItemBank.CongTruBank(bIndex, 6159, 0, PShopJoCValue);
	}

	gLog.Output(LOG_TRADE,
		"[SellBotStoreShopItem][%s][%s] -> (Account:%s, Name:%s, JoB:%d, JoS:%d, JoC:%d, Index:%04d, Level:%02d, Serial:%08X, Opt1:%d, Opt2:%d, Opt3:%d, NewOpt:%03d, JOH:%03d, Ex:%03d, Sock:%03d %03d %03d %03d %03d)",
		lpTarget->Account, lpTarget->Name, lpObj->Account, lpObj->Name,
		PShopJoBValue, PShopJoSValue, PShopJoCValue,
		lpTarget->Inventory[lpMsg->slot].m_Index, lpTarget->Inventory[lpMsg->slot].m_Level, lpTarget->Inventory[lpMsg->slot].m_Serial,
		lpTarget->Inventory[lpMsg->slot].m_Option1, lpTarget->Inventory[lpMsg->slot].m_Option2, lpTarget->Inventory[lpMsg->slot].m_Option3,
		lpTarget->Inventory[lpMsg->slot].m_NewOption, lpTarget->Inventory[lpMsg->slot].m_JewelOfHarmonyOption, lpTarget->Inventory[lpMsg->slot].m_ItemOptionEx,
		lpTarget->Inventory[lpMsg->slot].m_SocketOption[0], lpTarget->Inventory[lpMsg->slot].m_SocketOption[1], lpTarget->Inventory[lpMsg->slot].m_SocketOption[2],
		lpTarget->Inventory[lpMsg->slot].m_SocketOption[3], lpTarget->Inventory[lpMsg->slot].m_SocketOption[4]);

	// BOT_STORE: seller không xóa item, không khóa seller
	if (lpTarget->IsBot == 6)
	{
		if (buyerLocked) gInventoryLock.Unlock(aIndex, "PShopBuy");
		// không hạ PShopTransaction vì bot không dùng cờ này cho version của bạn
		EndStoreTransaction(aIndex);
		return 1;
	}

	// Gửi thông tin cho seller + xóa item seller
	gPersonalShop.GCPShopSellItemSend(bIndex, aIndex, lpMsg->slot);
	gItemManager.InventoryDelItem(bIndex, lpMsg->slot);
	gItemManager.GCItemDeleteSend(bIndex, lpMsg->slot, 1);
	GDCharacterInfoSaveSend(bIndex);

	if (gPersonalShop.CheckPersonalShop(bIndex) == 0)
	{
		lpTarget->PShopItemChange = 1;
	}
	else
	{
		lpTarget->PShopOpen = 0;
		memset(lpTarget->PShopText, 0, sizeof(lpTarget->PShopText));
		gPersonalShop.GCPShopCloseSend(bIndex, 1);
		this->OnPShopClose(lpTarget);
	}

	// Mở khóa sạch sẽ
	if (buyerLocked)  gInventoryLock.Unlock(aIndex, "PShopBuy");
	if (sellerLocked) gInventoryLock.Unlock(bIndex, "PShopBuy");

	lpTarget->PShopTransaction = 0;
	EndStoreTransaction(aIndex);
	return 1;

FAIL_FORCE_UNLOCK:
	gLog.Output(LOG_TRADE, "[CStore][BUY FAIL] Buyer:[%s][%s] Seller:[%s][%s] slot:%d (forced unlock)",
		lpObj->Account, lpObj->Name, lpTarget->Account, lpTarget->Name, (int)lpMsg->slot);

	if (buyerLocked)  gInventoryLock.ForceUnlock(aIndex, "CStoreBuyFail");
	if (sellerLocked) gInventoryLock.ForceUnlock(bIndex, "CStoreSellFail");

	lpTarget->PShopTransaction = 0;
	EndStoreTransaction(aIndex);
	return 1;
}

//void CCustomStore::OnPShopBuyItemCallbackRecv(LPOBJ lpObj, LPOBJ lpTarget, DWORD slot, DWORD WCoinC, DWORD WCoinP, DWORD GoblinPoint) // OK
//{
//	int aIndex = lpObj->Index;
//	int bIndex = lpTarget->Index;
//
//	if (!gObjIsConnectedGP(aIndex) || !gObjIsConnectedGP(bIndex))
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 3);
//		EndStoreTransaction(aIndex);
//		return;
//	}
//
//
//	// 🔐 BẮT BUỘC: Mở giao dịch an toàn
//	if (!BeginStoreTransaction(aIndex))
//	{
//		//LogAdd(LOG_BLACK, "[OnPShopBuyItemCallbackRecv][%s][%s] BeginStoreTransaction", lpObj->Account, lpObj->Name);
//		return;
//	}
//
//
//	if (lpTarget->PShopOpen == 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 3);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//
//	if (lpTarget->PShopTransaction != 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 4);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//
//	if (lpTarget->Inventory[slot].IsItem() == 0)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 6);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//
//	// Đánh dấu giao dịch đang thực hiện
//	if (lpTarget->IsBot != 6)
//	{
//		lpTarget->PShopTransaction = 1;
//	}
//
//	DWORD PShopWCCValue = ((lpTarget->PShopCustomType == 3) ? lpTarget->Inventory[slot].m_PShopValue : 0);
//
//	DWORD PShopWCPValue = ((lpTarget->PShopCustomType == 4) ? lpTarget->Inventory[slot].m_PShopValue : 0);
//
//	DWORD PShopWGPValue = ((lpTarget->PShopCustomType == 5) ? lpTarget->Inventory[slot].m_PShopValue : 0);
//
//#if(GAMESERVER_UPDATE>=501)
//	if (WCoinC < PShopWCCValue)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//
//	if (WCoinP < PShopWCPValue)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//	if (GoblinPoint < PShopWGPValue)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
//		EndStoreTransaction(aIndex);
//		//this->RollbackBuyItem(aIndex, bIndex);
//		return;
//	}
//#else
//	if (lpObj->Coin1 < PShopWCCValue)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
//		return;
//	}
//
//	if (lpObj->Coin2 < PShopWCPValue)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
//		return;
//	}
//#endif
//
//	
//	BYTE result = gItemManager.InventoryInsertItem(lpObj->Index, lpTarget->Inventory[slot]);
//
//	if (result == 0xFF)
//	{
//		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 8);
//		EndStoreTransaction(aIndex);
//		lpTarget->PShopTransaction = 0; // Hoàn trả trạng thái nếu không thể nhận item
//		return;
//	}
//
//
//#if(GAMESERVER_UPDATE>=501)
//	//GDSetCoinSend(lpObj->Index, PShopWCCValue, PShopWCPValue, PShopWGPValue, "-SellStoreShopItem");
//	gCashShop.GDCashShopSubPointSaveSend(lpObj->Index, 0, PShopWCCValue, PShopWCPValue, PShopWGPValue, "-SellStoreShopItem");
//	gCashShop.CGCashShopPointRecv(lpObj->Index);
//
//#else
//
//	if (PShopWCCValue > 0)
//	{
//		GDSetCoinSend(lpObj->Index, -(PShopWCCValue), 0, 0, "CustomStoreBuy");
//	}
//	if (PShopWCPValue > 0)
//	{
//		GDSetCoinSend(lpObj->Index, 0, -(PShopWCPValue), 0, "CustomStoreBuy");
//	}
//
//	gPcPoint.GDPcPointSubPointSaveSend(lpObj->Index, PShopWGPValue);
//
//	gPcPoint.GDPcPointPointSend(lpObj->Index);
//
//#endif
//
//	gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, result, 1);
//	GDCharacterInfoSaveSend(lpObj->Index);
//
//#if(GAMESERVER_UPDATE>=501)
////	GDSetCoinSend(lpTarget->Index, PShopWCCValue, PShopWCPValue, PShopWGPValue, "+SellStoreShopItem");
//	gCashShop.GDCashShopAddPointSaveSend(lpTarget->Index, 0, PShopWCCValue, PShopWCPValue, PShopWGPValue,"+SellStoreShopItem");
//	gCashShop.CGCashShopPointRecv(lpTarget->Index);
//
//
//#else
//
//
//	if (PShopWCCValue > 0)
//	{
//		GDSetCoinSend(lpTarget->Index, PShopWCCValue, 0, 0, "CustomStoreSell");
//	}
//	if (PShopWCPValue > 0)
//	{
//		GDSetCoinSend(lpTarget->Index, 0, PShopWCPValue, 0, "CustomStoreSell");
//	}
//
//	gPcPoint.GDPcPointAddPointSaveSend(lpTarget->Index, PShopWGPValue);
//
//	gPcPoint.GDPcPointPointSend(lpTarget->Index);
//
//#endif
//
//	gLog.Output(LOG_TRADE, "[SellStoreShopItem][%s][%s] - (Account: %s, Name: %s, WCCValue: %d, WCPValue: %d, WGPValue: %d, Index: %04d, Level: %02d, Serial: %08X, Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmonyOption: %03d, ItemOptionEx: %03d, SocketOption: %03d, %03d, %03d, %03d, %03d)", lpTarget->Account, lpTarget->Name, lpObj->Account, lpObj->Name, PShopWCCValue, PShopWCPValue, PShopWGPValue, lpTarget->Inventory[slot].m_Index, lpTarget->Inventory[slot].m_Level, lpTarget->Inventory[slot].m_Serial, lpTarget->Inventory[slot].m_Option1, lpTarget->Inventory[slot].m_Option2, lpTarget->Inventory[slot].m_Option3, lpTarget->Inventory[slot].m_NewOption, lpTarget->Inventory[slot].m_JewelOfHarmonyOption, lpTarget->Inventory[slot].m_ItemOptionEx, lpTarget->Inventory[slot].m_SocketOption[0], lpTarget->Inventory[slot].m_SocketOption[1], lpTarget->Inventory[slot].m_SocketOption[2], lpTarget->Inventory[slot].m_SocketOption[3], lpTarget->Inventory[slot].m_SocketOption[4]);
//
//	if (lpTarget->IsBot == 6)
//	{
//		return;
//	}
//
//	gPersonalShop.GCPShopSellItemSend(lpTarget->Index, lpObj->Index, slot);
//
//	gItemManager.InventoryDelItem(lpTarget->Index, (BYTE)slot);
//	gItemManager.GCItemDeleteSend(lpTarget->Index, (BYTE)slot, 1);
//
//	GDCharacterInfoSaveSend(lpTarget->Index);
//
//	if (gPersonalShop.CheckPersonalShop(lpTarget->Index) == 0)
//	{
//		lpTarget->PShopItemChange = 1;
//	}
//	else
//	{
//		lpTarget->PShopOpen = 0;
//		memset(lpTarget->PShopText, 0, sizeof(lpTarget->PShopText));
//		gPersonalShop.GCPShopCloseSend(lpTarget->Index, 1);
//		gCustomStore.OnPShopClose(lpTarget);
//		EndStoreTransaction(aIndex);
//	}
//
//
//	lpTarget->PShopTransaction = 0;
//	EndStoreTransaction(aIndex);
//
//}

void CCustomStore::OnPShopBuyItemCallbackRecv(LPOBJ lpObj, LPOBJ lpTarget, DWORD slot, DWORD WCoinC, DWORD WCoinP, DWORD GoblinPoint) // OK (patched with InventoryLock)
{
	int aIndex = lpObj->Index;
	int bIndex = lpTarget->Index;

	if (!gObjIsConnectedGP(aIndex) || !gObjIsConnectedGP(bIndex))
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 3);
		EndStoreTransaction(aIndex);
		return;
	}

	// 🔐 BẮT BUỘC: Mở giao dịch an toàn
	if (!BeginStoreTransaction(aIndex))
	{
		return;
	}

	if (lpTarget->PShopOpen == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 3);
		EndStoreTransaction(aIndex);
		return;
	}

	if (lpTarget->PShopTransaction != 0)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 4);
		EndStoreTransaction(aIndex);
		return;
	}

	if (lpTarget->Inventory[slot].IsItem() == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 6);
		EndStoreTransaction(aIndex);
		return;
	}

	// Đánh dấu giao dịch đang thực hiện
	if (lpTarget->IsBot != 6)
	{
		lpTarget->PShopTransaction = 1;
	}

	DWORD PShopWCCValue = ((lpTarget->PShopCustomType == 3) ? lpTarget->Inventory[slot].m_PShopValue : 0);
	DWORD PShopWCPValue = ((lpTarget->PShopCustomType == 4) ? lpTarget->Inventory[slot].m_PShopValue : 0);
	DWORD PShopWGPValue = ((lpTarget->PShopCustomType == 5) ? lpTarget->Inventory[slot].m_PShopValue : 0);

#if(GAMESERVER_UPDATE>=501)
	if (WCoinC < PShopWCCValue || WCoinP < PShopWCPValue || GoblinPoint < PShopWGPValue)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
		EndStoreTransaction(aIndex);
		lpTarget->PShopTransaction = 0;
		return;
	}
#else
	if (lpObj->Coin1 < PShopWCCValue || lpObj->Coin2 < PShopWCPValue)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 7);
		return;
	}
#endif

	// ============================================================
	//                BẮT ĐẦU GIAO DỊCH — THÊM KHOÁ
	// ============================================================
	bool buyerLocked = false, sellerLocked = false;

	// Lock SELLER trước (nếu không phải bot)
	if (lpTarget->IsBot != 6)
	{
		if (!gInventoryLock.TryLock(bIndex, "CStoreSell"))
		{
			gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 4);
			lpTarget->PShopTransaction = 0;
			EndStoreTransaction(aIndex);
			return;
		}
		sellerLocked = true;
	}

	if (!gInventoryLock.TryLock(aIndex, "CStoreBuy"))
	{
		if (sellerLocked) gInventoryLock.Unlock(bIndex, "CStoreSell");
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 6);
		lpTarget->PShopTransaction = 0;
		EndStoreTransaction(aIndex);
		return;
	}
	buyerLocked = true;

	// Re-validate sau khi đã khoá
	if (!gObjIsConnectedGP(aIndex) || !gObjIsConnectedGP(bIndex))
	{
		goto FAIL_FORCE_UNLOCK;
	}
	if (lpTarget->PShopOpen == 0 || lpTarget->Inventory[slot].IsItem() == 0)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 6);
		goto FAIL_FORCE_UNLOCK;
	}

	BYTE result = gItemManager.InventoryInsertItem(lpObj->Index, lpTarget->Inventory[slot]);

	if (result == 0xFF)
	{
		gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, 0, 8);
		lpTarget->PShopTransaction = 0;
		goto FAIL_FORCE_UNLOCK;
	}

#if(GAMESERVER_UPDATE>=501)
	gCashShop.GDCashShopSubPointSaveSend(lpObj->Index, 0, PShopWCCValue, PShopWCPValue, PShopWGPValue, "-SellStoreShopItem");
	gCashShop.CGCashShopPointRecv(lpObj->Index);
#else
	if (PShopWCCValue > 0) { GDSetCoinSend(lpObj->Index, -(PShopWCCValue), 0, 0, "CustomStoreBuy"); }
	if (PShopWCPValue > 0) { GDSetCoinSend(lpObj->Index, 0, -(PShopWCPValue), 0, "CustomStoreBuy"); }
	gPcPoint.GDPcPointSubPointSaveSend(lpObj->Index, PShopWGPValue);
	gPcPoint.GDPcPointPointSend(lpObj->Index);
#endif

	gPersonalShop.GCPShopBuyItemSend(lpObj->Index, lpTarget->Index, result, 1);
	GDCharacterInfoSaveSend(lpObj->Index);

#if(GAMESERVER_UPDATE>=501)
	gCashShop.GDCashShopAddPointSaveSend(lpTarget->Index, 0, PShopWCCValue, PShopWCPValue, PShopWGPValue, "+SellStoreShopItem");
	gCashShop.CGCashShopPointRecv(lpTarget->Index);
#else
	if (PShopWCCValue > 0) { GDSetCoinSend(lpTarget->Index, PShopWCCValue, 0, 0, "CustomStoreSell"); }
	if (PShopWCPValue > 0) { GDSetCoinSend(lpTarget->Index, 0, PShopWCPValue, 0, "CustomStoreSell"); }
	gPcPoint.GDPcPointAddPointSaveSend(lpTarget->Index, PShopWGPValue);
	gPcPoint.GDPcPointPointSend(lpTarget->Index);
#endif

	gLog.Output(LOG_TRADE,
		"[SellStoreShopItem][%s][%s] -> (Account:%s, Name:%s, WCC:%d, WCP:%d, WGP:%d, Index:%04d, Level:%02d, Serial:%08X, Opt1:%d, Opt2:%d, Opt3:%d, NewOpt:%03d, JOH:%03d, Ex:%03d, Sock:%03d %03d %03d %03d %03d)",
		lpTarget->Account, lpTarget->Name, lpObj->Account, lpObj->Name,
		PShopWCCValue, PShopWCPValue, PShopWGPValue,
		lpTarget->Inventory[slot].m_Index, lpTarget->Inventory[slot].m_Level, lpTarget->Inventory[slot].m_Serial,
		lpTarget->Inventory[slot].m_Option1, lpTarget->Inventory[slot].m_Option2, lpTarget->Inventory[slot].m_Option3,
		lpTarget->Inventory[slot].m_NewOption, lpTarget->Inventory[slot].m_JewelOfHarmonyOption, lpTarget->Inventory[slot].m_ItemOptionEx,
		lpTarget->Inventory[slot].m_SocketOption[0], lpTarget->Inventory[slot].m_SocketOption[1], lpTarget->Inventory[slot].m_SocketOption[2],
		lpTarget->Inventory[slot].m_SocketOption[3], lpTarget->Inventory[slot].m_SocketOption[4]);

	if (lpTarget->IsBot == 6)
	{
		if (buyerLocked) gInventoryLock.Unlock(aIndex, "CStoreBuy");
		EndStoreTransaction(aIndex);
		return;
	}

	gPersonalShop.GCPShopSellItemSend(lpTarget->Index, lpObj->Index, slot);
	gItemManager.InventoryDelItem(lpTarget->Index, (BYTE)slot);
	gItemManager.GCItemDeleteSend(lpTarget->Index, (BYTE)slot, 1);
	GDCharacterInfoSaveSend(lpTarget->Index);

	if (gPersonalShop.CheckPersonalShop(lpTarget->Index) == 0)
	{
		lpTarget->PShopItemChange = 1;
	}
	else
	{
		lpTarget->PShopOpen = 0;
		memset(lpTarget->PShopText, 0, sizeof(lpTarget->PShopText));
		gPersonalShop.GCPShopCloseSend(lpTarget->Index, 1);
		gCustomStore.OnPShopClose(lpTarget);
		// EndStoreTransaction(aIndex); // sẽ gọi bên dưới
	}

	// Mở khóa sạch sẽ
	if (buyerLocked)  gInventoryLock.Unlock(aIndex, "CStoreBuy");
	if (sellerLocked) gInventoryLock.Unlock(bIndex, "CStoreBuy");

	lpTarget->PShopTransaction = 0;
	EndStoreTransaction(aIndex);
	return;

FAIL_FORCE_UNLOCK:
	gLog.Output(LOG_TRADE, "[CStoreCB][BUY FAIL] Buyer:[%s][%s] Seller:[%s][%s] slot:%u (forced unlock)",
		lpObj->Account, lpObj->Name, lpTarget->Account, lpTarget->Name, (unsigned)slot);

	if (buyerLocked)  gInventoryLock.ForceUnlock(aIndex, "CStoreCB_BuyFail");
	if (sellerLocked) gInventoryLock.ForceUnlock(bIndex, "CStoreCB_SellFail");

	lpTarget->PShopTransaction = 0;
	EndStoreTransaction(aIndex);
}

void CCustomStore::CGOffTradeRecv(PMSG_OFFTRADE_RECV* lpMsg, int aIndex)
{
	if (lpMsg->Type >= 0 && lpMsg->Type <= 5)
	{
		gCustomStore.OpenCustomStore(&gObj[aIndex], lpMsg->Type);
	}
	else if (lpMsg->Type == 6)
	{
		gCustomStore.CommandCustomStoreOffline(&gObj[aIndex], NULL);
	}
	else if (lpMsg->Type == 7)
	{
		LPOBJ lpObj = &gObj[aIndex];
		lpObj->PShopOpen = 0;
		memset(lpObj->PShopText, 0, sizeof(lpObj->PShopText));
		gPersonalShop.GCPShopCloseSend(aIndex, 1);
		gCustomStore.OnPShopClose(lpObj);
	}
}

void CCustomStore::GCOffTradeSend(int aIndex, int bIndex)
{
	PMSG_OFFTRADE_SEND pMsg;
	pMsg.header.set(0xF3, 0xEB, sizeof(pMsg));

	pMsg.Type = -1;

	if (gObj[bIndex].PShopCustom == 1)
	{
		pMsg.Type = gObj[bIndex].PShopCustomType;
	}
	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CCustomStore::GCOffActiveSend(int aIndex, int active)
{
	PMSG_SHOPACTIVE_SEND pMsg;
	pMsg.header.set(0xF3, 0xEC, sizeof(pMsg));
	pMsg.Active = active;
	pMsg.Type = -1;

	if (gObj[aIndex].PShopCustom == 1)
	{
		pMsg.Type = gObj[aIndex].PShopCustomType;
	}

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}
