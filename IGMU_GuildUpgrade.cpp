#include "stdafx.h"
#include "IGMU_GuildUpgrade.h"
#include "Util.h"
#include "Log.h"
#include "Guild.h"
#include "User.h"
#include "GuildClass.h"
#include "MemScript.h"
#include "ItemManager.h"
#include "ESProtocol.h"
#include "DSProtocol.h"
#include "Notice.h"
#include "ServerInfo.h"
#include "Monster.h"
#include "Message.h"
#include "CashShop.h"
#include "CustomMenu.h"
#include "UserPanel.h"
#include "GameMain.h"

#if(CUSTOM_GUILD_UPGRADE == 1)

cGuildUpgrade GuildUpgrade;

cGuildUpgrade::cGuildUpgrade()
{
}

cGuildUpgrade::~cGuildUpgrade()
{
}
void cGuildUpgrade::Load(char* path)
{
	CMemScript* lpMemScript = new CMemScript;

	if (lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR, path);
		return;
	}

	if (lpMemScript->SetBuffer(path) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	this->d_GuildLevel.clear();
	this->d_DevoteItem.clear();
	this->d_ShopItem.clear();

	try
	{
		while (true)
		{
			if (lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			int section = lpMemScript->GetNumber();

			while (true)
			{
				if (section == 0)
				{
					if (strcmp("end", lpMemScript->GetAsString()) == 0)
					{
						break;
					}

					GUILD_MONSTER info;

					memset(&info, 0, sizeof(info));

					info.MonsterID = lpMemScript->GetNumber();
					info.MapNumber = lpMemScript->GetAsNumber();
					info.AddGuildScore = lpMemScript->GetAsNumber();
					info.AddPointG = lpMemScript->GetAsNumber();
					info.AddPointMem = lpMemScript->GetAsNumber();

					this->m_MobsData.push_back(info);

				}
				else if (section == 1)
				{
					if (strcmp("end", lpMemScript->GetAsString()) == 0)
					{
						break;
					}

					GG_GUILD_LEVEL info;

					memset(&info, 0, sizeof(info));

					info.Level = lpMemScript->GetNumber();

					info.Devote = lpMemScript->GetAsNumber();

					info.Damage = lpMemScript->GetAsNumber();

					info.Defense = lpMemScript->GetAsNumber();

					info.Exp = lpMemScript->GetAsNumber();

					info.Drop = lpMemScript->GetAsNumber();

					info.GuildMem = lpMemScript->GetAsNumber();


					this->d_GuildLevel.insert(std::pair<int, GG_GUILD_LEVEL>(info.Level, info));
				}
				else if (section == 2)
				{
					if (strcmp("end", lpMemScript->GetAsString()) == 0)
					{
						break;
					}

					GG_DEVOTE_ITEM info;

					memset(&info, 0, sizeof(info));

					info.Item = lpMemScript->GetNumber() * 512 + lpMemScript->GetAsNumber();

					info.Level = lpMemScript->GetAsNumber();

					info.Devote = lpMemScript->GetAsNumber();

					this->d_DevoteItem.push_back(info);
				}
				else if (section == 3)
				{
					if (strcmp("end", lpMemScript->GetAsString()) == 0)
					{
						break;
					}

					GG_SHOP_ITEM info;

					memset(&info, 0, sizeof(info));

					info.Item = lpMemScript->GetNumber() * 512 + lpMemScript->GetAsNumber();

					info.Level = lpMemScript->GetAsNumber();

					info.GuildLevel = lpMemScript->GetAsNumber();

					info.Devote = lpMemScript->GetAsNumber();

					info.Zen = lpMemScript->GetAsNumber();

					info.MUG = lpMemScript->GetAsNumber();

					this->d_ShopItem.push_back(info);
				}
				else
				{
					if (strcmp("end", lpMemScript->GetAsString()) == 0)
					{
						break;
					}
				}
			}
		}
	}
	catch (...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}
void cGuildUpgrade::RecvRequest(PMSG_GUILD_UPGRADE_REQUEST_RECV* lpMsg, int aIndex)
{

	LPOBJ lpObj = &gObj[aIndex];

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/

	switch (lpMsg->type)
	{
	case 0:
		switch (lpMsg->value)
		{
		case 0: //request info
			break;
		case 1: //request me info
			this->SendMeInfo(aIndex);
			break;
		}
		break;
	case 1:
		switch (lpMsg->value)
		{
		case 0: //request guild ranking
			this->SendGuildRanking(aIndex);
			break;
		}
		break;
	case 2: //tab myguild
		switch (lpMsg->value)
		{
		case 0: //request my guild list
			this->SendMyGuildInfo(aIndex);
			break;
		}
		break;
	case 3: //tab devote
		switch (lpMsg->value)
		{
		case 0: //request devote list
			this->SendDevoteItemInfo(aIndex);
			break;
		}
		break;
	case 4: //tab shop
		switch (lpMsg->value)
		{
		case 0: //request shop list
			this->SendShopItemInfo(aIndex);
			break;
		}
		break;
	case 5:
		this->DevoteItem(aIndex, lpMsg->value);
		break;
	case 6:
		this->BuyShopItem(aIndex, lpMsg->value);
		break;
	}
}

bool cGuildUpgrade::IsValidUser(int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
	{
		return false;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (!lpObj || lpObj->Type != OBJECT_USER || lpObj->GuildNumber == 0 )
	{
		return false;
	}

	return true;
}

bool cGuildUpgrade::DeductCurrency(LPOBJ lpObj, int zen, int wc)
{
	if (lpObj->Money < zen || lpObj->Coin1 < wc)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2311));
		return false;
	}

	if (zen > 0 || wc > 0)
	{
		lpObj->Money -= zen;
		lpObj->Coin1 -= wc;

		GCMoneySend(lpObj->Index, lpObj->Money);
		GDSetCoinSend(lpObj->Index, -wc, 0, 0, "Guild Item Purchase");
	}
	
	return true;
}
void cGuildUpgrade::DevoteItem(int aIndex, int slot)
{

	if (!IsValidUser(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Guild == 0)
	{
		return;
	}

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/


	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}
	if (lpObj->Interface.use != 0 || lpObj->ChaosLock != 0 || lpObj->Lock)
	{

		return;
	}

	int invMax = gItemManager.GetInventoryMaxValue(lpObj);

	if (slot < 0 || slot >= invMax || this->d_DevoteItem.size() == 0)
	{
		return;
	}
	if (!lpObj->Inventory[slot].IsItem())
	{
		return;
	}

	for (int n = 0; n < this->d_DevoteItem.size(); n++)
	{
		if (this->d_DevoteItem[n].Item == lpObj->Inventory[slot].m_Index &&
			this->d_DevoteItem[n].Level == lpObj->Inventory[slot].m_Level)
		{
			gItemManager.InventoryDelItem(lpObj->Index, slot);
			gItemManager.GCItemDeleteSend(lpObj->Index, slot, 1);
			
			this->AddDevote(aIndex, this->d_DevoteItem[n].Devote, this->d_DevoteItem[n].Devote);
			this->SendDevoteResult(aIndex, 1);

			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2309), lpObj->Name, gItemManager.GetItemName(this->d_DevoteItem[n].Item), this->d_DevoteItem[n].Devote);

			gLog.Output(LOG_GuildUpgrade, "[Devote Item] Name [%s] Guild [%s] Cống Hiến Item [%s] Devote: + %d (Tổng Devote: %d / Devote Guild: %d) ", lpObj->Name, lpObj->Guild->Name, gItemManager.GetItemName(this->d_DevoteItem[n].Item), this->d_DevoteItem[n].Devote, lpObj->Devote, lpObj->Guild->TotalDevote);


			break;
		}
		this->SendDevoteResult(lpObj->Index, 2);
	}

}
void cGuildUpgrade::AddDevote(int aIndex, int Devote, int GuildDevote)
{
	LPOBJ lpObj = &gObj[aIndex];

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}

	if (lpObj->GuildNumber <= 0 || lpObj->Guild == NULL) 
	{
		return;
	}

	SDHP_GUILD_UPGRADE_DEVOTE_UPDATE pMsg;
	pMsg.h.set(0x39, sizeof(SDHP_GUILD_UPGRADE_DEVOTE_UPDATE));
	pMsg.Devote = 0;
	for (int i = 0; i < MAX_GUILD_USER; i++) 
	{
		if (strcmp(lpObj->Name, lpObj->Guild->Names[i]) == 0) 
		{
			lpObj->Guild->Devote[i] += Devote;
			pMsg.Devote = lpObj->Guild->Devote[i];
			break;

			//	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, "send Devote");
		}

	}
	if (GuildDevote)
	{
		lpObj->Guild->TotalDevote += GuildDevote;
		lpObj->Guild->LevelDevote = this->GetLevelDevote(lpObj->Guild->TotalDevote);

		gLog.Output(LOG_GuildUpgrade, "[ADD Devote] Name [%s] Guild [%s] Devote: + %d (Tổng : %d) - TotalDevote: + %d (Tổng: %d)", lpObj->Name, lpObj->Guild->Name, Devote, pMsg.Devote, GuildDevote, lpObj->Guild->TotalDevote);

	}


	pMsg.GuildDevote = lpObj->Guild->TotalDevote;
	pMsg.GuildLevel = lpObj->Guild->LevelDevote;

	memcpy(pMsg.Member, lpObj->Name, sizeof(pMsg.Member));
	ESDataSend((BYTE*)&pMsg, pMsg.h.size);

	this->SendMeInfo(aIndex);

}

