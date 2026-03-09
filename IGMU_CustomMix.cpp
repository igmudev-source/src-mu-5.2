#include "stdafx.h"
#include "IGMU_CustomMix.h"
#include "CashShop.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "ItemManager.h"
#include "Log.h"
#include "Message.h"
#include "Notice.h"
#include "Util.h"
#include "ChaosBox.h"
#include "random"
#include "RandomManager.h"
#include "ItemOptionRate.h"
#include "MapServerManager.h"
#if(IGMU_CUSTOMMIXV1)
CIGMUCustomMix gIGMU_CustomMix;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CIGMUCustomMix::CIGMUCustomMix() // OK
{

}

CIGMUCustomMix::~CIGMUCustomMix() // OK
{

}

void CIGMUCustomMix::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}

	this->mMixGroupData.clear();
	pugi::xml_node oTraderMixSystem = file.child("CustomMix");
	pugi::xml_node Message = oTraderMixSystem.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_MIX info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfo.insert(std::pair<int, MESSAGE_MIX>(info.Index, info));
	}

	//=== Load Data
	int mIndex = 0;
	for (pugi::xml_node GroupMix = oTraderMixSystem.child("GroupMix"); GroupMix; GroupMix = GroupMix.next_sibling())
	{
		MIXGROUP_DATA infoGroupMix;

		infoGroupMix.Index = mIndex++;
		infoGroupMix.MixIndex = GroupMix.attribute("HeadCode").as_int();
		strncpy_s(infoGroupMix.Name, GroupMix.attribute("Name").as_string(), sizeof(infoGroupMix.Name));
		infoGroupMix.FakeRate = GroupMix.attribute("FakeRate").as_int();
		infoGroupMix.Rate[0] = GroupMix.attribute("RateAL0").as_int();
		infoGroupMix.Rate[1] = GroupMix.attribute("RateAL1").as_int();
		infoGroupMix.Rate[2] = GroupMix.attribute("RateAL2").as_int();
		infoGroupMix.Rate[3] = GroupMix.attribute("RateAL3").as_int();
		infoGroupMix.ZenMix = GroupMix.attribute("ZenMix").as_int();
		infoGroupMix.m_iMixName[0] = GroupMix.attribute("MixName1").as_int();
		infoGroupMix.m_iMixName[1] = GroupMix.attribute("MixName2").as_int();
		infoGroupMix.m_iMixName[2] = GroupMix.attribute("MixName3").as_int();
		infoGroupMix.m_iMixDesc[0] = GroupMix.attribute("MixDesc1").as_int();
		infoGroupMix.m_iMixDesc[1] = GroupMix.attribute("MixDesc2").as_int();
		infoGroupMix.m_iMixDesc[2] = GroupMix.attribute("MixDesc3").as_int();
		infoGroupMix.m_iMixAdvice[0] = GroupMix.attribute("MixAdvice1").as_int();
		infoGroupMix.m_iMixAdvice[1] = GroupMix.attribute("MixAdvice2").as_int();
		infoGroupMix.m_iMixAdvice[2] = GroupMix.attribute("MixAdvice3").as_int();
		infoGroupMix.FailType = GroupMix.attribute("FailType").as_int();
		infoGroupMix.KeepOption = GroupMix.attribute("KeepOption").as_int();
		//==
		
		//==Data Req
		infoGroupMix.mReqItemMix.clear();
		pugi::xml_node ReqItemMix = GroupMix.child("ReqItemMix");
		for (pugi::xml_node ItemReq = ReqItemMix.child("Item"); ItemReq; ItemReq = ItemReq.next_sibling())
		{
			REQITEMMIX_DATA infoReq;
			infoReq.SubMix = ItemReq.attribute("SubMix").as_int();
			infoReq.IndexItemMin = SafeGetItem(GET_ITEM(ItemReq.attribute("TypeMin").as_int(), ItemReq.attribute("IndexMin").as_int()));
			infoReq.IndexItemMax = SafeGetItem(GET_ITEM(ItemReq.attribute("TypeMax").as_int(), ItemReq.attribute("IndexMax").as_int()));
			infoReq.Count = ItemReq.attribute("Count").as_int();
			strncpy_s(infoReq.Name, ItemReq.attribute("Name").as_string(), sizeof(infoReq.Name));
			infoReq.MinLevel = ItemReq.attribute("MinLevel").as_int();
			infoReq.MaxLevel = ItemReq.attribute("MaxLevel").as_int();
			infoReq.Dur = ItemReq.attribute("Dur").as_int();
			infoReq.MinOpt = ItemReq.attribute("MinOpt").as_int();
			infoReq.NeedLuck = ItemReq.attribute("NeedLuck").as_int();
			infoReq.NeedSkill = ItemReq.attribute("NeedSkill").as_int();
			infoReq.NeedExl = ItemReq.attribute("NeedExl").as_int();
			infoReq.NeedAnc = ItemReq.attribute("NeedAnc").as_int();
			infoReq.Need380 = ItemReq.attribute("Need380").as_int();
			infoReq.NeedHarmory = ItemReq.attribute("NeedHarmory").as_int();
			infoReq.ItemChinh = ItemReq.attribute("ItemChinh").as_int();
		
			infoGroupMix.mReqItemMix.push_back(infoReq);
		}
		//==Data Success
		infoGroupMix.mSuccessItemMix.clear();
		pugi::xml_node SuccessItemMix = GroupMix.child("SuccessItemMix");
		for (pugi::xml_node ItemSuccess = SuccessItemMix.child("Item"); ItemSuccess; ItemSuccess = ItemSuccess.next_sibling())
		{
			SUCCESSMIX_DATA infoSuccess;
			infoSuccess.SubMix = ItemSuccess.attribute("SubMix").as_int();
			infoSuccess.IndexItem = SafeGetItem(GET_ITEM(ItemSuccess.attribute("Type").as_int(), ItemSuccess.attribute("Index").as_int()));
			infoSuccess.Dur = ItemSuccess.attribute("Dur").as_int();
			infoSuccess.Time = ItemSuccess.attribute("Time").as_int();
			infoSuccess.RateLevel = ItemSuccess.attribute("Level").as_int();
			infoSuccess.RateSkill = ItemSuccess.attribute("RateSkill").as_int();
			infoSuccess.RateLuck = ItemSuccess.attribute("RateLuck").as_int();
			infoSuccess.RateOpt = ItemSuccess.attribute("RateOpt").as_int();
			infoSuccess.RateExc = ItemSuccess.attribute("ExlOpt").as_int();
			infoSuccess.RateSet = ItemSuccess.attribute("AncOpt").as_int();
			infoSuccess.IntRanomExl = ItemSuccess.attribute("RandomExl").as_int();
			infoSuccess.SuccessRate = ItemSuccess.attribute("SuccessRate").as_int();
			infoGroupMix.mSuccessItemMix.push_back(infoSuccess);
		}
		this->mMixGroupData.insert(std::pair<int, MIXGROUP_DATA>(infoGroupMix.MixIndex, infoGroupMix));
	}
	LogAdd(LOG_RED, "[CustomMix] Load OK size = %d", this->mMixGroupData.size());
}