void cGuildUpgrade::SendDevoteResult(int aIndex, int result)
{
	LPOBJ lpObj = &gObj[aIndex];

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}

	PSWMSG_GUILD_UPGRADE_MY_GUILD_SEND pMsg = { 0 };
	pMsg.header.set(0xA8, 0x05, sizeof(pMsg));

	pMsg.count = result;

	DataSend(aIndex, (BYTE*)&pMsg, sizeof(pMsg));
}
void cGuildUpgrade::SendGuildRanking(int aIndex)
{
	if (!IsValidUser(aIndex))
	{
		return;
	}


	LPOBJ lpObj = &gObj[aIndex];


	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}
	gGuildClass.SendListGuild(aIndex);
}

int cGuildUpgrade::GetNextDevote(int Level)
{
	std::map<int, GG_GUILD_LEVEL>::iterator Itor = this->d_GuildLevel.find(Level);
	if (Itor == this->d_GuildLevel.end())
	{
		return 0;
	}
	std::map<int, GG_GUILD_LEVEL>::iterator Itor2 = this->d_GuildLevel.find(Level + 1);
	if (Itor2 == this->d_GuildLevel.end())
	{
		return Itor->second.Devote;
	}
	return Itor2->second.Devote;
}
int cGuildUpgrade::GetLevelDevote(int Devote)
{
	int highest = 0;
	for (std::map<int, GG_GUILD_LEVEL>::iterator it = this->d_GuildLevel.begin(); it != this->d_GuildLevel.end(); ++it)
	{
		if (it->second.Devote <= Devote) {
			if (highest < it->first) {
				highest = it->first;
			}
		}
	}
	return highest;
}
void cGuildUpgrade::SendMyGuildInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}

	GUILD_INFO_STRUCT* lpGuild = gGuildClass.SearchGuild_Number(lpObj->GuildNumber);

	if (lpGuild != NULL)
	{
		BYTE send[2048];

		PSWMSG_GUILD_UPGRADE_MY_GUILD_SEND pMsg = { 0 };

		pMsg.header.set(0xA8, 0x02, 0);
		int size = sizeof(pMsg);
		pMsg.count = 0;
		pMsg.Level = lpGuild->LevelDevote;
		pMsg.TotalDevote = lpGuild->TotalDevote;
		pMsg.NextDevote = this->GetNextDevote(lpGuild->LevelDevote);

		GUMyGuildMember info;

		for (int n = 0; n < MAX_GUILD_USER; n++)
		{
			if (lpObj->Guild->Use[n] == 0)
			{
				continue;
			}
			memcpy(info.name, lpGuild->Names[n], sizeof(info.name));

			info.devote = lpGuild->Devote[n];
			info.status = lpGuild->GuildStatus[n];

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
			pMsg.count++;
		}

		if (pMsg.count > 0)
		{
			pMsg.header.size[0] = SET_NUMBERHB(size);
			pMsg.header.size[1] = SET_NUMBERLB(size);

			memcpy(send, &pMsg, sizeof(pMsg));

			DataSend(aIndex, send, size);
		}
	}
}