char* CIGMUCustomMix::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_MIX>::iterator it = this->m_MessageInfo.find(index);

	if (it == this->m_MessageInfo.end())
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

int RandomWithRate(int rate) 
{
	if (rate < 0 || rate > 100) 
	{
		return 0;
	}
	int randomValue = rand() % 101; 

	if (randomValue < rate) 
	{
		return 1;
	}
	else 
	{
		return 0;
	}
}


void CIGMUCustomMix::CheckItemIsChaosBox(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	int newMixIndex = -1;
	int bestMatchCount = 0; 

	for (std::map<int, MIXGROUP_DATA>::iterator it = this->mMixGroupData.begin(); it != this->mMixGroupData.end(); it++)
	{
		int matchingItems = 0;
		for (std::vector<REQITEMMIX_DATA>::iterator ir = it->second.mReqItemMix.begin(); ir != it->second.mReqItemMix.end(); ir++)
		{
			bool itemMatch = false;

			for (int n = 0; n < CHAOS_BOX_SIZE; n++)
			{
				if (lpObj->ChaosBox[n].IsItem() != 0)
				{
					// ❌ Bỏ qua Talisman of Luck
					if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 53))
					{
						continue;
					}

					bool isItemIndexValid = (lpObj->ChaosBox[n].m_Index >= ir->IndexItemMin && lpObj->ChaosBox[n].m_Index <= ir->IndexItemMax);
					bool isItemLevelValid = (lpObj->ChaosBox[n].m_Level >= ir->MinLevel && lpObj->ChaosBox[n].m_Level <= ir->MaxLevel);
					bool isItemOptionValid = (lpObj->ChaosBox[n].m_Option3 * 4 >= ir->MinOpt);

					if (isItemIndexValid && isItemLevelValid && isItemOptionValid)
					{
						itemMatch = true;
						matchingItems++;
						break;
					}
				}

				

			}

			if (!itemMatch)
			{
				break;
			}
		}
		if (matchingItems > 0)
		{
			if (matchingItems > bestMatchCount)
			{
				bestMatchCount = matchingItems;
				newMixIndex = it->second.MixIndex;
			}
		}
	}
	if (newMixIndex != -1 && newMixIndex != lpObj->XTCustomMixIndex)
	{
		lpObj->XTCustomMixIndex = newMixIndex;
		this->SendListGroupMix(aIndex); 
	}
}