void cGuildUpgrade::SendDevoteItemInfo(int aIndex)
{
	if (!IsValidUser(aIndex))
    {
        return;
    }
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}
	if (this->d_DevoteItem.size())
	{
		BYTE send[2048];

		PSWMSG_GUILD_UPGRADE_COUNT_SEND pMsg = { 0 };

		pMsg.header.set(0xA8, 0x3, 0);

		int size = sizeof(pMsg);
		pMsg.count = 0;

		GG_DEVOTE_ITEM info;

		for (int n = 0; n < this->d_DevoteItem.size(); n++)
		{
			info.Item = this->d_DevoteItem[n].Item;
			info.Level = this->d_DevoteItem[n].Level;
			info.Devote = this->d_DevoteItem[n].Devote;
			//info.Devote = lpObj->ElementalPoint;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
			pMsg.count++;
		}

		if (pMsg.count > 0)
		{
			pMsg.header.size[0] = SET_NUMBERHB(size);
			pMsg.header.size[1] = SET_NUMBERLB(size);

			memcpy(send, &pMsg, sizeof(pMsg));

			DataSend(aIndex, send, size);
		}

	}
}
void cGuildUpgrade::SendShopItemInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}
	if (this->d_ShopItem.size())
	{
		BYTE send[2048];

		PSWMSG_GUILD_UPGRADE_COUNT_SEND pMsg = { 0 };

		pMsg.header.set(0xA8, 0x4, 0);
		int size = sizeof(pMsg);
		pMsg.count = 0;

		GG_SHOP_ITEM info;

		for (int n = 0; n < this->d_ShopItem.size(); n++)
		{
			info.Item = this->d_ShopItem[n].Item;
			info.Level = this->d_ShopItem[n].Level;
			info.GuildLevel = this->d_ShopItem[n].GuildLevel;
			info.Devote = this->d_ShopItem[n].Devote;
			info.Zen = this->d_ShopItem[n].Zen;
			info.MUG = this->d_ShopItem[n].MUG;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
			pMsg.count++;
		}

		if (pMsg.count > 0)
		{
			pMsg.header.size[0] = SET_NUMBERHB(size);
			pMsg.header.size[1] = SET_NUMBERLB(size);

			memcpy(send, &pMsg, sizeof(pMsg));

			DataSend(aIndex, send, size);
		}
	}
}