void CIGMUCustomMix::SendListGroupMix(int Index)
{
	LPOBJ lpObj = &gObj[Index];

	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	if (lpObj->XTCustomMixIndex == -1)
	{
		return;
	}
	// ----

	BYTE send[8192];

	COUNTLIST_MIX pMsg;

	pMsg.header.set(0xD7, 0x38, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	

	std::map<int, MIXGROUP_DATA>::iterator it = this->mMixGroupData.find(lpObj->XTCustomMixIndex);

	if (it == this->mMixGroupData.end())
	{
		return;
	}

	pMsg.m_iMixID = lpObj->XTCustomMixIndex;


	pMsg.m_iMixName[0] = it->second.m_iMixName[0];
	pMsg.m_iMixName[1] = it->second.m_iMixName[1];
	pMsg.m_iMixName[2] = it->second.m_iMixName[2];


	pMsg.m_iMixDesc[0] = it->second.m_iMixDesc[0];
	pMsg.m_iMixDesc[1] = it->second.m_iMixDesc[1];
	pMsg.m_iMixDesc[2] = it->second.m_iMixDesc[2];

	pMsg.m_iMixAdvice[0] = it->second.m_iMixAdvice[0];
	pMsg.m_iMixAdvice[1] = it->second.m_iMixAdvice[1];
	pMsg.m_iMixAdvice[2] = it->second.m_iMixAdvice[2];

	pMsg.m_dwRequiredZen = it->second.ZenMix;    // Example zen cost
	if (it->second.FakeRate > 0)
	{
		pMsg.m_iSuccessRate = it->second.FakeRate;
	}
	else
	{
		pMsg.m_iSuccessRate = it->second.Rate[lpObj->AccountLevel];
	}
	

	for (std::vector<REQITEMMIX_DATA>::iterator itItem = it->second.mReqItemMix.begin(); itItem != it->second.mReqItemMix.end(); itItem++)
	{
		if (itItem == it->second.mReqItemMix.end())
		{
			break;
		}

		ListMixItem_Send info;
		info.m_sTypeMin = itItem->IndexItemMin;
		info.m_sTypeMax = itItem->IndexItemMax;
		info.m_iLevelMin = itItem->MinLevel;
		info.m_iLevelMax = itItem->MaxLevel;
		info.m_iOptionMin = itItem->MinOpt;
		info.m_iOptionMax = 255;
		info.m_iDurabilityMin = (BYTE)itItem->Dur;
		info.m_iDurabilityMax = (BYTE)255;
		info.m_iCountMin = itItem->Count;
		info.m_iCountMax = itItem->Count;
		info.m_dwSpecialItem = 0;

		if (itItem->NeedExl > 100)
		{
			// Trường hợp yêu cầu >= X dòng EXL
			info.m_dwSpecialItem = itItem->NeedExl - 100;
		}
		else if (itItem->NeedExl > 0 && itItem->NeedExl <= 63)
		{
			// Trường hợp yêu cầu mã option EXL cụ thể
			info.m_dwSpecialItem = itItem->NeedExl; // Gửi nguyên giá trị (client sẽ hiểu là exact match)
		}

		LogAdd(LOG_BLUE, "[SendMix] TypeMin:%d TypeMax:%d NeedExl:%d -> m_iExlCount:%d",
			itItem->IndexItemMin, itItem->IndexItemMax, itItem->NeedExl, info.m_dwSpecialItem);

		/*if (itItem->NeedExl > 0)
		{
			info.m_dwSpecialItem |= RCP_SP_EXCELLENT;
		}*/

		if (itItem->NeedAnc > 0)
		{
			info.m_dwSpecialItem |= RCP_SP_SETITEM;
		}
		if (itItem->Need380 > 0)
		{
			info.m_dwSpecialItem |= RCP_SP_ADD380ITEM;
		}
		if (itItem->NeedHarmory > 0)
		{
			info.m_dwSpecialItem |= RCP_SP_HARMONY;
		}

		pMsg.Count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}
	pMsg.m_iNumMixSoruces = pMsg.Count;
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(Index, send, size);
}
void CIGMUCustomMix::ClearIndex(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->Index) == false)
	{
		return;
	}

	if (lpObj->XTCustomMixIndex != -1)
	{
		lpObj->XTCustomMixIndex = -1;
	}
}
int CIGMUCustomMix::getNumberOfExcOptions(int checksum)
{
	int count = 0;
	int ExcOrgArr[6] = { 1, 2, 4, 8, 16, 32 };

	for (int i = 0; i < 6; i++)
	{
		if ((checksum & ExcOrgArr[i]) != 0)
		{
			count++;
		}
	}
	return count;
}