void cGuildUpgrade::SendMeInfo(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}
	GUILD_INFO_STRUCT* lpGuild = gGuildClass.SearchGuild_Number(lpObj->GuildNumber);

	if (lpGuild != NULL)
	{
		PSWMSG_GUILD_UPGRADE_ME_SEND pMsg = { 0 };

		pMsg.header.set(0xA8, 0x0, sizeof(pMsg));
		pMsg.GuildLevel = lpGuild->LevelDevote;
		pMsg.Devote = 0;
		for (int i = 0; i < MAX_GUILD_USER; i++) {
			if (strcmp(lpObj->Name, lpGuild->Names[i]) == 0) {
				pMsg.Devote = lpGuild->Devote[i];
				//pMsg.Devote = lpObj->ElementalPoint;
				break;
			}
		}
		DataSend(aIndex, (LPBYTE)&pMsg, sizeof(pMsg));
	}
}
void cGuildUpgrade::BuyShopItem(int aIndex, int Slot)
{
	if (!IsValidUser(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/


	if (gObjIsConnectedGP(aIndex) == 0 || lpObj->GuildNumber == 0)
	{
		return;
	}

	//anti dupe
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
		|| lpObj->SkillSummonPartyTime != 0)
	{
		return;
	}

	if (Slot < 0 || Slot >= this->d_ShopItem.size())
	{
		return;
	}
	GG_SHOP_ITEM* BuyItem = &this->d_ShopItem[Slot];


	//find my slot in Guild
	int me = -1;
	for (int i = 0; i < MAX_GUILD_USER; i++) 
	{
		if (strcmp(lpObj->Name, lpObj->Guild->Names[i]) == 0) {
			me = i;
			break;
		}
	}
	if (me != -1 &&
		lpObj->Guild->LevelDevote < BuyItem->GuildLevel ||
		lpObj->Guild->Devote[me] < BuyItem->Devote ||
		lpObj->Money < BuyItem->Zen ||
		lpObj->Coin1 < BuyItem->MUG)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2310));

		return;
	}
	// check slot free
	ITEM_INFO ItemInfo;

	if (gItemManager.GetInfo(BuyItem->Item, &ItemInfo) == 0)
	{
		return;
	}


	if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(1122));	// de trong thung do 4x4 o
		return;
	}


	//if (lpObj->Coin1 < BuyItem->MUG)
	//{
	//	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2311));
	//	return;
	//}


	GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, BuyItem->Item, BuyItem->Level, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0, 0);
	//send item to player

	this->AddDevote(aIndex, -BuyItem->Devote, 0);
	this->SendDevoteResult(aIndex, 2);


	if (!DeductCurrency(lpObj, BuyItem->Zen, BuyItem->MUG))
	{
		return;
	}

	/*if (BuyItem->Zen > 0)
	{
		lpObj->Money -= BuyItem->Zen;
		GCMoneySend(lpObj->Index, lpObj->Money);
	}

	if (BuyItem->MUG > 0)
	{
		GDSetCoinSend(lpObj->Index, -BuyItem->MUG, 0, 0, 0, "GuildItemBuyWC");
	}*/

	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2312), lpObj->Name, gItemManager.GetItemName(BuyItem->Item), BuyItem->Devote);

	gLog.Output(LOG_GuildUpgrade, "[BUY SHOP] Name [%s] Guild [%s] MUA ITEM [%s], giá: %d Devote, giá: %d Zen, giá: %d WC, (Tổng Devote: %d, WC : %d, Zen: %d)", lpObj->Name, lpObj->Guild->Name, gItemManager.GetItemName(BuyItem->Item), BuyItem->Devote, BuyItem->Zen, BuyItem->MUG, lpObj->Guild->Devote, lpObj->Coin1, lpObj->Money);

}