int CIGMUCustomMix::GetChaosBoxItemCount(LPOBJ lpObj, int MinIndex , int MaxIndex, int MinLevel, int MaxLevel, int Dur, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl, int NeedAnc , int Need380 , int NeedHarmory) // OK
{
	int count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() != 0)
		{
			if (lpObj->ChaosBox[n].m_Index < MinIndex)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index > MaxIndex)
			{
				continue;
			}

			if (MinLevel != 0 && MinLevel > lpObj->ChaosBox[n].m_Level)
			{
				continue;
			}
			if (MaxLevel != 0 && lpObj->ChaosBox[n].m_Level > MaxLevel)
			{
				continue;
			}
			if (Dur != 0 && lpObj->ChaosBox[n].m_Durability < Dur)
			{
				continue;
			}
			if (MinOpt > 0 && MinOpt > lpObj->ChaosBox[n].m_Option3*4)
			{
				continue;
			}
			if (NeedSkill != 0 && !lpObj->ChaosBox[n].m_Option1)
			{
				continue;
			}
			if (NeedLuck != 0 && !lpObj->ChaosBox[n].m_Option2)
			{
				continue;
			}
			/*if (NeedExl != 0 && !lpObj->ChaosBox[n].IsExcItem())
			{
				continue;
			}*/
			if (NeedExl != 0)
			{
				if (NeedExl > 100)
				{
					int countExl = NeedExl - 100;
					if (getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption) < countExl)
					{
						continue;
					}
				}
				else if (NeedExl <= 63)
				{
					if (lpObj->ChaosBox[n].m_NewOption != NeedExl)
					{
						continue;
					}
				}
				else
				{
					// Nếu là trường hợp khác (phòng hờ)
					if (!lpObj->ChaosBox[n].IsExcItem())
					{
						continue;
					}
				}
			}

			if (NeedAnc != 0 && !lpObj->ChaosBox[n].IsSetItem())
			{
				continue;
			}
			if (Need380 != 0 && !lpObj->ChaosBox[n].Is380Item())
			{
				continue;
			}
			if (NeedHarmory != 0 && !lpObj->ChaosBox[n].IsJewelOfHarmonyItem())
			{
				continue;
			}

			count += 1;

		}
	}

	return count;
}

int GetMixExlOpt(int ExlOpt, int IndexItem) // OK
{
	int count = 0;
	int NewOption = 0;
	bool inRange = false;
	if (!inRange)
	{
		while (true)
		{
			if (count >= ExlOpt || count >= MAX_EXC_OPTION)
			{
				break;
			}

			int value = 1 << (GetLargeRand() % MAX_EXC_OPTION);

			if ((NewOption & value) == 0)
			{
				NewOption |= value;
				count++;
			}
		}
	}

	return NewOption;
}

void CIGMUCustomMix::CustomItemMix(LPOBJ lpObj, int HeadCode) // OK
{
	if (gObjIsConnected(lpObj->Index) == false)
	{
		return;
	}
	

	if (lpObj->XTCustomMixIndex == -1 || lpObj->XTCustomMixIndex != HeadCode)
	{
		return;
	}

	std::map<int, MIXGROUP_DATA>::iterator it = this->mMixGroupData.find(lpObj->XTCustomMixIndex);
	int TotalCount = 0;
	int MixItemCount = 0;
	int SlotItemChinh = -1;
	if (it == this->mMixGroupData.end())
	{
		return;
	}
	for (std::vector<REQITEMMIX_DATA>::iterator itItem = it->second.mReqItemMix.begin(); itItem != it->second.mReqItemMix.end(); itItem++)
	{
		if (itItem == it->second.mReqItemMix.end())
		{
			break;
		}

		TotalCount += itItem->Count;
		MixItemCount += GetChaosBoxItemCount(lpObj, itItem->IndexItemMin, itItem->IndexItemMax, itItem->MinLevel, itItem->MaxLevel, itItem->Dur, itItem->MinOpt, itItem->NeedLuck, itItem->NeedSkill, itItem->NeedExl, itItem->NeedAnc,itItem->Need380,itItem->NeedHarmory);

		if (TotalCount != 0 && MixItemCount != 0 && MixItemCount != TotalCount)
		{
			gChaosBox.GCChaosMixSend(lpObj->Index, 7, 0);
			return;
		}

		for (int slot = 0; slot < CHAOS_BOX_SIZE; slot++)
		{
			if (lpObj->ChaosBox[slot].IsItem() == 0)
			{
				continue;
			}

			if (itItem->ItemChinh == 1 )	// validación si existe el item
			{
				if (itItem->IndexItemMin >= lpObj->ChaosBox[slot].m_Index && itItem->IndexItemMax <= lpObj->ChaosBox[slot].m_Index)
				{
					SlotItemChinh = slot; 
					
				}
				
			}
		}

	}
	if (lpObj->Money < it->second.ZenMix)
	{
		gChaosBox.GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}
	if (lpObj->Money >= it->second.ZenMix)
	{
		lpObj->Money -= it->second.ZenMix;

		GCMoneySend(lpObj->Index, lpObj->Money);
	}
	CItem CacheItemChinhMix;

	CacheItemChinhMix.Clear();

	if (SlotItemChinh != -1)
	{
		CacheItemChinhMix = lpObj->ChaosBox[SlotItemChinh];
	}

	srand(static_cast<int>(time(NULL)));
	int random = rand() % 100;
	CRandomManager RandomManager;
	WORD iIndex = 0;

	CRandomManager RandomMng;

	for (int n = 0; n < it->second.mSuccessItemMix.size(); n++)
	{
		RandomMng.AddElement(n, it->second.mSuccessItemMix[n].SuccessRate);
	}
	RandomMng.GetRandomElement(&iIndex);

	if (random <= it->second.Rate[lpObj->AccountLevel])
	{
		
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
		time_t t = time(NULL);
		localtime(&t);
		DWORD iTime = (DWORD)t + it->second.mSuccessItemMix[iIndex].Time * 60;
		if (it->second.KeepOption == 1)
		{
			if (it->second.mSuccessItemMix[iIndex].Time > 0)
			{
				GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, CacheItemChinhMix.m_Option1, CacheItemChinhMix.m_Option2, CacheItemChinhMix.m_Option3, -1, CacheItemChinhMix.m_NewOption, CacheItemChinhMix.m_SetOption, 0, 0, CacheItemChinhMix.m_SocketOption, CacheItemChinhMix.m_SocketOptionBonus, iTime, CacheItemChinhMix.m_IsLockItem);
			}
			else
			{
				GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, CacheItemChinhMix.m_Option1, CacheItemChinhMix.m_Option2, CacheItemChinhMix.m_Option3, -1, CacheItemChinhMix.m_NewOption, CacheItemChinhMix.m_SetOption, 0, 0, CacheItemChinhMix.m_SocketOption, CacheItemChinhMix.m_SocketOptionBonus, 0, CacheItemChinhMix.m_IsLockItem);
			}

			gLog.Output(LOG_CHAOS_MIX,
				"[CustomMix Keep][Success][%s][%s] Mix thành công [%s] - (Level: %d, Dur: %d, Skill: %d, Luck: %d, Option: %d, Excellent: %d, Set: %d, "
				"Harmony: %d, Socket: [%d, %d, %d, %d, %d], Lock: %d)",
				lpObj->Account, lpObj->Name, gItemManager.GetItemName(it->second.mSuccessItemMix[iIndex].IndexItem),
				it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, CacheItemChinhMix.m_Option1, CacheItemChinhMix.m_Option2, CacheItemChinhMix.m_Option3, CacheItemChinhMix.m_NewOption, CacheItemChinhMix.m_SetOption, CacheItemChinhMix.m_JewelOfHarmonyOption,
				CacheItemChinhMix.m_SocketOption[0], CacheItemChinhMix.m_SocketOption[1], CacheItemChinhMix.m_SocketOption[2], CacheItemChinhMix.m_SocketOption[3], CacheItemChinhMix.m_SocketOption[4],CacheItemChinhMix.m_IsLockItem);
		}
		else
		{
			if (it->second.mSuccessItemMix[iIndex].IntRanomExl == 0)
			{
				if (it->second.mSuccessItemMix[iIndex].Time > 0)
				{
					GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, RandomWithRate(it->second.mSuccessItemMix[iIndex].RateSkill), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateLuck), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateOpt), -1, 
						it->second.mSuccessItemMix[iIndex].RateExc, it->second.mSuccessItemMix[iIndex].RateSet, 0, 0, ItemSocketOption, 0, iTime, CacheItemChinhMix.m_IsLockItem);
				}
				else
				{
					
					GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, (BYTE)it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, RandomWithRate(it->second.mSuccessItemMix[iIndex].RateSkill), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateLuck), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateOpt), -1, 
						it->second.mSuccessItemMix[iIndex].RateExc, it->second.mSuccessItemMix[iIndex].RateSet, 0, 0, ItemSocketOption, 0, 0, CacheItemChinhMix.m_IsLockItem);
				}
			}
			else
			{
				if (it->second.mSuccessItemMix[iIndex].Time > 0)
				{
					GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, RandomWithRate(it->second.mSuccessItemMix[iIndex].RateSkill), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateLuck), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateOpt), -1,
						GetMixExlOpt( it->second.mSuccessItemMix[iIndex].RateExc, it->second.mSuccessItemMix[iIndex].IndexItem), it->second.mSuccessItemMix[iIndex].RateSet, 0, 0, ItemSocketOption, 0, iTime, CacheItemChinhMix.m_IsLockItem);
				}
				else
				{
					GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, it->second.mSuccessItemMix[iIndex].IndexItem, (BYTE)it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, RandomWithRate(it->second.mSuccessItemMix[iIndex].RateSkill), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateLuck), RandomWithRate(it->second.mSuccessItemMix[iIndex].RateOpt), -1, 
						GetMixExlOpt(it->second.mSuccessItemMix[iIndex].RateExc, it->second.mSuccessItemMix[iIndex].IndexItem), it->second.mSuccessItemMix[iIndex].RateSet, 0, 0, ItemSocketOption, 0, 0, CacheItemChinhMix.m_IsLockItem);
				}
			}
			
			gLog.Output(LOG_CHAOS_MIX,
				"[CustomMix No Keep][Success][%s][%s] Mix thành công [%s] - (Level: %d, Dur: %d, Skill: %d, Luck: %d, Option: %d, Excellent: %d, Set: %d, "
				"Harmony: %d, Socket: [%d, %d, %d, %d, %d], Lock: %d)",
				lpObj->Account, lpObj->Name, gItemManager.GetItemName(it->second.mSuccessItemMix[iIndex].IndexItem),
				it->second.mSuccessItemMix[iIndex].RateLevel, it->second.mSuccessItemMix[iIndex].Dur, CacheItemChinhMix.m_Option1, CacheItemChinhMix.m_Option2, CacheItemChinhMix.m_Option3, CacheItemChinhMix.m_NewOption, CacheItemChinhMix.m_SetOption, CacheItemChinhMix.m_JewelOfHarmonyOption,
				CacheItemChinhMix.m_SocketOption[0], CacheItemChinhMix.m_SocketOption[1], CacheItemChinhMix.m_SocketOption[2], CacheItemChinhMix.m_SocketOption[3], CacheItemChinhMix.m_SocketOption[4],CacheItemChinhMix.m_IsLockItem);
			
		}
		gIGMU_CustomMix.ClearIndex(lpObj);
		//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessageA(0), lpObj->Name, gItemManager.GetItemName(it->second.mSuccessItemMix[iIndex].IndexItem));
		
		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, this->GetMessageA(0), lpObj->Name, gItemManager.GetItemName(it->second.mSuccessItemMix[iIndex].IndexItem));
		//GDGlobalChaosMixSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);


	}
	else
	{
		if (it->second.FailType == 1)
		{
			gChaosBox.ChaosBoxItemKeep(lpObj, SlotItemChinh);
			
		}
		else if (it->second.FailType == 2)
		{
			gChaosBox.ChaosBoxItemDown(lpObj, SlotItemChinh);
		}
		else
		{
			gChaosBox.ChaosBoxInit(lpObj);
		}
		
		gChaosBox.GCChaosBoxSend(lpObj, 0);

		gChaosBox.GCChaosMixSend(lpObj->Index, 0, 0);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, this->GetMessageA(1), lpObj->Name, gItemManager.GetItemName(it->second.mSuccessItemMix[iIndex].IndexItem));
	}
}
#endif