int cGuildUpgrade::GetMonsterSlot(int Class, int Map)
{
	for (int i = 0; i < this->m_MobsData.size(); i++)
	{
		if (this->m_MobsData[i].MonsterID != Class)
		{
			continue;
		}
		// ----
		if (this->m_MobsData[i].MapNumber != Map && this->m_MobsData[i].MapNumber != -1)
		{
			continue;
		}
		// ----
		return i;
	}
	// ----
	return -1;
}
// -------------------------------------------------------------------------------

int cGuildUpgrade::GetMonsterSlot1(int Class)
{
	for (int i = 0; i < this->m_MobsData.size(); i++)
	{
		if (this->m_MobsData[i].MonsterID != Class)
		{
			continue;
		}

		return i;
	}
	// ----
	return -1;
}
// -------------------------------------------------------------------------------

void cGuildUpgrade::AddMonsterBonus(LPOBJ lpMonster, LPOBJ lpObj)
{

	/*if (!gUserPanel.plugin_active_[2])
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}*/

	int MonsterSlot = this->GetMonsterSlot(gObj[lpMonster->Index].Class, gObj[lpMonster->Index].Map);
	// ----
	if (MonsterSlot == -1)
	{
		return;
	}

	int aIndex = gObjMonsterGetTopHitDamageUserNormal(lpObj);

	if (OBJECT_RANGE(aIndex) != 0)
	{
		lpObj = &gObj[aIndex];

	}

	if (gObjIsConnectedGP(aIndex) != 0)
	{
		return;
	}

	for (int n = 0; n < this->m_MobsData.size(); n++)
	{
		if (this->m_MobsData[n].MonsterID == m_MobsData[MonsterSlot].MonsterID)
		{

			if (/*gUserPanel.plugin_active_[2] &&*/ lpObj->Guild != 0 && m_MobsData[MonsterSlot].MonsterID != 0)
			{
				lpObj->Guild->TotalScore += this->m_MobsData[MonsterSlot].AddGuildScore;

				if (this->m_MobsData[MonsterSlot].AddGuildScore > 0)
				{
					gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2313), this->m_MobsData[MonsterSlot].AddGuildScore);
					DGGuildScoreUpdate(lpObj->Guild->Name, lpObj->Guild->TotalScore);
				}

				this->AddDevote(lpObj->Index, this->m_MobsData[MonsterSlot].AddPointMem, this->m_MobsData[MonsterSlot].AddPointG);
				this->SendDevoteResult(lpObj->Index, 1);

				gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2314), this->m_MobsData[MonsterSlot].AddPointG);
				gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2315), this->m_MobsData[MonsterSlot].AddPointMem);

				gLog.Output(LOG_GuildUpgrade, "[KILL MONSTER] [%s][%s] Guild [%s] kill Monster : %d , Devote: %d, TotalDevote: %d, TotalScore: %d", lpObj->Account, lpObj->Name, lpObj->Guild->Name, this->m_MobsData[MonsterSlot].MonsterID, this->m_MobsData[MonsterSlot].AddPointMem, this->m_MobsData[MonsterSlot].AddPointG, this->m_MobsData[MonsterSlot].AddGuildScore);

				break;
			}

		}
	}

}
// -------------------------------------------------------------------------------

void cGuildUpgrade::RemoveDevoteEff(LPOBJ lpObj)
{
	gEffectManager.DelEffect(lpObj, EFFECT_GUILD_UPGRADE_LEVEL);

	LogAdd(LOG_GREEN, "%s - Remove Buff Guild", lpObj->Name);
}


void cGuildUpgrade::GuiYCCongHien(LPOBJ lpObj)
{
	////LogAdd(LOG_RED, "SENDYC LAY CH");
	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0*/ )
	{
		return;
	}
	XULY_CGPACKET_CH pMsg;

	pMsg.header.set(0xD3, 0x7F, sizeof(pMsg));


	pMsg.aIndex = lpObj->Index;

	memcpy(pMsg.Name, lpObj->Name, sizeof(pMsg.Name));

	memcpy(pMsg.GuildName, lpObj->GuildName, sizeof(pMsg.GuildName));

	gDataServerConnection.DataSend((BYTE*)&pMsg, sizeof(pMsg));

	LogAdd(LOG_RED, "[DEVOTE GUILD][%s] Guild: [%s] Devote: %d , Guild Devote: %d ~ level: %d", lpObj->Name, lpObj->Guild->Name, lpObj->Devote, lpObj->Guild->TotalDevote, lpObj->Guild->LevelDevote);

	////LogAdd(LOG_RED, "SENDYC LAY CH %s", lpObj->GuildName);
}


void cGuildUpgrade::NhanUpdateCH(BYTE* recv)
{
	if (!recv) return;
	XULY_CGPACKET_NHANCH* lpMsg = (XULY_CGPACKET_NHANCH*)recv;

	if (gObjIsConnected(lpMsg->aIndex) == false)
	{
		return;
	}


	LPOBJ lpObj = &gObj[lpMsg->aIndex];


	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0*/ || lpObj->GuildNumber == 0)
	{
		return;
	}

	GUILD_INFO_STRUCT* lpGuild = gGuildClass.SearchGuild_Number(lpObj->GuildNumber);

	if (lpGuild != NULL)
	{
		for (int i = 0; i < MAX_GUILD_USER; i++) 
		{
			if (strcmp(lpObj->Name, lpGuild->Names[i]) == 0) 
			{
				 lpGuild->Devote[i] = lpMsg->Devote;
				
				break;
			}
		}
	}

}

void cGuildUpgrade::AddDevoteEff(LPOBJ lpObj)
{
	if (lpObj->GuildNumber == 0)
	{
		return;
	}
	int highest = -1;
	GG_GUILD_LEVEL* dl = 0;

	for (std::map<int, GG_GUILD_LEVEL>::iterator it = this->d_GuildLevel.begin(); it != this->d_GuildLevel.end(); ++it)
	{
		if (it->second.Devote <= lpObj->Guild->TotalDevote) {
			if (highest < it->first) {
				highest = it->first;
				dl = &it->second;
			}
		}
	}
	if (highest != -1 && dl != 0)
	{
		this->RemoveDevoteEff(lpObj);

		//if (gUserPanel.plugin_active_[2])
		//{
			if (lpObj->Guild->LevelDevote <= 1)
			{
				return;
			}

			if (lpObj->Guild->Count >= dl->GuildMem) //MIN GUILD NUM
			{
				gEffectManager.AddEffect(lpObj, 1, EFFECT_GUILD_UPGRADE_LEVEL, 0, dl->Damage, dl->Defense, dl->Exp, dl->Drop);
			}

			LogAdd(LOG_GREEN, "[%s] [%s] Add Buff Guild Damage: %d Defense: %d EXP: %d DROP: %d", lpObj->Name, lpObj->Guild->Name, dl->Damage, dl->Defense, dl->Exp, dl->Drop);
		//}

		//LogAdd(LOG_GREEN, "[%s] [%s] Level %d", lpObj->Name, lpObj->Guild->Name, lpObj->Guild->LevelDevote);

	}


}
#endif