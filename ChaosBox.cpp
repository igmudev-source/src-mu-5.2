// ChaosBox.cpp: implementation of the CChaosBox class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ChaosBox.h"
#include "CastleSiegeSync.h"
#include "CustomMix.h"
#include "CustomWingMix.h"
#include "DSProtocol.h"
#include "ItemBagManager.h"
#include "ItemOptionRate.h"
#include "JewelOfHarmonyOption.h"
#include "JewelOfHarmonyType.h"
#include "Log.h"
#include "LuckyItem.h"
#include "Notice.h"
#include "PentagramSystem.h"
#include "RandomManager.h"
#include "ServerInfo.h"
#include "SetItemType.h"
#include "Shop.h"
#include "SocketItemOption.h"
#include "SocketItemType.h"
#include "Util.h"
#include "ItemStack.h"
#include "IGMU_CustomMix.h"
#include "Message.h"
#include "MapServerManager.h"
#include "ItemLevel.h"
#include "CrywolfSync.h"
#include "IGMU_CustomMixV2.h"


CChaosBox gChaosBox;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CChaosBox::CChaosBox() // OK
{
	this->m_SeniorMixLimitDay = 0;

	this->m_SeniorMixLimitMonth = 0;

	this->m_SeniorMixLimitYear = 0;

	this->m_SeniorMixAccumulated = 0;
}

CChaosBox::~CChaosBox() // OK
{

}

void CChaosBox::ChaosBoxInit(LPOBJ lpObj) // OK
{
	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		lpObj->ChaosBox[n].Clear();
		lpObj->ChaosBoxMap[n] = 0xFF;
	}
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.ClearIndex(lpObj);
#endif
	lpObj->m_LastHasTalisman = 0;
	lpObj->m_LastCustomBonusRate = 0;
}

void CChaosBox::GetCountIncrease(CItem* lpItem, int& ItemCount)
{
	if (gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level) != 0)
	{
		ItemCount += lpItem->m_Durability;
	}
	else
	{
		ItemCount++;
	}
}

void CChaosBox::ChaosBoxItemDown(LPOBJ lpObj, int slot) // OK
{
	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (n != slot)
		{
			lpObj->ChaosBox[n].Clear();
			lpObj->ChaosBoxMap[n] = 0xFF;
			continue;
		}

		CItem* lpItem = &lpObj->ChaosBox[n];

		int previousLockStatus = lpObj->ChaosBox[n].m_IsLockItem; // Lưu trạng thái Lock trước khi nâng cấp

		lpItem->m_Level = 0;

		float dur = (float)gItemManager.GetItemDurability(lpItem->m_Index, lpItem->m_Level, lpItem->IsExcItem(), lpItem->IsSetItem());

		lpItem->m_Durability = dur * (lpItem->m_Durability / lpItem->m_BaseDurability);

		lpItem->m_IsLockItem = previousLockStatus;

		lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);
	}
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.ClearIndex(lpObj);
#endif
}

void CChaosBox::ChaosBoxItemKeep(LPOBJ lpObj, int slot) // OK
{
	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (n != slot)
		{
			lpObj->ChaosBox[n].Clear();
			lpObj->ChaosBoxMap[n] = 0xFF;
			continue;
		}
	}
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.ClearIndex(lpObj);
#endif
}

void CChaosBox::ChaosBoxItemSave(LPOBJ lpObj) // OK
{
	if (gObjInventoryCommit(lpObj->Index) != 0)
	{
		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() != 0)
			{
				gItemManager.InventoryInsertItem(lpObj->Index, lpObj->ChaosBox[n]);
			}
		}
	}
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.ClearIndex(lpObj);
#endif
}

int CChaosBox::GetTalismanOfLuckRateSafe(LPOBJ lpObj)
{
	int addRate = 0;
	int count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
			continue;

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 53)) // Talisman of Luck
		{
			int dur = (int)lpObj->ChaosBox[n].m_Durability;
			if (dur > 0)
			{
				addRate += dur; // mỗi Durability = +1% rate
				count++;
			}
		}
	}

	if (addRate > MAX_TALISMAN_OF_LUCK)
	{
		//LogAdd(LOG_RED, "[TalismanOfLuck] Rate %d vượt MAX_TALISMAN_OF_LUCK %d", addRate, MAX_TALISMAN_OF_LUCK);
		return -1; // lỗi vượt giới hạn
	}

	//LogAdd(LOG_BLUE, "[TalismanOfLuck] Tổng cộng talisman count: %d, addRate: %d", count, addRate);

	return addRate;
}

bool CChaosBox::GetTalismanOfLuckRate(LPOBJ lpObj, int* rate) // OK
{
	int count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 53)) // Talisman of Luck
		{
			count += (int)lpObj->ChaosBox[n].m_Durability;
		}
	}

	(*rate) += count;

	return ((count > MAX_TALISMAN_OF_LUCK) ? 0 : 1);
}

bool CChaosBox::GetElementalTalismanOfLuckRate(LPOBJ lpObj, int* rate) // OK
{
	int count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 189)) // Elemental Talisman of Luck
		{
			count += (int)lpObj->ChaosBox[n].m_Durability;
		}
	}

	(*rate) += count;

	return ((count > MAX_TALISMAN_OF_LUCK) ? 0 : 1);
}

void CChaosBox::ChaosItemMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int ItemCount = 0;
	int ItemMoney = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			lpObj->ChaosBox[n].OldValue();
			ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13) || lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			//ItemCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ItemCount);
			lpObj->ChaosBox[n].OldValue();
			ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount == 0 || ItemCount == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_ChaosItemMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 20000);
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_ChaosItemMixRate[lpObj->AccountLevel];
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = lpObj->ChaosSuccessRate * gServerInfo.m_ChaosItemZen;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE ItemLevel = 0;
		BYTE ItemOption1 = 0;
		BYTE ItemOption2 = 0;
		BYTE ItemOption3 = 0;

		CRandomManager RandomManager;

		RandomManager.AddElement(GET_ITEM(2, 6), 1);

		RandomManager.AddElement(GET_ITEM(4, 6), 1);

		RandomManager.AddElement(GET_ITEM(5, 7), 1);

		RandomManager.GetRandomElement(&ItemIndex);

		gItemOptionRate.GetItemOption0(3, &ItemLevel);

		gItemOptionRate.GetItemOption1(3, &ItemOption1);

		gItemOptionRate.GetItemOption2(3, &ItemOption2);

		gItemOptionRate.GetItemOption3(3, &ItemOption3);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, ItemLevel, 0, ItemOption1, ItemOption2, ItemOption3, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[ChaosItemMix][Success][%s][%s] - Item : %s - Level : %d (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(ItemIndex), ItemLevel, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[ChaosItemMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::DevilSquareMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int EyeCount = 0;
	int EyeLevel = 0;
	int KeyCount = 0;
	int KeyLevel = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 17))
		{
			EyeCount++;
			EyeLevel = lpObj->ChaosBox[n].m_Level;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 18))
		{
			KeyCount++;
			KeyLevel = lpObj->ChaosBox[n].m_Level;
		}
	}

	if (ChaosCount != 1 || EyeCount != 1 || KeyCount != 1 || EyeLevel != KeyLevel)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (EyeLevel > 7 || KeyLevel > 7)
	{
		this->GCChaosMixSend(lpObj->Index, 8, 0);
		return;
	}

	switch (EyeLevel)
	{
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen1[lpObj->AccountLevel];
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen2[lpObj->AccountLevel];
		break;
	case 3:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate3[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen3[lpObj->AccountLevel];
		break;
	case 4:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate4[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen4[lpObj->AccountLevel];
		break;
	case 5:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate5[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen5[lpObj->AccountLevel];
		break;
	case 6:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate6[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen6[lpObj->AccountLevel];
		break;
	case 7:
		lpObj->ChaosSuccessRate = gServerInfo.m_DevilSquareMixRate7[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_DevilSquareMixZen7[lpObj->AccountLevel];
		break;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(14, 19), EyeLevel, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[DevilSquareMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[DevilSquareMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

//void CChaosBox::PlusItemLevelMix(LPOBJ lpObj, int type) // OK
//{
//	int ChaosCount = 0;
//	int BlessCount = 0;
//	int SoulCount = 0;
//	int ItemCount = 0;
//	int ItemSlot = 0;
//	int ChaosAmulet = 0;
//	int ElementalChaosAmulet = 0;
//
//	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
//	{
//		if (lpObj->ChaosBox[n].IsItem() == 0)
//		{
//			continue;
//		}
//
//		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
//		{
//			//ChaosCount++;
//			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
//		}
//		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
//		{
//			//BlessCount++;
//			this->GetCountIncrease(&lpObj->ChaosBox[n], BlessCount);
//		}
//		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
//		{
//			//SoulCount++;
//			this->GetCountIncrease(&lpObj->ChaosBox[n], SoulCount);
//		}
//		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 96))
//		{
//			ChaosAmulet++;
//		}
//		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 190))
//		{
//			ElementalChaosAmulet++;
//		}
//		else if (lpObj->ChaosBox[n].m_Level == (9 + type))
//		{
//			ItemCount++;
//			ItemSlot = n;
//		}
//	}
//
//	if (ChaosCount != 1 || SoulCount < (type + 1) || BlessCount < (type + 1) || ItemCount != 1)
//	{
//		this->GCChaosMixSend(lpObj->Index, 7, 0);
//		return;
//	}
//
//	switch (type)
//	{
//	case 0:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate1[lpObj->AccountLevel];
//		break;
//	case 1:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate2[lpObj->AccountLevel];
//		break;
//	case 2:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate3[lpObj->AccountLevel];
//		break;
//	case 3:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate4[lpObj->AccountLevel];
//		break;
//	case 4:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate5[lpObj->AccountLevel];
//		break;
//	case 5:
//		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate6[lpObj->AccountLevel];
//		break;
//	}
//
//	if (lpObj->ChaosBox[ItemSlot].m_Option2 != 0)
//	{
//		lpObj->ChaosSuccessRate += gServerInfo.m_AddLuckSuccessRate2[lpObj->AccountLevel];
//	}
//
//	if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() == 0 && this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
//	{
//		this->GCChaosMixSend(lpObj->Index, 240, 0);
//		return;
//	}
//
//	if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() != 0 && this->GetElementalTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
//	{
//		this->GCChaosMixSend(lpObj->Index, 240, 0);
//		return;
//	}
//
//	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
//
//	lpObj->ChaosMoney = 2000000 * (type + 1);
//
//	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
//
//	lpObj->ChaosMoney += TaxMoney;
//
//	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
//	{
//		this->GCChaosMixSend(lpObj->Index, 2, 0);
//		return;
//	}
//
//	lpObj->Money -= lpObj->ChaosMoney;
//
//	GCMoneySend(lpObj->Index, lpObj->Money);
//
//	gCastleSiegeSync.AddTributeMoney(TaxMoney);
//
//	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
//	{
//		CItem item = lpObj->ChaosBox[ItemSlot];
//
//		item.m_Level++;
//
//		item.m_Durability = (float)gItemManager.GetItemDurability(item.m_Index, item.m_Level, item.IsExcItem(), item.IsSetItem());
//
//		item.m_Durability = (item.m_Durability * lpObj->ChaosBox[ItemSlot].m_Durability) / item.m_BaseDurability;
//
//		this->ChaosBoxInit(lpObj);
//
//		gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);
//
//		this->GCChaosMixSend(lpObj->Index, 1, &item);
//
//		gObjCustomLogPlusChaosMix(lpObj, type, item.m_Index, 0);
//
//		gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
//	}
//	else
//	{
//		gObjCustomLogPlusChaosMix(lpObj, type, lpObj->ChaosBox[ItemSlot].m_Index, 1);
//
//		if (ChaosAmulet == 0 && ElementalChaosAmulet == 0)
//		{
//#if(GAMESERVER_UPDATE>=701)
//
//			gPentagramSystem.DelAllPentagramJewelInfo(lpObj, &lpObj->ChaosBox[ItemSlot], 0);
//
//#endif
//
//			this->ChaosBoxInit(lpObj);
//
//			this->GCChaosBoxSend(lpObj, 0);
//
//			this->GCChaosMixSend(lpObj->Index, 0, 0);
//
//			gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet));
//		}
//		else
//		{
//			this->ChaosBoxItemDown(lpObj, ItemSlot);
//
//			this->GCChaosBoxSend(lpObj, 0);
//
//			this->GCChaosMixSend(lpObj->Index, 0, 0);
//
//			gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet));
//		}
//	}
//}


void CChaosBox::PlusItemLevelMix(LPOBJ lpObj, int type) // OK
{
	int ChaosCount = 0;
	int BlessCount = 0;
	int SoulCount = 0;
	int ItemCount = 0;
	int ItemSlot = 0;
	int ChaosAmulet = 0;
	int ElementalChaosAmulet = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			//GetChaosBoxCount(lpObj->ChaosBox[n].m_Index, ChaosCount, lpObj->ChaosBox[n].m_Durability);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			this->GetCountIncrease(&lpObj->ChaosBox[n], BlessCount);
			//GetChaosBoxCount(lpObj->ChaosBox[n].m_Index, BlessCount, lpObj->ChaosBox[n].m_Durability);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			this->GetCountIncrease(&lpObj->ChaosBox[n], SoulCount);
			//GetChaosBoxCount(lpObj->ChaosBox[n].m_Index, SoulCount, lpObj->ChaosBox[n].m_Durability);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 96))
		{
			ChaosAmulet++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 190))
		{
			ElementalChaosAmulet++;
		}
		else if (lpObj->ChaosBox[n].m_Level == (9 + type))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (gServerInfo.PlusItemLevel10Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 9)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}
	else if (gServerInfo.PlusItemLevel11Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 10)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}
	else if (gServerInfo.PlusItemLevel12Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 11)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}
	else if (gServerInfo.PlusItemLevel13Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 12)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}
	else if (gServerInfo.PlusItemLevel14Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 13)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}
	else if (gServerInfo.PlusItemLevel15Switch == 0 && lpObj->ChaosBox[ItemSlot].m_Level == 14)
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2289));
		return;
	}

	if (ChaosCount != 1 || SoulCount < (type + 1) || BlessCount < (type + 1) || ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	switch (type)
	{
	case 0:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate3[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 3:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate4[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 4:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate5[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 5:
		lpObj->ChaosSuccessRate = gServerInfo.m_PlusItemLevelMixRate6[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	}

	if (lpObj->ChaosBox[ItemSlot].m_Option2 != 0)
	{
		lpObj->ChaosSuccessRate += gServerInfo.m_AddLuckSuccessRate2[lpObj->AccountLevel];
	}

	if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() == 0 && this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() != 0 && this->GetElementalTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = gServerInfo.m_LevelItemMixZen * (type + 1);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	CItem item = lpObj->ChaosBox[ItemSlot];


	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		int previousLockStatus = lpObj->ChaosBox[ItemSlot].m_IsLockItem; // Lưu trạng thái Lock trước khi nâng cấp

		item.m_Level++;

		item.m_Durability = (float)gItemManager.GetItemDurability(item.m_Index, item.m_Level, item.IsExcItem(), item.IsSetItem());

		item.m_Durability = (item.m_Durability * lpObj->ChaosBox[ItemSlot].m_Durability) / item.m_BaseDurability;

		if (ItemLock && !previousLockStatus)
		{
			item.m_IsLockItem = ItemLock;
		}
		else
		{
			item.m_IsLockItem = previousLockStatus;
		}

		this->ChaosBoxInit(lpObj);

		gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

		this->GCChaosMixSend(lpObj->Index, 1, &item);

		gObjCustomLogPlusChaosMix(lpObj, type, item.m_Index, 0);

		//gObjCustomLogPlusChaosMix10(lpObj, type, item.m_Index);

		//gObjCustomLogPlusChaosMix11(lpObj, type, item.m_Index);

		//gObjCustomLogPlusChaosMix12(lpObj, type, item.m_Index);

		//gObjCustomLogPlusChaosMix13(lpObj, type, item.m_Index);

		//gObjCustomLogPlusChaosMix14(lpObj, type, item.m_Index);

		//gObjCustomLogPlusChaosMix15(lpObj, type, item.m_Index);

		//gLog.Output(LOG_CHAOS_MIX,"[PlusItemLevelMix][Success][%s][%s] - [ %s + %d ] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d, Seri : %d)",lpObj->Account,lpObj->Name, gItemManager.GetItemName(item.m_Index), item.m_Level,type,lpObj->ChaosSuccessRate,lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet), item.m_Serial);
		//GDCharacterInfoSaveSend(lpObj->Index);

		gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Success][%s][%s] - [ %s + %d ] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d, Seri : %08X) / (Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmonyOption: %03d, ItemOptionEx: %03d, SocketOption: %03d, %03d, %03d, %03d, %03d), ItemLock %d , ItemLockStatus %d"
			, lpObj->Account, lpObj->Name, gItemManager.GetItemName(item.m_Index), item.m_Level, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet), item.m_Serial, item.m_Option1, item.m_Option2, item.m_Option3, item.m_NewOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption[0], item.m_SocketOption[1], item.m_SocketOption[2], item.m_SocketOption[3], item.m_SocketOption[4], ItemLock, previousLockStatus);
	}
	else
	{
		gObjCustomLogPlusChaosMix(lpObj, type, item.m_Index, 1);

		//CItem item = lpObj->ChaosBox[ItemSlot];
		//gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.g(1557), lpObj->Name, gItemManager.GetItemName(item.m_Index));

		if (ChaosAmulet == 0 && ElementalChaosAmulet == 0)
		{
#if(GAMESERVER_UPDATE>=701)

			gPentagramSystem.DelAllPentagramJewelInfo(lpObj, &lpObj->ChaosBox[ItemSlot], 0);

#endif

			this->ChaosBoxInit(lpObj);

			this->GCChaosBoxSend(lpObj, 0);

			this->GCChaosMixSend(lpObj->Index, 0, 0);

			gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Failure][%s][%s] - [ %s + %d ] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d, Seri : %08X)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(item.m_Index), item.m_Level, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet), item.m_Serial);

		}
		else
		{
			this->ChaosBoxItemDown(lpObj, ItemSlot);

			this->GCChaosBoxSend(lpObj, 0);

			this->GCChaosMixSend(lpObj->Index, 0, 0);

			gLog.Output(LOG_CHAOS_MIX, "[PlusItemLevelMix][Failure][%s][%s] - [ %s + %d ] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d, Seri: %08X)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(item.m_Index), item.m_Level, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, (ChaosAmulet + ElementalChaosAmulet), item.m_Serial);
		}
	}
}

void CChaosBox::DinorantMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int UniriaCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 2) && lpObj->ChaosBox[n].m_Durability == 255)
		{
			UniriaCount++;
		}
	}

	if (ChaosCount != 1 || UniriaCount != 10)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_DinorantMixRate[lpObj->AccountLevel];

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 500000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = GET_ITEM(13, 3);
		BYTE ItemNewOption = 0;

		gItemOptionRate.GetItemOption4(3, &ItemNewOption);

		gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 255, 0, 0, 0, -1, ItemNewOption, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[DinorantMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[DinorantMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::FruitMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int CreationCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
	}

	if (ChaosCount != 1 || CreationCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_FruitMixRate[lpObj->AccountLevel];

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 3000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		BYTE ItemLevel = GetLargeRand() % 5;

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 15), ItemLevel, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[FruitMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[FruitMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::Wing2Mix(LPOBJ lpObj, int type) // OK
{
	int ChaosCount = 0;
	int FeatherCount = 0;
	int SleeveCount = 0;
	int WingItemCount = 0;
	int WingItemMoney = 0;
	int ItemCount = 0;
	int ItemMoney = 0;
	int TalismanOfWingType = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 14) && lpObj->ChaosBox[n].m_Level == 0)
		{
			FeatherCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 14) && lpObj->ChaosBox[n].m_Level == 1)
		{
			SleeveCount++;
		}
		else if ((lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 0) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 2)) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 41))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			WingItemCount++;
			WingItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 88) && lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 92))
		{
			TalismanOfWingType = lpObj->ChaosBox[n].m_Index - GET_ITEM(13, 87);
		}
	}

	//pLog->LogMessage(MCD_SEND, "[Wing2Mix: %d][ChaosCount: %d][FeatherCount: %d][SleeveCount: %d][WingItemCount: %d][ItemCount: %d]", type, ChaosCount, FeatherCount, SleeveCount, WingItemCount, ItemCount);

	//gLog.Output(LOG_CHAOS_MIX, "[Wing2Mix][ChaosCount: %d][FeatherCount: %d][SleeveCount: %d][WingItemCount: %d][ItemCount: %d]", ChaosCount, FeatherCount, SleeveCount, WingItemCount, ItemCount);

	if (ChaosCount != 1 || (type == 0 && FeatherCount != 1) || (type == 1 && SleeveCount != 1) || WingItemCount != 1)
	{
		//pLog->LogMessage(MCD_SEND, "[Wing2Mix: %d][ERROR][GCChaosMixSend: %d]", type, 7);
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_Wing2MixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (WingItemMoney / 4000000) + (ItemMoney / 40000);
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_Wing2MixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		//pLog->LogMessage(MCD_SEND, "[Wing2Mix: %d][ERROR][GCChaosMixSend: %d]", type, 240);
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_Wing2MixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 90) ? 90 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = gServerInfo.m_Wing2Price;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		//pLog->LogMessage(MCD_SEND, "[Wing2Mix: %d][ERROR][GCChaosMixSend: %d]", type, 2);
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		if (type == 0)
		{
			WORD ItemIndex = 0;
			BYTE ItemOption2 = 0;
			BYTE ItemOption3 = 0;
			BYTE ItemNewOption = 0;

			CRandomManager RandomManager;

			RandomManager.AddElement(GET_ITEM(12, 3), 1);

			RandomManager.AddElement(GET_ITEM(12, 4), 1);

			RandomManager.AddElement(GET_ITEM(12, 5), 1);

			RandomManager.AddElement(GET_ITEM(12, 6), 1);

			if (gServerInfo.m_DisableWingMixSU != 1)
			{
				RandomManager.AddElement(GET_ITEM(12, 42), 1);
			}

			RandomManager.GetRandomElement(&ItemIndex);

			switch (TalismanOfWingType)
			{
			case 1:
				ItemIndex = GET_ITEM(12, 5);
				break;
			case 2:
				ItemIndex = GET_ITEM(12, 4);
				break;
			case 3:
				ItemIndex = GET_ITEM(12, 3);
				break;
			case 4:
				if (gServerInfo.m_DisableWingMixSU != 1)
					ItemIndex = GET_ITEM(12, 42); // Asa de SU
				else
					ItemIndex = GET_ITEM(12, 5); // Asa de SM
				break;
			case 5:
				ItemIndex = GET_ITEM(12, 6);
				break;
			}
			gItemOptionRate.GetItemOption2(4, &ItemOption2);

			gItemOptionRate.GetItemOption3(4, &ItemOption3);

			gItemOptionRate.GetItemOption4(4, &ItemNewOption);

			gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

			GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, ItemOption2, ItemOption3, -1, (ItemNewOption + (32 * (GetLargeRand() % 2))), 0, 0, 0, 0, 0xFF, 0, ItemLock);

			//THÔNG BÁO LÊN DISCORD
			char buff[256];
			wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
			gLog.Output(LOG_CHAOS_MIX, "[Wing2Mix][Success][%s][%s] - (Type: %d, Item: %s, ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, type, gItemManager.GetItemName(ItemIndex), lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
		}
		else
		{
			WORD ItemIndex = 0;
			BYTE ItemOption2 = 0;
			BYTE ItemOption3 = 0;
			BYTE ItemNewOption = 0;

			CRandomManager RandomManager;

#if(GAMESERVER_UPDATE>=601)
			if (gServerInfo.m_DisableWingMixRF != 1)
			{
				RandomManager.AddElement(GET_ITEM(12, 49), 1);
			}
#endif
			if (gServerInfo.m_DisableWingMixDL != 1)
			{
				RandomManager.AddElement(GET_ITEM(13, 30), 1);
			}
			else
			{
				RandomManager.AddElement(GET_ITEM(12, 3), 1);
			}

			RandomManager.GetRandomElement(&ItemIndex);

			gItemOptionRate.GetItemOption2(4, &ItemOption2);

			gItemOptionRate.GetItemOption3(4, &ItemOption3);

			gItemOptionRate.GetItemOption4(5, &ItemNewOption);

			gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

			GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, ItemOption2, ItemOption3, -1, (ItemNewOption + 32), 0, 0, 0, 0, 0xFF, 0, ItemLock);

			//THÔNG BÁO LÊN DISCORD
			char buff[256];
			wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
			gLog.Output(LOG_CHAOS_MIX, "[Wing2Mix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
		}

		//pLog->LogMessage(MCD_SEND, "[Wing2Mix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(1562), lpObj->Name);

		gLog.Output(LOG_CHAOS_MIX, "[Wing2Mix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::BloodCastleMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int ScrollCount = 0;
	int ScrollLevel = 0;
	int BoneCount = 0;
	int BoneLevel = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 16))
		{
			ScrollCount++;
			ScrollLevel = lpObj->ChaosBox[n].m_Level;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 17))
		{
			BoneCount++;
			BoneLevel = lpObj->ChaosBox[n].m_Level;
		}
	}

	if (ChaosCount != 1 || ScrollCount != 1 || BoneCount != 1 || ScrollLevel != BoneLevel)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (ScrollLevel > 8 || BoneLevel > 8)
	{
		this->GCChaosMixSend(lpObj->Index, 8, 0);
		return;
	}

	switch (ScrollLevel)
	{
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen1[lpObj->AccountLevel];
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen2[lpObj->AccountLevel];
		break;
	case 3:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate3[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen3[lpObj->AccountLevel];
		break;
	case 4:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate4[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen4[lpObj->AccountLevel];
		break;
	case 5:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate5[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen5[lpObj->AccountLevel];
		break;
	case 6:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate6[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen6[lpObj->AccountLevel];
		break;
	case 7:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate7[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen7[lpObj->AccountLevel];
		break;
	case 8:
		lpObj->ChaosSuccessRate = gServerInfo.m_BloodCastleMixRate8[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = gServerInfo.m_BloodCastleMixZen8[lpObj->AccountLevel];
		break;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) <= lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 18), ScrollLevel, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[BloodCastleMix][Success][%s][%s] - Item: Vé BC %d -  (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, ScrollLevel, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[BloodCastleMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::Wing1Mix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int ChaosItem = 0;
	int ItemCount = 0;
	int ItemMoney = 0;
	int ItemLock = 0;
	int TalismanOfWingType = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			lpObj->ChaosBox[n].OldValue();
			ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13) || lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			//ItemCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ItemCount);
			lpObj->ChaosBox[n].OldValue();
			ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
		}
		else if ((lpObj->ChaosBox[n].m_Index == GET_ITEM(2, 6) || lpObj->ChaosBox[n].m_Index == GET_ITEM(4, 6) || lpObj->ChaosBox[n].m_Index == GET_ITEM(5, 7)) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ChaosItem++;
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 83) && lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 86))
		{
			TalismanOfWingType = lpObj->ChaosBox[n].m_Index - GET_ITEM(13, 82);
		}
	}

	if (ChaosCount == 0 || ChaosItem == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_Wing1MixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 20000);
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_Wing1MixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	//lpObj->ChaosMoney = lpObj->ChaosSuccessRate * 10000;

	lpObj->ChaosMoney = gServerInfo.m_Wing1Price; //giá wing1

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE ItemOption2 = 0;
		BYTE ItemOption3 = 0;

		CRandomManager RandomManager;

		RandomManager.AddElement(GET_ITEM(12, 0), 1);

		RandomManager.AddElement(GET_ITEM(12, 1), 1);

		RandomManager.AddElement(GET_ITEM(12, 2), 1);

		if (gServerInfo.m_DisableWingMixSU != 1)
		{
			RandomManager.AddElement(GET_ITEM(12, 41), 1);
		}

		RandomManager.GetRandomElement(&ItemIndex);

		switch (TalismanOfWingType)
		{
		case 1:
			ItemIndex = GET_ITEM(12, 2);
			break;
		case 2:
			ItemIndex = GET_ITEM(12, 1);
			break;
		case 3:
			ItemIndex = GET_ITEM(12, 0);
			break;
		case 4:
			if (gServerInfo.m_DisableWingMixSU != 1)
			{
				ItemIndex = GET_ITEM(12, 41); //asa de SU
			}
			else
			{
				ItemIndex = GET_ITEM(12, 0); // Asa de SM
			}
			break;
		}

		gItemOptionRate.GetItemOption2(5, &ItemOption2);

		gItemOptionRate.GetItemOption3(5, &ItemOption3);

		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, ItemOption2, ItemOption3, -1, 0, 0, 0, 0, 0, 0xFF, 0, ItemLock);

		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
		gLog.Output(LOG_CHAOS_MIX, "[Wing1Mix][Success][%s][%s] - Item: %s (ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(ItemIndex), lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(1561), lpObj->Name);

		gLog.Output(LOG_CHAOS_MIX, "[Wing1Mix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
}

void CChaosBox::PetMix(LPOBJ lpObj, int type) // OK
{
	int ChaosCount = 0;
	int SoulOfDarkHorseCount = 0;
	int SoulOfDarkSpiritCount = 0;
	int BlessCount = 0;
	int SoulCount = 0;
	int CreationCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 31) && lpObj->ChaosBox[n].m_Level == 0)
		{
			SoulOfDarkHorseCount++;
			//this->GetCountIncrease(&lpObj->ChaosBox[n], SoulOfDarkHorseCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 31) && lpObj->ChaosBox[n].m_Level == 1)
		{
			SoulOfDarkSpiritCount++;
			//this->GetCountIncrease(&lpObj->ChaosBox[n], SoulOfDarkSpiritCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			//BlessCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], BlessCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			//SoulCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], SoulCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
	}

	if (ChaosCount != 1 || (type == 0 && SoulOfDarkHorseCount != 1) || (type == 1 && SoulOfDarkSpiritCount != 1) || BlessCount != (5 - (type * 3)) || SoulCount != (5 - (type * 3)) || CreationCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PetMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	//lpObj->ChaosMoney = 5000000 - (4000000 * type);
	lpObj->ChaosMoney = gServerInfo.m_PetMixZen;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFE, 0, 0, (GET_ITEM(13, 4) + type), 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName((GET_ITEM(13, 4) + type)));
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);

		gLog.Output(LOG_CHAOS_MIX, "[PetMix][Success][%s][%s] - ([%s] Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName((GET_ITEM(13, 4) + type)), type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 1);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, gMessage.GlobalText(2896), lpObj->Name, gItemManager.GetItemName((GET_ITEM(13, 4) + type)));
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);

		gLog.Output(LOG_CHAOS_MIX, "[PetMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::SiegePotionMix(LPOBJ lpObj, int type) // OK
{
	int BlessCount = 0;
	int SoulCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			BlessCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			SoulCount++;
		}
	}

	if ((type == 0 && (BlessCount == 0 || BlessCount > 25)) || (type == 1 && (SoulCount == 0 || SoulCount > 25)))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = 100000 - (50000 * type);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(14, 7), type, ((BlessCount + SoulCount) * 10), 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

	gLog.Output(LOG_CHAOS_MIX, "[SiegePotionMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::LifeStoneMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int BlessCount = 0;
	int SoulCount = 0;
	int GuardianCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			//BlessCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], BlessCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			//SoulCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], SoulCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 31))
		{
			//GuardianCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], GuardianCount);
		}
	}

	if (ChaosCount != 1 || BlessCount != 5 || SoulCount != 5 || GuardianCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = 5000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 11), 1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

	gLog.Output(LOG_CHAOS_MIX, "[LifeStoneMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::SeniorMix(LPOBJ lpObj) // OK
{
	if (gCastleSiegeSync.CheckCastleOwnerMember(lpObj->Index) == 0 || lpObj->GuildStatus != 0x80)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	SYSTEMTIME SystemTime;

	GetSystemTime(&SystemTime);

	if (gServerInfo.m_CastleSiegeSeniorMixLimitType == -1)
	{
		if (this->m_SeniorMixLimitDay == SystemTime.wDay && this->m_SeniorMixLimitMonth == SystemTime.wMonth && this->m_SeniorMixLimitYear == SystemTime.wYear)
		{
			this->GCChaosMixSend(lpObj->Index, 0, 0);
			return;
		}
	}
	else if (gServerInfo.m_CastleSiegeSeniorMixLimitType != 0)
	{
		if ((this->m_SeniorMixAccumulated >= gServerInfo.m_CastleSiegeSeniorMixQuantityLimit) && this->m_SeniorMixLimitDay == SystemTime.wDay && this->m_SeniorMixLimitMonth == SystemTime.wMonth && this->m_SeniorMixLimitYear == SystemTime.wYear)
		{
			this->m_SeniorMixAccumulated = 0;
			this->GCChaosMixSend(lpObj->Index, 0, 0);
			return;
		}
	}

	int SoulPack10 = 0;
	int BlessPack10 = 0;
	int GuardianCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 30))
		{
			BlessPack10 += lpObj->ChaosBox[n].m_Level + 1;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 31))
		{
			SoulPack10 += lpObj->ChaosBox[n].m_Level + 1;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 31))
		{
			GuardianCount++;
		}
	}

	if (SoulPack10 != 3 || BlessPack10 != 3 || GuardianCount != 30)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = 1000000000;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	CItem item;

	if (gItemBagManager.GetItemBySpecialValue(ITEM_BAG_SENIOR_MIX, lpObj, &item) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	this->m_SeniorMixAccumulated++;

	if (gServerInfo.m_CastleSiegeSeniorMixLimitType > 0)
	{
		if (this->m_SeniorMixAccumulated >= gServerInfo.m_CastleSiegeSeniorMixQuantityLimit)
		{
			this->m_SeniorMixLimitDay = SystemTime.wDay;

			this->m_SeniorMixLimitMonth = SystemTime.wMonth;

			this->m_SeniorMixLimitYear = SystemTime.wYear;
		}
	}
	else
	{
		this->m_SeniorMixLimitDay = SystemTime.wDay;

		this->m_SeniorMixLimitMonth = SystemTime.wMonth;

		this->m_SeniorMixLimitYear = SystemTime.wYear;
	}

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, item.m_Index, (BYTE)item.m_Level, 0, item.m_Option1, item.m_Option2, item.m_Option3, -1, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption, item.m_SocketOptionBonus, 0);

	gLog.Output(LOG_CHAOS_MIX, "[SeniorMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::PieceOfHornMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int SplinterOfArmorCount = 0;
	int BlessOfGuardianCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 32))
		{
			SplinterOfArmorCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 33))
		{
			BlessOfGuardianCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
	}

	if (ChaosCount != 1 || SplinterOfArmorCount != 20 || BlessOfGuardianCount != 20)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PieceOfHornMixRate[lpObj->AccountLevel];

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 35), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PieceOfHornMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PieceOfHornMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::BrokenHornMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int ClawOfBeastCount = 0;
	int PieceOfHornCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 34))
		{
			ClawOfBeastCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 35))
		{
			PieceOfHornCount++;
		}
	}

	if (ChaosCount != 1 || ClawOfBeastCount != 10 || PieceOfHornCount != 5)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_BrokenHornMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 36), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[BrokenHornMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[BrokenHornMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::HornOfFenrirMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int BrokenHornCount = 0;
	int LifeCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 36))
		{
			BrokenHornCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 16))
		{
			LifeCount++;
		}
	}

	if (ChaosCount != 1 || BrokenHornCount != 1 || LifeCount != 3)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_HornOfFenrirMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 10000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 37), 0, 255, 1, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[HornOfFenrirMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[HornOfFenrirMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::HornOfFenrirUpgradeMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int HornOfFenrirCount = 0;
	int LifeCount = 0;
	int WeaponCount = 0;
	int WeaponMoney = 0;
	int ArmorCount = 0;
	int ArmorMoney = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 37))
		{
			HornOfFenrirCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 16))
		{
			LifeCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(0, 0) && lpObj->ChaosBox[n].m_Index < GET_ITEM(6, 0) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			WeaponCount++;
			WeaponMoney = lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(6, 0) && lpObj->ChaosBox[n].m_Index < GET_ITEM(12, 0) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ArmorCount++;
			ArmorMoney = lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount != 1 || HornOfFenrirCount != 1 || LifeCount != 5 || (WeaponCount == 0 && ArmorCount == 0) || (WeaponCount != 0 && ArmorCount != 0))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (WeaponMoney + ArmorMoney) / 10000;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 80) ? 80 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = 10000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		BYTE ItemNewOption = ((WeaponCount == 0) ? ((ArmorCount == 0) ? 0 : 2) : 1);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 37), 0, 255, 1, 0, 0, -1, ItemNewOption, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[HornOfFenrirUpgradeMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[HornOfFenrirUpgradeMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::ShieldPotionMix(LPOBJ lpObj, int type) // OK
{
	int LargeHealingPotionCount = 0;
	int SmallCompoundPotionCount = 0;
	int MediumCompoundPotionCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 3))
		{
			LargeHealingPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 38))
		{
			SmallCompoundPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 39))
		{
			MediumCompoundPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
	}

	if ((type == 0 && LargeHealingPotionCount != 3) || (type == 1 && SmallCompoundPotionCount != 3) || (type == 2 && MediumCompoundPotionCount != 3))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	switch (type)
	{
	case 0:
		lpObj->ChaosSuccessRate = gServerInfo.m_ShieldPotionMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_ShieldPotionMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_ShieldPotionMixRate3[lpObj->AccountLevel] + lpObj->VipRateMix;
		break;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = ((type == 0) ? 100000 : (500000 * type));

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, (GET_ITEM(14, 35) + type), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[ShieldPotionMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[ShieldPotionMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::JewelOfHarmonyItemPurityMix(LPOBJ lpObj) // OK
{
	int GemStoneCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 41))
		{
			GemStoneCount++;
		}
	}

	if (GemStoneCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_JewelOfHarmonyItemPurityMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(14, 42), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[JewelOfHarmonyItemPurityMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[JewelOfHarmonyItemPurityMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::JewelOfHarmonyItemSmeltMix(LPOBJ lpObj) // OK
{
	int ItemCount = 0;
	int ItemSlot = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (gJewelOfHarmonyType.CheckJewelOfHarmonyItemType(&lpObj->ChaosBox[n]) != 0 && lpObj->ChaosBox[n].IsSetItem() == 0 && lpObj->ChaosBox[n].IsJewelOfHarmonyItem() == 0)
		{
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (lpObj->ChaosBox[ItemSlot].IsExcItem() == 0)
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_JewelOfHarmonyItemSmeltMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_JewelOfHarmonyItemSmeltMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = ((lpObj->ChaosBox[ItemSlot].IsExcItem() == 0) ? GET_ITEM(14, 43) : GET_ITEM(14, 44));

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[JewelOfHarmonyItemSmeltMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[JewelOfHarmonyItemSmeltMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::JewelOfHarmonyItemRestoreMix(LPOBJ lpObj) // OK
{
	int ItemCount = 0;
	int ItemSlot = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].IsJewelOfHarmonyItem() != 0)
		{
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = gJewelOfHarmonyOption.GetJewelOfHarmonyItemRestoreMoney(&lpObj->ChaosBox[ItemSlot]);

	if (lpObj->ChaosMoney == -1)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	CItem item = lpObj->ChaosBox[ItemSlot];

	item.m_JewelOfHarmonyOption = JEWEL_OF_HARMONY_OPTION_NONE;

	this->ChaosBoxInit(lpObj);

	gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

	this->GCChaosMixSend(lpObj->Index, 1, &item);

	gLog.Output(LOG_CHAOS_MIX, "[JewelOfHarmonyItemRestoreMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::Item380Mix(LPOBJ lpObj) // OK
{
	int GuardianCount = 0;
	int HarmonyCount = 0;
	int ItemCount = 0;
	int ItemSlot = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 31))
		{
			GuardianCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 42))
		{
			HarmonyCount++;
		}
		else if (lpObj->ChaosBox[n].Is380Item() == 0 && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (GuardianCount != 1 || HarmonyCount != 1 || ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (lpObj->ChaosBox[ItemSlot].m_Level >= 7)
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_Item380MixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_Item380MixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 10000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		CItem item = lpObj->ChaosBox[ItemSlot];

		int previousLockStatus = lpObj->ChaosBox[ItemSlot].m_IsLockItem; // Lưu trạng thái Lock trước khi nâng cấp

		item.m_ItemOptionEx |= 0x80;

		if (ItemLock && !previousLockStatus)
		{
			item.m_IsLockItem = ItemLock;
		}
		else
		{
			item.m_IsLockItem = previousLockStatus;
		}

		this->ChaosBoxInit(lpObj);

		gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

		this->GCChaosMixSend(lpObj->Index, 1, &item);

		gLog.Output(LOG_CHAOS_MIX, "[Item380Mix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxItemKeep(lpObj, ItemSlot);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[Item380Mix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::IllusionTempleMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int ScrollCount = 0;
	int ScrollLevel = 0;
	int PotionCount = 0;
	int PotionLevel = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 49))
		{
			ScrollCount++;
			ScrollLevel = lpObj->ChaosBox[n].m_Level;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 50))
		{
			PotionCount++;
			PotionLevel = lpObj->ChaosBox[n].m_Level;
		}
	}

	if (ChaosCount != 1 || ScrollCount != 1 || PotionCount != 1 || ScrollLevel != PotionLevel)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (ScrollLevel > 6 || PotionLevel > 6)
	{
		this->GCChaosMixSend(lpObj->Index, 8, 0);
		return;
	}

	switch (ScrollLevel)
	{
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 3000000;
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 5000000;
		break;
	case 3:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate3[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 7000000;
		break;
	case 4:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate4[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 9000000;
		break;
	case 5:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate5[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 11000000;
		break;
	case 6:
		lpObj->ChaosSuccessRate = gServerInfo.m_IllusionTempleMixRate6[lpObj->AccountLevel] + lpObj->VipRateMix;
		lpObj->ChaosMoney = 13000000;
		break;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 51), ScrollLevel, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[IllusionTempleMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[IllusionTempleMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::FeatherOfCondorMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int CreationCount = 0;
	int SoulPack10 = 0;
	int WingCount = 0;
	int ItemCount = 0;
	int ItemMoney = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 31) && lpObj->ChaosBox[n].m_Level == 0)
		{
			SoulPack10++;
		}
		else if (((lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 3) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 6)) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 42) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 49) || lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 30)) && (lpObj->ChaosBox[n].m_Level >= 9 && lpObj->ChaosBox[n].m_Option3 >= 1))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			WingCount++;
		}
		else if (lpObj->ChaosBox[n].IsSetItem() != 0 && lpObj->ChaosBox[n].m_Level >= 7 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || SoulPack10 != 1 || WingCount != 1 || ItemCount == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 300000) + 1;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 60) ? 60 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = lpObj->ChaosSuccessRate * 200000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, GET_ITEM(13, 53), 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0, ItemLock);

		gLog.Output(LOG_CHAOS_MIX, "[FeatherOfCondorMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[FeatherOfCondorMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
}

void CChaosBox::Wing3Mix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int CreationCount = 0;
	int SoulPack10 = 0;
	int BlessPack10 = 0;
	int FlameCount = 0;
	int FeatherCount = 0;
	int ItemCount = 0;
	int ItemMoney = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 31) && lpObj->ChaosBox[n].m_Level == 0)
		{
			SoulPack10++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 30) && lpObj->ChaosBox[n].m_Level == 0)
		{
			BlessPack10++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 52))
		{
			FlameCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 53))
		{
			FeatherCount++;
		}
		else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 9 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || SoulPack10 != 1 || BlessPack10 != 1 || FlameCount != 1 || FeatherCount != 1 || ItemCount == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_Wing3MixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 3000000) + 1;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_Wing3MixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_Wing3MixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 40) ? 40 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = gServerInfo.m_Wing3Price;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE ItemOption2 = 0;
		BYTE ItemOption3 = 0;
		BYTE ItemNewOption = 0;

		CRandomManager RandomManager;

		RandomManager.AddElement(GET_ITEM(12, 36), 1);

		RandomManager.AddElement(GET_ITEM(12, 37), 1);

		RandomManager.AddElement(GET_ITEM(12, 38), 1);

		RandomManager.AddElement(GET_ITEM(12, 39), 1);

		for (int i = 0; i < gCustomWingMix.m_count; i++)
		{
			RandomManager.AddElement(GET_ITEM(gCustomWingMix.m_Data[i].m_Category, gCustomWingMix.m_Data[i].m_Index), 1);
		}

		if (gServerInfo.m_DisableWingMixDL != 1)
		{
			RandomManager.AddElement(GET_ITEM(12, 40), 1);
		}

		if (gServerInfo.m_DisableWingMixSU != 1)
		{
			RandomManager.AddElement(GET_ITEM(12, 43), 1);
		}

#if(GAMESERVER_UPDATE>=601)

		if (gServerInfo.m_DisableWingMixRF != 1)
		{
			RandomManager.AddElement(GET_ITEM(12, 50), 1);
		}

#endif

		RandomManager.GetRandomElement(&ItemIndex);

		gItemOptionRate.GetItemOption2(6, &ItemOption2);

		gItemOptionRate.GetItemOption3(6, &ItemOption3);

		gItemOptionRate.GetItemOption4(6, &ItemNewOption);

		gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, ItemOption2, ItemOption3, -1, (ItemNewOption + (16 * (GetLargeRand() % 3))), 0, 0, 0, 0, 0xFF, 0, ItemLock);

		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
		gLog.Output(LOG_CHAOS_MIX, "[Wing3Mix][Success][%s][%s] - (Item: %s, ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(ItemIndex), lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);

	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(1563), lpObj->Name);
		gLog.Output(LOG_CHAOS_MIX, "[Wing3Mix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
}

void CChaosBox::ChaosCardMix(LPOBJ lpObj, int type) // OK
{
	int ChaosCardCount = 0;
	int ChaosCardGoldCount = 0;
	int ChaosCardRareCount = 0;
	int ChaosCardMiniCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 54))
		{
			type = 1;
			ChaosCardCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 92))
		{
			type = 2;
			ChaosCardGoldCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 93))
		{
			type = 3;
			ChaosCardRareCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 95))
		{
			type = 4;
			ChaosCardMiniCount++;
		}
	}

	if (type == 0 || (type == 1 && ChaosCardCount != 1) || (type == 2 && ChaosCardGoldCount != 1) || (type == 3 && ChaosCardRareCount != 1) || (type == 4 && ChaosCardMiniCount != 1))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = gServerInfo.ChaosCard_Zen;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	CItem item;

	if (gItemBagManager.GetItemBySpecialValue((ITEM_BAG_CHAOS_CARD_MIX1 + (type - 1)), lpObj, &item) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, item.m_Index, (BYTE)item.m_Level, 0, item.m_Option1, item.m_Option2, item.m_Option3, -1, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption, item.m_SocketOptionBonus, 0);

	//THÔNG BÁO LÊN DISCORD
	char buff[256];
	wsprintf(buff, gMessage.GlobalText(2880), lpObj->Name, gItemManager.GetItemName(item.m_Index));
	GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);

	gLog.Output(LOG_CHAOS_MIX, "[ChaosCardMix][Success][%s][%s] Item [%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(item.m_Index), type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::CherryBlossomMix(LPOBJ lpObj, int type) // OK
{
	int WhiteCherryBlossomCount = 0;
	int RedCherryBlossomCount = 0;
	int GoldenCherryBlossomCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 88))
		{
			type = 1;
			WhiteCherryBlossomCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 89))
		{
			type = 2;
			RedCherryBlossomCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 90))
		{
			type = 3;
			GoldenCherryBlossomCount += (int)lpObj->ChaosBox[n].m_Durability;
		}
	}

	if (type == 0 || (type == 1 && WhiteCherryBlossomCount != 10) || (type == 2 && RedCherryBlossomCount != 30) || (type == 3 && GoldenCherryBlossomCount != 255))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	CItem item;

	if (gItemBagManager.GetItemBySpecialValue((ITEM_BAG_CHERRY_BLOSSOM_MIX1 + (type - 1)), lpObj, &item) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, item.m_Index, (BYTE)item.m_Level, 0, item.m_Option1, item.m_Option2, item.m_Option3, -1, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption, item.m_SocketOptionBonus, 0);

	gLog.Output(LOG_CHAOS_MIX, "[CherryBlossomMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void CChaosBox::SocketItemCreateSeedMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int CreationCount = 0;
	int HarmonyCount = 0;
	int ExcItemCount = 0;
	int SetItemCount = 0;
	int ItemMoney = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 42))
		{
			//HarmonyCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], HarmonyCount);
		}
		else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4 && ExcItemCount == 0)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ExcItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].IsSetItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4 && SetItemCount == 0)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			SetItemCount++;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || HarmonyCount != 1 || ExcItemCount != 1 || SetItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 2000000) + 80;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 90) ? 90 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		int SocketOptionType = 1 + (GetLargeRand() % MAX_SOCKET_ITEM_OPTION_TYPE);

		int SocketOptionIndex = gSocketItemOption.GetSocketItemRandomOption(SocketOptionType);

		int SocketOptionValue = gSocketItemOption.GetSocketItemSeedOption(SocketOptionIndex, SocketOptionType);

		if (SocketOptionIndex == -1 || SocketOptionValue == -1)
		{
			this->GCChaosMixSend(lpObj->Index, 0, 0);
			return;
		}

		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, (GET_ITEM(12, 60) + (SocketOptionType - 1)), SocketOptionValue, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0, ItemLock);

		gLog.Output(LOG_CHAOS_MIX, "[SocketItemCreateSeedMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SocketItemCreateSeedMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::SocketItemCreateSeedSphereMix(LPOBJ lpObj) // OK
{
	int ChaosCount = 0;
	int CreationCount = 0;
	int SeedCount = 0;
	int SeedType = 0;
	int SeedLevel = 0;
	int SphereCount = 0;
	int SphereType = 0;
	int ItemMoney = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 60) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 66))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			SeedCount++;
			SeedType = lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 60);
			SeedLevel = lpObj->ChaosBox[n].m_Level;
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 70) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 74))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			SphereCount++;
			SphereType = lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 70);
			ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || SeedCount != 1 || SphereCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = (ItemMoney / 200000) + 80;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	if (gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 90) ? 90 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, (GET_ITEM(12, 100) + (SphereType * 6) + SeedType), SeedLevel, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0, ItemLock);

		gLog.Output(LOG_CHAOS_MIX, "[SocketItemCreateSeedSphereMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, Lock %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ItemLock);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SocketItemCreateSeedSphereMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}

void CChaosBox::SocketItemMountSeedSphereMix(LPOBJ lpObj, BYTE info) // OK
{
	if (info >= MAX_SOCKET_ITEM_OPTION_TABLE)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	int ChaosCount = 0;
	int CreationCount = 0;
	int SeedSphereCount = 0;
	int SeedSphereType = 0;
	int SeedSphereLevel = 0;
	int SeedSphereOption = 0;
	int ItemCount = 0;
	int ItemSlot = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 100) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 129))
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			SeedSphereCount++;
			SeedSphereType = (lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 100)) % MAX_SOCKET_ITEM_OPTION_TYPE;
			SeedSphereLevel = (lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 100)) / MAX_SOCKET_ITEM_OPTION_TYPE;
			SeedSphereOption = lpObj->ChaosBox[n].m_Level;
		}
		else if (gSocketItemType.CheckSocketItemType(lpObj->ChaosBox[n].m_Index) != 0 && lpObj->ChaosBox[n].m_SocketOption[info] == SOCKET_ITEM_OPTION_EMPTY)
		{
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || SeedSphereCount != 1 || ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	//limite socket
	if (info >= gSocketItemType.GetSocketItemMaxSocket(lpObj->ChaosBox[ItemSlot].m_Index))
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	BYTE SocketOption = gSocketItemOption.GetSocketItemOption(&lpObj->ChaosBox[ItemSlot], (SeedSphereType + 1), SeedSphereOption, SeedSphereLevel);

	if (SocketOption == SOCKET_ITEM_OPTION_NONE)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	CItem item = lpObj->ChaosBox[ItemSlot];

	int previousLockStatus = lpObj->ChaosBox[ItemSlot].m_IsLockItem; // Lưu trạng thái Lock trước khi nâng cấp

	item.m_SocketOption[info] = SocketOption;

	item.m_SocketOptionBonus = gSocketItemOption.GetSocketItemBonusOption(&item);

	if (ItemLock && !previousLockStatus)
	{
		item.m_IsLockItem = ItemLock;
	}
	else
	{
		item.m_IsLockItem = previousLockStatus;
	}

	this->ChaosBoxInit(lpObj);

	gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

	this->GCChaosMixSend(lpObj->Index, 1, &item);

	gLog.Output(LOG_CHAOS_MIX, "[SocketItemMountSeedSphereMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
}

void GetItem(LPOBJ lpObj, CItem* lpItem, BYTE info)
{
	if (gServerInfo.m_RutNgocSocket[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = 0;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_RutNgocSocket[lpObj->AccountLevel];
	}

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		switch (lpItem->m_SocketOption[info])
		{
			// lửa cấp 1
		case 0:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 1:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 2:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 3:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 4:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 5:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 100), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 10:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 101), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 11:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 101), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 12:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 101), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 13:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 101), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 14:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 101), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;



		case 16:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 102), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 17:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 102), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 18:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 102), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 19:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 102), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 20:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 102), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 21:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 22:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 23:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 24:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 25:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 26:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 103), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 29:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 104), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 30:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 104), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 31:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 104), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 32:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 104), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 34:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 105), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 35:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 105), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 36:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 105), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 37:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 105), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

			// lửa cấp 2
		case 50:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 51:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 52:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 53:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 54:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 55:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 106), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 60:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 107), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 61:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 107), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 62:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 107), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 63:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 107), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 64:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 107), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

		case 66:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 108), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 67:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 108), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 68:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 108), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 69:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 108), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 70:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 108), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 71:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 72:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 73:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 74:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 75:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 76:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 109), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;




		case 79:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 110), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 80:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 110), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 81:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 110), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 82:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 110), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 84:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 111), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 85:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 111), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 86:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 111), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 87:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 111), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;



			// lửa cấp 3
		case 100:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 101:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 102:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 103:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 104:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 105:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 112), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 110:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 113), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 111:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 113), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 112:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 113), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 113:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 113), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 114:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 113), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

		case 116:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 114), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 117:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 114), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 118:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 114), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 119:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 114), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 120:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 114), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 121:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 122:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 123:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 124:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 125:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 126:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 115), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;




		case 129:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 116), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 130:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 116), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 131:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 116), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 132:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 116), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 134:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 117), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 135:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 117), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 136:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 117), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 137:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 117), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


			// lửa cấp 4
		case 150:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 151:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 152:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 153:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 154:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 155:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 118), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 160:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 119), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 161:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 119), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 162:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 119), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 163:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 119), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 164:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 119), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

		case 166:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 120), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 167:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 120), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 168:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 120), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 169:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 120), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 170:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 120), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 171:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 172:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 173:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 174:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 175:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 176:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 121), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;




		case 179:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 122), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 180:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 122), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 181:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 122), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 182:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 122), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 184:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 123), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 185:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 123), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 186:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 123), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 187:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 123), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;





			// lửa cấp 5
		case 200:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 201:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 202:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 203:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 204:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 205:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 124), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 210:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 125), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 211:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 125), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 212:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 125), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 213:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 125), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 214:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 125), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

		case 216:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 126), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 217:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 126), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 218:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 126), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 219:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 126), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 220:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 126), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 221:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 222:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 223:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 224:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 225:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 4, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 226:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 127), 5, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;




		case 229:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 128), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 230:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 128), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 231:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 128), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 232:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 128), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;


		case 234:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 129), 0, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 235:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 129), 1, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 236:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 129), 2, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;
		case 237:
			GDCreateItemSendLock(lpObj->Index, 235, lpObj->X, lpObj->Y, GET_ITEM(12, 129), 3, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, 0, 0, lpItem->m_IsLockItem);
			break;

		}

	}
	else
	{
		gLog.Output(LOG_CHAOS_MIX, "[RutNgocSocKet][ThatBai][%s][%s] - (ChaosSuccessRate: %d, Item: [%s])", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, gItemLevel.GetItemName(lpItem->m_Index, lpItem->m_Level));
	}
}

void CChaosBox::SocketItemUnMountSeedSphereMix(LPOBJ lpObj, BYTE info) // OK
{
	if (info >= MAX_SOCKET_ITEM_OPTION_TABLE)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	int ItemCount = 0;
	int ItemSlot = 0;
	int ItemLock = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_SocketOption[info] != SOCKET_ITEM_OPTION_NONE && lpObj->ChaosBox[n].m_SocketOption[info] != SOCKET_ITEM_OPTION_EMPTY)
		{
			ItemLock = lpObj->ChaosBox[n].m_IsLockItem;
			ItemCount++;
			ItemSlot = n;
		}
	}

	if (ItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	CItem item = lpObj->ChaosBox[ItemSlot];

	GetItem(lpObj, &item, info);

	item.m_SocketOption[info] = SOCKET_ITEM_OPTION_EMPTY;

	item.m_SocketOptionBonus = gSocketItemOption.GetSocketItemBonusOption(&item);

	this->ChaosBoxInit(lpObj);

	gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

	this->GCChaosMixSend(lpObj->Index, 1, &item);
}

void CChaosBox::ImperialGuardianMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=501)

	int DimensionalPart1Count = 0;
	int DimensionalPart2Count = 0;
	int DimensionalPart3Count = 0;
	int DimensionalPart4Count = 0;
	int DimensionalPart5Count = 0;
	int DimensionalPart6Count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 103))
		{
			DimensionalPart1Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 104))
		{
			DimensionalPart2Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 105))
		{
			DimensionalPart3Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 106))
		{
			DimensionalPart4Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 107))
		{
			DimensionalPart5Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 108))
		{
			DimensionalPart6Count++;
		}
	}

	if (DimensionalPart1Count != 1 && DimensionalPart2Count != 1 && DimensionalPart3Count != 1 && DimensionalPart4Count != 1 && DimensionalPart5Count != 1 && DimensionalPart6Count != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(14, 109), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

	gLog.Output(LOG_CHAOS_MIX, "[ImperialGuardianMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);

#endif
}

void CChaosBox::ChestMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=501)

	int GoldKeyCount = 0;
	int GoldChestCount = 0;
	int SilverKeyCount = 0;
	int SilverChestCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 112))
		{
			SilverKeyCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 113))
		{
			GoldKeyCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 121))
		{
			GoldChestCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 122))
		{
			SilverChestCount++;
		}
	}

	if ((GoldKeyCount != 1 && SilverKeyCount != 1) || (GoldKeyCount == 1 && GoldChestCount != 1) || (SilverKeyCount == 1 && SilverChestCount != 1))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, (GET_ITEM(14, 123) + SilverKeyCount), 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

	gLog.Output(LOG_CHAOS_MIX, "[ChestMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);

#endif
}

void CChaosBox::SummonScrollMix(LPOBJ lpObj, int type) // OK
{
#if(GAMESERVER_UPDATE>=801)

	int SummonScroll1Count = 0;
	int SummonScroll2Count = 0;
	int SummonScroll3Count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 210))
		{
			type = 1;
			SummonScroll1Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 211))
		{
			type = 2;
			SummonScroll2Count++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 212))
		{
			type = 3;
			SummonScroll3Count++;
		}
	}

	if (type == 0 || (type == 1 && SummonScroll1Count != 2) || (type == 2 && (SummonScroll1Count != 1 || SummonScroll2Count != 1)) || (type == 3 && (SummonScroll1Count != 1 || SummonScroll3Count != 1)))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	switch (type)
	{
	case 1:
		lpObj->ChaosSuccessRate = gServerInfo.m_SummonScrollMixRate1[lpObj->AccountLevel];
		lpObj->ChaosMoney = 100000;
		break;
	case 2:
		lpObj->ChaosSuccessRate = gServerInfo.m_SummonScrollMixRate2[lpObj->AccountLevel];
		lpObj->ChaosMoney = 200000;
		break;
	case 3:
		lpObj->ChaosSuccessRate = gServerInfo.m_SummonScrollMixRate3[lpObj->AccountLevel];
		lpObj->ChaosMoney = 300000;
		break;
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, (GET_ITEM(14, 210) + type), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SummonScrollMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SummonScrollMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::LuckyItemCreateMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=602)

	int LuckyTicketCount = 0;
	int LuckyTicketGroup = 0;
	int LuckyTicketSection = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 135))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 0;
			LuckyTicketSection = 8;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 136))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 0;
			LuckyTicketSection = 9;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 137))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 0;
			LuckyTicketSection = 7;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 138))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 0;
			LuckyTicketSection = 10;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 139))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 0;
			LuckyTicketSection = 11;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 140))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 1;
			LuckyTicketSection = 8;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 141))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 1;
			LuckyTicketSection = 9;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 142))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 1;
			LuckyTicketSection = 7;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 143))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 1;
			LuckyTicketSection = 10;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 144))
		{
			LuckyTicketCount++;
			LuckyTicketGroup = 1;
			LuckyTicketSection = 11;
		}
	}

	if (LuckyTicketCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	WORD ItemIndex = 0;
	BYTE ItemLevel = 0;
	BYTE ItemOption1 = 0;
	BYTE ItemOption2 = 0;
	BYTE ItemOption3 = 0;
	BYTE ItemNewOption = 0;
	BYTE ItemSetOption = 0;
	BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };

	if (gLuckyItem.GetLuckyItemIndex(lpObj, LuckyTicketSection, LuckyTicketGroup, &ItemIndex) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 0, 0);
		return;
	}

	gLuckyItem.GetLuckyItemOption0(ItemIndex, &ItemLevel);

	gLuckyItem.GetLuckyItemOption1(ItemIndex, &ItemOption1);

	gLuckyItem.GetLuckyItemOption2(ItemIndex, &ItemOption2);

	gLuckyItem.GetLuckyItemOption3(ItemIndex, &ItemOption3);

	gLuckyItem.GetLuckyItemOption4(ItemIndex, &ItemNewOption);

	gLuckyItem.GetLuckyItemOption5(ItemIndex, &ItemSetOption);

	gLuckyItem.GetLuckyItemOption6(ItemIndex, &ItemSocketOption[0]);

	gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

	gItemOptionRate.MakeSetOption(ItemIndex, ItemSetOption, &ItemSetOption);

	gItemOptionRate.MakeSocketOption(ItemIndex, ItemSocketOption[0], &ItemSocketOption[0]);

	GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, ItemLevel, 255, ItemOption1, ItemOption2, ItemOption3, -1, ItemNewOption, ItemSetOption, 0, 0, ItemSocketOption, 0xFF, 0);

	gLog.Output(LOG_CHAOS_MIX, "[LuckyItemCreateMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);

#endif
}

void CChaosBox::LuckyItemRefineMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=602)

	int LuckyItemCount = 0;
	int LuckyItemSlot = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].IsLuckyItem() != 0)
		{
			LuckyItemCount++;
			LuckyItemSlot = n;
		}
	}

	if (LuckyItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (lpObj->ChaosBox[LuckyItemSlot].m_Durability == 255)
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_LuckyItemRefineMixRate1[lpObj->AccountLevel] + lpObj->VipRateMix;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_LuckyItemRefineMixRate2[lpObj->AccountLevel] + lpObj->VipRateMix;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, GET_ITEM(14, 160), 0, 1, 0, 0, 0, -1, 0, 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[LuckyItemRefineMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[LuckyItemRefineMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::MonsterWingMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int ChaosCount = 0;
	int CreationCount = 0;
	int MaterialType = 0;
	int WingItemCount = 0;
	int WingItemMoney = 0;
	int WingItemType = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
		{
			//CreationCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 176))
		{
			MaterialType = 1;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 177))
		{
			MaterialType = 2;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 178))
		{
			MaterialType = 3;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 179))
		{
			MaterialType = 4;
		}
		else if ((lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 3) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 6)) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 42))
		{
			WingItemCount++;
			WingItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			WingItemType = 0;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 49) || lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 30))
		{
			WingItemCount++;
			WingItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			WingItemType = 1;
		}
	}

	if (ChaosCount != 1 || CreationCount != 1 || MaterialType == 0 || WingItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_MonsterWingMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = WingItemMoney / ((WingItemType == 0) ? 9000000 : 500000);
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_MonsterWingMixRate[lpObj->AccountLevel];
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_MonsterWingMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 60) ? 60 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = lpObj->ChaosSuccessRate * 100000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE ItemOption2 = 0;
		BYTE ItemOption3 = 0;
		BYTE ItemNewOption = 0;

		switch (MaterialType)
		{
		case 1:
			ItemIndex = GET_ITEM(12, 262);
			break;
		case 2:
			ItemIndex = GET_ITEM(12, 263);
			break;
		case 3:
			ItemIndex = GET_ITEM(12, 264);
			break;
		case 4:
			ItemIndex = GET_ITEM(12, 265);
			break;
		}

		gItemOptionRate.GetItemOption2(7, &ItemOption2);

		gItemOptionRate.GetItemOption3(7, &ItemOption3);

		gItemOptionRate.GetItemOption4(7, &ItemNewOption);

		gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, ItemOption2, ItemOption3, -1, (ItemNewOption + (16 * (GetLargeRand() % 2))), 0, 0, 0, 0, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[MonsterWingMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[MonsterWingMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::SocketWeaponMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int IceWalkerManeCount = 0;
	int MammothBundleOfFurCount = 0;
	int GiantIcicleCount = 0;
	int CoolutinPoisonCount = 0;
	int IronKnightHeartCount = 0;
	int DarkMammothHornCount = 0;
	int DarkGiantAxeCount = 0;
	int DarkCoolutinBloodCount = 0;
	int DarkIronKnightSwordCount = 0;
	int CombinationNoteType = 0;
	int SocketItemCount = 0;
	int SocketItemMoney = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 180))
		{
			IceWalkerManeCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 181))
		{
			MammothBundleOfFurCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 182))
		{
			GiantIcicleCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 183))
		{
			CoolutinPoisonCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 184))
		{
			IronKnightHeartCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 185))
		{
			DarkMammothHornCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 186))
		{
			DarkGiantAxeCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 187))
		{
			DarkCoolutinBloodCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 188))
		{
			DarkIronKnightSwordCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(14, 191) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(14, 202))
		{
			CombinationNoteType = lpObj->ChaosBox[n].m_Index - GET_ITEM(14, 190);
		}
		else if (gSocketItemType.CheckSocketItemType(lpObj->ChaosBox[n].m_Index) != 0 && lpObj->ChaosBox[n].m_Level >= 7 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			SocketItemCount++;
			SocketItemMoney += lpObj->ChaosBox[n].m_Value;
		}
	}

	if (CombinationNoteType == 0 || SocketItemCount == 0 || (CombinationNoteType == 1 && (IceWalkerManeCount != 2 || DarkIronKnightSwordCount != 1)) || (CombinationNoteType == 2 && (MammothBundleOfFurCount != 2 || DarkMammothHornCount != 1)) || (CombinationNoteType == 3 && (GiantIcicleCount != 2 || DarkIronKnightSwordCount != 1)) || (CombinationNoteType == 4 && (CoolutinPoisonCount != 2 || DarkMammothHornCount != 1)) || (CombinationNoteType == 5 && (GiantIcicleCount != 2 || DarkGiantAxeCount != 1)) || (CombinationNoteType == 6 && (IceWalkerManeCount != 2 || DarkMammothHornCount != 1)) || (CombinationNoteType == 7 && (IronKnightHeartCount != 2 || DarkCoolutinBloodCount != 1)) || (CombinationNoteType == 8 && (GiantIcicleCount != 2 || DarkMammothHornCount != 1)) || (CombinationNoteType == 9 && (IronKnightHeartCount != 2 || DarkGiantAxeCount != 1)) || (CombinationNoteType == 10 && (IronKnightHeartCount != 2 || DarkIronKnightSwordCount != 1)) || (CombinationNoteType == 11 && (MammothBundleOfFurCount != 2 || DarkCoolutinBloodCount != 1)) || (CombinationNoteType == 12 && (IronKnightHeartCount != 2 || DarkMammothHornCount != 1)))
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	if (gServerInfo.m_SocketWeaponMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = SocketItemMoney / 360000;
	}
	else
	{
		lpObj->ChaosSuccessRate = gServerInfo.m_SocketWeaponMixRate[lpObj->AccountLevel];
	}

	if (this->GetTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	if (gServerInfo.m_SocketWeaponMixRate[lpObj->AccountLevel] == -1)
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 40) ? 40 : lpObj->ChaosSuccessRate);
	}
	else
	{
		lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);
	}

	lpObj->ChaosMoney = 1000000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE ItemOption2 = 0;
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };

		switch (CombinationNoteType)
		{
		case 1:
			ItemIndex = GET_ITEM(0, 29);
			break;
		case 2:
			ItemIndex = GET_ITEM(0, 36);
			break;
		case 3:
			ItemIndex = GET_ITEM(0, 37);
			break;
		case 4:
			ItemIndex = GET_ITEM(3, 12);
			break;
		case 5:
			ItemIndex = GET_ITEM(2, 20);
			break;
		case 6:
			ItemIndex = GET_ITEM(4, 25);
			break;
		case 7:
			ItemIndex = GET_ITEM(4, 26);
			break;
		case 8:
			ItemIndex = GET_ITEM(5, 35);
			break;
		case 9:
			ItemIndex = GET_ITEM(5, 37);
			break;
		case 10:
			ItemIndex = GET_ITEM(0, 30);
			break;
		case 11:
			ItemIndex = GET_ITEM(2, 19);
			break;
		case 12:
			ItemIndex = GET_ITEM(5, 32);
			break;
		}

		gItemOptionRate.GetItemOption2(8, &ItemOption2);

		gItemOptionRate.GetItemOption6(((gItemManager.GetItemTwoHand(ItemIndex) == 0) ? 6 : 7), &ItemSocketOption[0]);

		gItemOptionRate.MakeSocketOption(ItemIndex, ItemSocketOption[0], &ItemSocketOption[0]);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 1, ItemOption2, 0, -1, 0, 0, 0, 0, ItemSocketOption, 0xFF, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SocketWeaponMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[SocketWeaponMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::PentagramMithrilMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int ChaosCount = 0;
	int MithrilFragmentBunchCount = 0;
	int MithrilFragmentBunchType = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 148))
		{
			MithrilFragmentBunchCount++;
			MithrilFragmentBunchType = lpObj->ChaosBox[n].m_SocketOptionBonus;
		}
	}

	if (ChaosCount != 1 || MithrilFragmentBunchCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	if (CHECK_RANGE((MithrilFragmentBunchType - 1), MAX_PENTAGRAM_ELEMENTAL_ATTRIBUTE) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 248, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PentagramMithrilMixRate[lpObj->AccountLevel];

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 100000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = GET_ITEM(12, 145);
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };
		BYTE SocketOptionBonus = MithrilFragmentBunchType;

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, SocketOption, SocketOptionBonus, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramMithrilMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 226, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramMithrilMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::PentagramElixirMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int ChaosCount = 0;
	int ElixirFragmentBunchCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
		{
			//ChaosCount++;
			this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 149))
		{
			ElixirFragmentBunchCount++;
		}
	}

	if (ChaosCount != 1 || ElixirFragmentBunchCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PentagramElixirMixRate[lpObj->AccountLevel];

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 100000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = GET_ITEM(12, 147);
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };
		BYTE SocketOptionBonus = 0xFF;

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, SocketOption, SocketOptionBonus, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramElixirMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 226, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramElixirMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::PentagramJewelMix(LPOBJ lpObj) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int BlessCount = 0;
	int MithrilCount = 0;
	int MithrilType = 0;
	int ElixirCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			BlessCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 145))
		{
			MithrilCount++;
			MithrilType = lpObj->ChaosBox[n].m_SocketOptionBonus;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 147))
		{
			ElixirCount++;
		}
	}

	if (BlessCount != 1 || MithrilCount != 1 || ElixirCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	if (CHECK_RANGE((MithrilType - 1), MAX_PENTAGRAM_ELEMENTAL_ATTRIBUTE) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 251, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PentagramJewelMixRate[lpObj->AccountLevel];

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 100000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };
		BYTE SocketOptionBonus = MithrilType | 16;

		CRandomManager RandomManager;

		RandomManager.AddElement(GET_ITEM(12, 221), 4000);

		RandomManager.AddElement(GET_ITEM(12, 231), 3000);

		RandomManager.AddElement(GET_ITEM(12, 241), 1500);

		RandomManager.AddElement(GET_ITEM(12, 251), 1000);

		RandomManager.AddElement(GET_ITEM(12, 261), 500);

		RandomManager.GetRandomElement(&ItemIndex);

		if (gPentagramSystem.GetPentagramRandomJewelOption(ItemIndex, 1, &SocketOption[0]) == 0)
		{
			this->GCChaosMixSend(lpObj->Index, 248, 0);
			return;
		}

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, SocketOption, SocketOptionBonus, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 226, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::PentagramDecompositeMix(LPOBJ lpObj, int type) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int HarmonyCount = 0;
	int PentagramItemType = 0;
	int PentagramItemSlot = 0;
	int PentagramDecompositeType = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 42))
		{
			HarmonyCount++;
		}
		if (lpObj->ChaosBox[n].IsPentagramItem() != 0)
		{
			PentagramItemType = lpObj->ChaosBox[n].m_SocketOptionBonus % 16;
			PentagramItemSlot = n;
			PentagramDecompositeType = lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 199);
		}
	}

	if (HarmonyCount != 1 || PentagramDecompositeType == 0 || (PentagramDecompositeType != (type + 1)))
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	if (CHECK_RANGE((PentagramItemType - 1), MAX_PENTAGRAM_ELEMENTAL_ATTRIBUTE) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 251, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gServerInfo.m_PentagramDecompositeMixRate[lpObj->AccountLevel];

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = 100000;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	gPentagramSystem.DelAllPentagramJewelInfo(lpObj, &lpObj->ChaosBox[PentagramItemSlot], 0);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		WORD ItemIndex = 0;
		BYTE SocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };
		BYTE SocketOptionBonus = 0xFF;

		CRandomManager RandomManager;

		RandomManager.AddElement(GET_ITEM(12, 144), 5000);

		RandomManager.AddElement(GET_ITEM(12, 145), 1500);

		RandomManager.AddElement(GET_ITEM(12, 146), 2500);

		RandomManager.AddElement(GET_ITEM(12, 147), 500);

		RandomManager.AddElement(GET_ITEM(12, 150), 500);

		RandomManager.GetRandomElement(&ItemIndex);

		SocketOptionBonus = ((ItemIndex == GET_ITEM(12, 144)) ? PentagramItemType : SocketOptionBonus);

		SocketOptionBonus = ((ItemIndex == GET_ITEM(12, 145)) ? PentagramItemType : SocketOptionBonus);

		GDCreateItemSend(lpObj->Index, 0xFF, 0, 0, ItemIndex, 0, 0, 0, 0, 0, -1, 0, 0, 0, 0, SocketOption, SocketOptionBonus, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramDecompositeMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 226, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramDecompositeMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::PentagramJewelUpgradeLevelMix(LPOBJ lpObj, BYTE info) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int BlessCount = 0;
	int JewelCombinationFrameCount = 0;
	int PentagramJewelCount = 0;
	int PentagramJewelSlot = 0;
	int ElementalChaosAmulet = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			BlessCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 150))
		{
			JewelCombinationFrameCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 190))
		{
			ElementalChaosAmulet++;
		}
		else if (lpObj->ChaosBox[n].IsPentagramJewel() != 0)
		{
			PentagramJewelCount++;
			PentagramJewelSlot = n;
		}
	}

	if (BlessCount != 1 || JewelCombinationFrameCount != 1 || PentagramJewelCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	if (CHECK_RANGE(((lpObj->ChaosBox[PentagramJewelSlot].m_SocketOptionBonus / 16) - 1), MAX_PENTAGRAM_JEWEL_RANK) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 252, 0);
		return;
	}

	if (CHECK_RANGE(lpObj->ChaosBox[PentagramJewelSlot].m_Level, (MAX_PENTAGRAM_JEWEL_LEVEL - 1)) == 0 || lpObj->ChaosBox[PentagramJewelSlot].m_Level != (info - 1))
	{
		this->GCChaosMixSend(lpObj->Index, 252, 0);
		return;
	}

	PENTAGRAM_JEWEL_UPGRADE_LEVEL_INFO PentagramJewelUpgradeLevelInfo;

	if (gPentagramSystem.GetPentagramJewelUpgradeLevelInfo((info - 1), &PentagramJewelUpgradeLevelInfo) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 248, 0);
		return;
	}

	lpObj->ChaosSuccessRate = PentagramJewelUpgradeLevelInfo.MixRate[((lpObj->ChaosBox[PentagramJewelSlot].m_SocketOptionBonus / 16) - 1)] / 100;

	if (this->GetElementalTalismanOfLuckRate(lpObj, &lpObj->ChaosSuccessRate) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 240, 0);
		return;
	}

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = PentagramJewelUpgradeLevelInfo.MixMoney;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		CItem item = lpObj->ChaosBox[PentagramJewelSlot];

		item.m_Level++;

		item.m_SocketOption[((item.m_SocketOptionBonus / 16) - 1)] += 16;

		this->ChaosBoxInit(lpObj);

		gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

		this->GCChaosMixSend(lpObj->Index, 1, &item);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelUpgradeLevelMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		if (ElementalChaosAmulet == 0)
		{
			this->ChaosBoxInit(lpObj);

			this->GCChaosBoxSend(lpObj, 0);

			this->GCChaosMixSend(lpObj->Index, 225, 0);

			gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelUpgradeLevelMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ElementalChaosAmulet);
		}
		else
		{
			this->ChaosBoxItemDown(lpObj, PentagramJewelSlot);

			this->GCChaosBoxSend(lpObj, 0);

			this->GCChaosMixSend(lpObj->Index, 225, 0);

			gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelUpgradeLevelMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d, ChaosAmulet: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, ElementalChaosAmulet);
		}
	}

#endif
}

void CChaosBox::PentagramJewelUpgradeRankMix(LPOBJ lpObj, BYTE info) // OK
{
#if(GAMESERVER_UPDATE>=701)

	int BlessCount = 0;
	int SoulCount = 0;
	int SpiritPowderCount = 0;
	int PentagramJewelCount = 0;
	int PentagramJewelSlot = 0;
	int SetItemCount = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
		{
			BlessCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
		{
			SoulCount++;
		}
		else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 151))
		{
			SpiritPowderCount++;
		}
		else if (lpObj->ChaosBox[n].IsPentagramJewel() != 0 && lpObj->ChaosBox[n].m_Level >= 7)
		{
			PentagramJewelCount++;
			PentagramJewelSlot = n;
		}
		else if (lpObj->ChaosBox[n].IsSetItem() != 0 && lpObj->ChaosBox[n].m_Level >= 7 && lpObj->ChaosBox[n].m_Option3 >= 1)
		{
			SetItemCount++;
		}
	}

	if (BlessCount != (info - 1) || SoulCount != (info - 1) || SpiritPowderCount != (info - 1) || PentagramJewelCount != 1 || SetItemCount != 1)
	{
		this->GCChaosMixSend(lpObj->Index, 250, 0);
		return;
	}

	if (CHECK_RANGE(((lpObj->ChaosBox[PentagramJewelSlot].m_SocketOptionBonus / 16) - 1), (MAX_PENTAGRAM_JEWEL_RANK - 1)) == 0 || (lpObj->ChaosBox[PentagramJewelSlot].m_SocketOptionBonus / 16) != (info - 1))
	{
		this->GCChaosMixSend(lpObj->Index, 252, 0);
		return;
	}

	PENTAGRAM_JEWEL_UPGRADE_RANK_INFO PentagramJewelUpgradeRankInfo;

	if (gPentagramSystem.GetPentagramJewelUpgradeRankInfo((info - 1), &PentagramJewelUpgradeRankInfo) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 248, 0);
		return;
	}

	lpObj->ChaosSuccessRate = PentagramJewelUpgradeRankInfo.MixRate / 100;

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = PentagramJewelUpgradeRankInfo.MixMoney;

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 249, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		CItem item = lpObj->ChaosBox[PentagramJewelSlot];

		item.m_Level = 0;

		item.m_SocketOptionBonus += 16;

		if (gPentagramSystem.GetPentagramRandomJewelOption(item.m_Index, (item.m_SocketOptionBonus / 16), &item.m_SocketOption[((item.m_SocketOptionBonus / 16) - 1)]) == 0)
		{
			this->GCChaosMixSend(lpObj->Index, 248, 0);
			return;
		}

		this->ChaosBoxInit(lpObj);

		gItemManager.ChaosBoxAddItem(lpObj->Index, item, 0);

		this->GCChaosMixSend(lpObj->Index, 1, &item);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelUpgradeRankMix][Success][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 225, 0);

		gLog.Output(LOG_CHAOS_MIX, "[PentagramJewelUpgradeRankMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}

#endif
}

void CChaosBox::CGChaosMixRecv(PMSG_CHAOS_MIX_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->ChaosLock != 0)
	{
		return;
	}

	if (lpObj->PShopOpen != 0)
	{
		return;
	}

	lpObj->ChaosLock = 1;

	lpObj->ChaosMoney = 0;

	lpObj->ChaosSuccessRate = 0;

	lpObj->IsChaosMixCompleted = 1;

#if (IGMU_CUSTOMMIXINFO)
	if (lpObj->CustomIndexMix == lpMsg->type && lpMsg->subtype == 0)
	{
		this->CustomItemMixPlugin(lpObj, lpMsg->type);
		return;
	}
#endif
#if XT_CUSTOMMIXINFO
	if (gChaosBoxManager.StartMix(lpObj, lpMsg->type) == true)
	{
		return;
}
#endif
	switch (lpMsg->type)
	{
	case CHAOS_MIX_CHAOS_ITEM:
		this->ChaosItemMix(lpObj);
		break;
	case CHAOS_MIX_DEVIL_SQUARE:
		this->DevilSquareMix(lpObj);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL1:
		this->PlusItemLevelMix(lpObj, 0);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL2:
		this->PlusItemLevelMix(lpObj, 1);
		break;
	case CHAOS_MIX_DINORANT:
		this->DinorantMix(lpObj);
		break;
	case CHAOS_MIX_FRUIT:
		this->FruitMix(lpObj);
		break;
	case CHAOS_MIX_WING1:
		this->Wing2Mix(lpObj, 0);
		break;
	case CHAOS_MIX_BLOOD_CASTLE:
		this->BloodCastleMix(lpObj);
		break;
	case CHAOS_MIX_WING2:
		this->Wing1Mix(lpObj);
		break;
	case CHAOS_MIX_PET1:
		this->PetMix(lpObj, 0);
		break;
	case CHAOS_MIX_PET2:
		this->PetMix(lpObj, 1);
		break;
	case CHAOS_MIX_SIEGE_POTION1:
		this->SiegePotionMix(lpObj, 0);
		break;
	case CHAOS_MIX_SIEGE_POTION2:
		this->SiegePotionMix(lpObj, 1);
		break;
	case CHAOS_MIX_LIFE_STONE:
		this->LifeStoneMix(lpObj);
		break;
	case CHAOS_MIX_SENIOR:
		this->SeniorMix(lpObj);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL3:
		this->PlusItemLevelMix(lpObj, 2);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL4:
		this->PlusItemLevelMix(lpObj, 3);
		break;
	case CHAOS_MIX_WING3:
		this->Wing2Mix(lpObj, 1);
		break;
	case CHAOS_MIX_PIECE_OF_HORN:
		this->PieceOfHornMix(lpObj);
		break;
	case CHAOS_MIX_BROKEN_HORN:
		this->BrokenHornMix(lpObj);
		break;
	case CHAOS_MIX_HORN_OF_FENRIR:
		this->HornOfFenrirMix(lpObj);
		break;
	case CHAOS_MIX_HORN_OF_FENRIR_UPGRADE:
		this->HornOfFenrirUpgradeMix(lpObj);
		break;
	case CHAOS_MIX_SHIELD_POTION1:
		this->ShieldPotionMix(lpObj, 0);
		break;
	case CHAOS_MIX_SHIELD_POTION2:
		this->ShieldPotionMix(lpObj, 1);
		break;
	case CHAOS_MIX_SHIELD_POTION3:
		this->ShieldPotionMix(lpObj, 2);
		break;
	case CHAOS_MIX_JEWEL_OF_HARMONY_ITEM_PURITY:
		this->JewelOfHarmonyItemPurityMix(lpObj);
		break;
	case CHAOS_MIX_JEWEL_OF_HARMONY_ITEM_SMELT:
		this->JewelOfHarmonyItemSmeltMix(lpObj);
		break;
	case CHAOS_MIX_JEWEL_OF_HARMONY_ITEM_RESTORE:
		this->JewelOfHarmonyItemRestoreMix(lpObj);
		break;
	case CHAOS_MIX_ITEM_380:
		this->Item380Mix(lpObj);
		break;
	case CHAOS_MIX_ILLUSION_TEMPLE:
		this->IllusionTempleMix(lpObj);
		break;
	case CHAOS_MIX_FEATHER_OF_CONDOR:
		this->FeatherOfCondorMix(lpObj);
		break;
	case CHAOS_MIX_WING4:
		this->Wing3Mix(lpObj);
		break;
	case CHAOS_MIX_CHAOS_CARD:
		this->ChaosCardMix(lpObj, 0);
		break;
	case CHAOS_MIX_CHERRY_BLOSSOM:
		this->CherryBlossomMix(lpObj, 0);
		break;
	case CHAOS_MIX_SOCKET_ITEM_CREATE_SEED:
		this->SocketItemCreateSeedMix(lpObj);
		break;
	case CHAOS_MIX_SOCKET_ITEM_CREATE_SEED_SPHERE:
		this->SocketItemCreateSeedSphereMix(lpObj);
		break;
	case CHAOS_MIX_SOCKET_ITEM_MOUNT_SEED_SPHERE:
		this->SocketItemMountSeedSphereMix(lpObj, lpMsg->subtype);
		break;
	case CHAOS_MIX_SOCKET_ITEM_UN_MOUNT_SEED_SPHERE:
		this->SocketItemUnMountSeedSphereMix(lpObj, lpMsg->subtype);
		break;
	case CHAOS_MIX_IMPERIAL_GUARDIAN:
		this->ImperialGuardianMix(lpObj);
		break;
	case CHAOS_MIX_CHEST:
		this->ChestMix(lpObj);
		break;
	case CHAOS_MIX_SUMMON_SCROLL:
		this->SummonScrollMix(lpObj, 0);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL5:
		this->PlusItemLevelMix(lpObj, 4);
		break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL6:
		this->PlusItemLevelMix(lpObj, 5);
		break;
	case CHAOS_MIX_LUCKY_ITEM_CREATE:
		this->LuckyItemCreateMix(lpObj);
		break;
	case CHAOS_MIX_LUCKY_ITEM_REFINE:
		this->LuckyItemRefineMix(lpObj);
		break;
	case CHAOS_MIX_MONSTER_WING:
		this->MonsterWingMix(lpObj);
		break;
	case CHAOS_MIX_SOCKET_WEAPON:
		this->SocketWeaponMix(lpObj);
		break;
	default:
#if(IGMU_CUSTOMMIXV1)
		gIGMU_CustomMix.CustomItemMix(lpObj, lpMsg->type);
#endif
		break;
	}
}

void CChaosBox::CGChaosMixCloseRecv(int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_CHAOS_BOX)
	{
		return;
	}

	// Anti-dupe: khong cho dong ChaosBox khi dang xu ly mix (ChaosLock=1).
	if (lpObj->ChaosLock != 0 && lpObj->IsChaosMixCompleted == 0 && lpObj->IsCastleNPCUpgradeCompleted == 0)
	{
		LogAdd(LOG_RED, "[ChaosMix][BLOCK] CloseChaosBox while mixing aIndex=%d Name=%s", aIndex, lpObj->Name);
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2919));
		return;
	}


	lpObj->Interface.use = 0;
	lpObj->Interface.type = INTERFACE_NONE;
	lpObj->Interface.state = 0;

	this->ChaosBoxInit(lpObj);

	gObjInventoryCommit(aIndex);

	lpObj->ChaosLock = 0;

	lpObj->Transaction = 0;

	lpObj->IsChaosMixCompleted = 0;

	lpObj->IsCastleNPCUpgradeCompleted = 0;

	PBMSG_HEAD pMsg;

	pMsg.set(0x87, sizeof(pMsg));

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.size);
}

void CChaosBox::GCChaosBoxSend(LPOBJ lpObj, BYTE type) // OK
{
	if ((type == 0 && (lpObj->Interface.type != INTERFACE_CHAOS_BOX || lpObj->Interface.state == 1)) || (type != 0 && (lpObj->Interface.type != INTERFACE_TRAINER || lpObj->Interface.state == 1)))
	{
		return;
	}

	BYTE send[2048];

	PMSG_SHOP_ITEM_LIST_SEND pMsg;

	pMsg.header.set(0x31, 0);

	int size = sizeof(pMsg);

	pMsg.type = ((type == 0) ? 3 : 5);

	pMsg.count = 0;

	PMSG_SHOP_ITEM_LIST info;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() == 0)
		{
			continue;
		}

		info.slot = n;

		gItemManager.ItemByteConvert(info.ItemInfo, lpObj->ChaosBox[n]);

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);

		pMsg.count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(lpObj->Index, send, size);
}

void CChaosBox::GCChaosMixSend(int aIndex, BYTE result, CItem* lpItem) // OK
{
	PMSG_CHAOS_MIX_SEND pMsg;

	pMsg.header.set(0x86, sizeof(pMsg));

	pMsg.result = result;

	if (lpItem == 0)
	{
		memset(pMsg.ItemInfo, 0xFF, sizeof(pMsg.ItemInfo));
	}
	else
	{
		gItemManager.ItemByteConvert(pMsg.ItemInfo, (*lpItem));
	}

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	gObj[aIndex].ChaosLock = 0;
}

void CChaosBox::CustomMix(LPOBJ lpObj, int type) // OK
{
	if (gCustomMix.CheckItem(lpObj, type) == 0)
	{
		this->GCChaosMixSend(lpObj->Index, 7, 0);
		return;
	}

	lpObj->ChaosSuccessRate = gCustomMix.GetCustomMixSuccessRate(type, lpObj->AccountLevel);

	lpObj->ChaosSuccessRate = ((lpObj->ChaosSuccessRate > 100) ? 100 : lpObj->ChaosSuccessRate);

	lpObj->ChaosMoney = gCustomMix.GetCustomMixMoney(type);

	int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;

	lpObj->ChaosMoney += TaxMoney;

	if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
	{
		this->GCChaosMixSend(lpObj->Index, 2, 0);
		return;
	}

	lpObj->Money -= lpObj->ChaosMoney;

	GCMoneySend(lpObj->Index, lpObj->Money);

	gCastleSiegeSync.AddTributeMoney(TaxMoney);

	if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
	{
		CItem item;

		if (gItemBagManager.GetItemBySpecialValue(gCustomMix.GetCustomMixReward(type), lpObj, &item) == 0)
		{
			this->GCChaosMixSend(lpObj->Index, 0, 0);
			return;
		}

		GDCreateItemSendLock(lpObj->Index, 0xFF, 0, 0, item.m_Index, (BYTE)item.m_Level, 0, item.m_Option1, item.m_Option2, item.m_Option3, -1, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption, item.m_SocketOptionBonus, 0, item.m_IsLockItem);

		//THÔNG BÁO LÊN DISCORD
		char buff[256];
		wsprintf(buff, gMessage.GlobalText(2880), lpObj->Name, gItemManager.GetItemName(item.m_Index));
		GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);

		gLog.Output(LOG_CHAOS_MIX,
			"[CustomMix][Success][%s][%s] Mix thành công [%s] - (Level: %d, Skill: %d, Luck: %d, Option: %d, Excellent: %d, Set: %d, "
			"Harmony: %d, Socket: [%d, %d, %d, %d, %d - Bonus %d], Lock: %d, Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)",
			lpObj->Account, lpObj->Name, gItemManager.GetItemName(item.m_Index),
			(BYTE)item.m_Level, item.m_Option1, item.m_Option2, item.m_Option3, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, 
			item.m_SocketOption[0], item.m_SocketOption[1], item.m_SocketOption[2], item.m_SocketOption[3], item.m_SocketOption[4], item.m_SocketOptionBonus,
			item.m_IsLockItem, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);

		//gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Success][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
	else
	{
		this->ChaosBoxInit(lpObj);

		this->GCChaosBoxSend(lpObj, 0);

		this->GCChaosMixSend(lpObj->Index, 0, 0);

		gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Failure][%s][%s] - (Type: %d, ChaosSuccessRate: %d, ChaosMoney: %d)", lpObj->Account, lpObj->Name, type, lpObj->ChaosSuccessRate, lpObj->ChaosMoney);
	}
}
#if (REALRATE)

void CChaosBox::CGChaosMixRateRecv(PMSG_CHAOS_MIX_RATE_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_CHAOS_BOX)
	{
		return;
	}

	PMSG_CHAOS_MIX_RATE_SEND pMsg;

	pMsg.header.set(0x88, sizeof(pMsg));

	pMsg.rate = 0;

	pMsg.money = 0;

	pMsg.tax = 0;

	switch (lpMsg->type)
	{
	case CHAOS_MIX_CHAOS_ITEM:
	{
		int ChaosCount = 0;
		int ItemCount = 0;
		int ItemMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
				lpObj->ChaosBox[n].OldValue();
				ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13) || lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
			{
				lpObj->ChaosBox[n].OldValue();
				ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount == 0 || ItemCount == 0)
		{
			return;
		}

		if (gServerInfo.m_ChaosItemMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 20000);
		}
		else
		{
			pMsg.rate = gServerInfo.m_ChaosItemMixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.rate = ((pMsg.rate > 100) ? 100 : pMsg.rate);

		pMsg.money = pMsg.rate *  gServerInfo.m_ChaosItemZen;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_DEVIL_SQUARE:
	{
		int ChaosCount = 0;
		int EyeCount = 0;
		int EyeLevel = 0;
		int KeyCount = 0;
		int KeyLevel = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 17))
			{
				EyeCount++;
				EyeLevel = lpObj->ChaosBox[n].m_Level;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 18))
			{
				KeyCount++;
				KeyLevel = lpObj->ChaosBox[n].m_Level;
			}
		}

		if (ChaosCount != 1 || EyeCount != 1 || KeyCount != 1 || EyeLevel != KeyLevel)
		{
			return;
		}

		if (EyeLevel > 7 || KeyLevel > 7)
		{
			return;
		}

		switch (EyeLevel)
		{
		case 1:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate1[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen1[lpObj->AccountLevel];
			break;
		case 2:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate2[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen2[lpObj->AccountLevel];
			break;
		case 3:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate3[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen3[lpObj->AccountLevel];
			break;
		case 4:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate4[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen4[lpObj->AccountLevel];
			break;
		case 5:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate5[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen5[lpObj->AccountLevel];
			break;
		case 6:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate6[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen6[lpObj->AccountLevel];
			break;
		case 7:
			pMsg.rate = gServerInfo.m_DevilSquareMixRate7[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_DevilSquareMixZen7[lpObj->AccountLevel];
			break;
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		//pMsg.rate += gCrywolfSync.GetPlusChaosRate();

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_PLUS_ITEM_LEVEL1:
	case CHAOS_MIX_PLUS_ITEM_LEVEL2:
	case CHAOS_MIX_PLUS_ITEM_LEVEL3:
	case CHAOS_MIX_PLUS_ITEM_LEVEL4:
#if(GAMESERVER_UPDATE>=602)
	case CHAOS_MIX_PLUS_ITEM_LEVEL5:
	case CHAOS_MIX_PLUS_ITEM_LEVEL6:
#endif
	{
		int ChaosCount = 0;
		int BlessCount = 0;
		int SoulCount = 0;
		int ItemCount = 0;
		int ItemSlot = 0;
		int ChaosAmulet = 0;
		int ElementalChaosAmulet = 0;
		int type = 0;

		switch (lpMsg->type)
		{
		case CHAOS_MIX_PLUS_ITEM_LEVEL1:
			type = 0;
			break;
		case CHAOS_MIX_PLUS_ITEM_LEVEL2:
			type = 1;
			break;
		case CHAOS_MIX_PLUS_ITEM_LEVEL3:
			type = 2;
			break;
		case CHAOS_MIX_PLUS_ITEM_LEVEL4:
			type = 3;
			break;
		case CHAOS_MIX_PLUS_ITEM_LEVEL5:
			type = 4;
			break;
		case CHAOS_MIX_PLUS_ITEM_LEVEL6:
			type = 5;
			break;
		}

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				//ChaosCount++;
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
			{
				//BlessCount++;
				this->GetCountIncrease(&lpObj->ChaosBox[n], BlessCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
			{
				//SoulCount++;
				this->GetCountIncrease(&lpObj->ChaosBox[n], SoulCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 96))
			{
				ChaosAmulet++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 190))
			{
				ElementalChaosAmulet++;
			}
			else if (lpObj->ChaosBox[n].m_Level == (9 + type))
			{
				ItemCount++;
				ItemSlot = n;
			}
		}

		if (ChaosCount != 1 || SoulCount < (type + 1) || BlessCount < (type + 1) || ItemCount != 1)
		{
			return;
		}

		switch (type)
		{
		case 0:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate1[lpObj->AccountLevel];
			break;
		case 1:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate2[lpObj->AccountLevel];

			break;
		case 2:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate3[lpObj->AccountLevel];

			break;
		case 3:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate4[lpObj->AccountLevel];

			break;
		case 4:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate5[lpObj->AccountLevel];

			break;
		case 5:
			pMsg.rate = gServerInfo.m_PlusItemLevelMixRate6[lpObj->AccountLevel];

			break;
		}

		if (lpObj->ChaosBox[ItemSlot].m_Option2 != 0)
		{
			pMsg.rate += gServerInfo.m_AddLuckSuccessRate2[lpObj->AccountLevel];
		}

		if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() == 0 && this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		if (lpObj->ChaosBox[ItemSlot].IsPentagramItem() != 0 && this->GetElementalTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = gServerInfo.m_LevelItemMixZen * (type + 1);

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_DINORANT:
	{
		int ChaosCount = 0;
		int UniriaCount = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 2) && lpObj->ChaosBox[n].m_Durability == 255)
			{
				UniriaCount++;
			}
		}

		if (ChaosCount != 1 || UniriaCount != 10)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_DinorantMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = 500000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_FRUIT:
	{
		int ChaosCount = 0;
		int CreationCount = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				//ChaosCount++;
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				//CreationCount++;
				this->GetCountIncrease(&lpObj->ChaosBox[n], CreationCount);
			}
		}

		if (ChaosCount != 1 || CreationCount != 1)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_FruitMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = 3000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_WING1:
	case CHAOS_MIX_WING3:
	{
		int ChaosCount = 0;
		int FeatherCount = 0;
		int SleeveCount = 0;
		int WingItemCount = 0;
		int WingItemMoney = 0;
		int ItemCount = 0;
		int ItemMoney = 0;
		int TalismanOfWingType = 0;
		int type = 0;

		switch (lpMsg->type)
		{
		case CHAOS_MIX_WING1:
			type = 0;
			break;
		case CHAOS_MIX_WING3:
			type = 1;
			break;
		}

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 14) && lpObj->ChaosBox[n].m_Level == 0)
			{
				FeatherCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 14) && lpObj->ChaosBox[n].m_Level == 1)
			{
				SleeveCount++;
			}
			else if ((lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 0) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 2)) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 41))
			{
				WingItemCount++;
				WingItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4)
			{
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 88) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(13, 92))
			{
				TalismanOfWingType = lpObj->ChaosBox[n].m_Index - GET_ITEM(13, 87);
			}
		}

		if (ChaosCount != 1 || (type == 0 && FeatherCount != 1) || (type == 1 && SleeveCount != 1) || WingItemCount != 1)
		{
			return;
		}

		if (gServerInfo.m_Wing2MixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (WingItemMoney / 4000000) + (ItemMoney / 40000);
		}
		else
		{
			pMsg.rate = gServerInfo.m_Wing2MixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_Wing2MixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 90) ? 90 : pMsg.rate);
		}

		pMsg.money = gServerInfo.m_Wing2Price;


		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_BLOOD_CASTLE:
	{
		int ChaosCount = 0;
		int ScrollCount = 0;
		int ScrollLevel = 0;
		int BoneCount = 0;
		int BoneLevel = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 16))
			{
				ScrollCount++;
				ScrollLevel = lpObj->ChaosBox[n].m_Level;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 17))
			{
				BoneCount++;
				BoneLevel = lpObj->ChaosBox[n].m_Level;
			}
		}

		if (ChaosCount != 1 || ScrollCount != 1 || BoneCount != 1 || ScrollLevel != BoneLevel)
		{
			return;
		}

		if (ScrollLevel > 8 || BoneLevel > 8)
		{
			return;
		}

		switch (ScrollLevel)
		{
		case 1:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate1[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen1[lpObj->AccountLevel];
			break;
		case 2:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate2[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen2[lpObj->AccountLevel];
			break;
		case 3:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate3[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen3[lpObj->AccountLevel];
			break;
		case 4:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate4[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen4[lpObj->AccountLevel];
			break;
		case 5:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate5[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen5[lpObj->AccountLevel];
			break;
		case 6:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate6[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen6[lpObj->AccountLevel];
			break;
		case 7:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate7[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen7[lpObj->AccountLevel];
			break;
		case 8:
			pMsg.rate = gServerInfo.m_BloodCastleMixRate8[lpObj->AccountLevel];
			pMsg.money = gServerInfo.m_BloodCastleMixZen8[lpObj->AccountLevel];
			break;
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

				//	pMsg.rate += gCrywolfSync.GetPlusChaosRate();

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_WING2:
	{
		int ChaosCount = 0;
		int ChaosItem = 0;
		int ItemCount = 0;
		int ItemMoney = 0;
		int TalismanOfWingType = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
				lpObj->ChaosBox[n].OldValue();
				ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13) || lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
			{
				ItemCount++;
				lpObj->ChaosBox[n].OldValue();
				ItemMoney += lpObj->ChaosBox[n].m_OldBuyMoney;
			}
			else if ((lpObj->ChaosBox[n].m_Index == GET_ITEM(2, 6) || lpObj->ChaosBox[n].m_Index == GET_ITEM(4, 6) || lpObj->ChaosBox[n].m_Index == GET_ITEM(5, 7)) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ChaosItem++;
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 83) && lpObj->ChaosBox[n].m_Index >= GET_ITEM(13, 86))
			{
				TalismanOfWingType = lpObj->ChaosBox[n].m_Index - GET_ITEM(13, 82);
			}
		}

		if (ChaosCount == 0 || ChaosItem == 0)
		{
			return;
		}

		if (gServerInfo.m_Wing1MixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 20000);
		}
		else
		{
			pMsg.rate = gServerInfo.m_Wing1MixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.rate = ((pMsg.rate > 100) ? 100 : pMsg.rate);

		//pMsg.money = pMsg.rate * 10000;
		pMsg.money = gServerInfo.m_Wing1Price; //giá wing1

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_PET1:
	case CHAOS_MIX_PET2:
	{
		int ChaosCount = 0;
		int SoulOfDarkHorseCount = 0;
		int SoulOfDarkSpiritCount = 0;
		int BlessCount = 0;
		int SoulCount = 0;
		int CreationCount = 0;
		int type = 0;

		switch (lpMsg->type)
		{
		case CHAOS_MIX_PET1:
			type = 0;
			break;
		case CHAOS_MIX_PET2:
			type = 1;
			break;
		}

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 31) && lpObj->ChaosBox[n].m_Level == 0)
			{
				SoulOfDarkHorseCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 31) && lpObj->ChaosBox[n].m_Level == 1)
			{
				SoulOfDarkSpiritCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 13))
			{
				BlessCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 14))
			{
				SoulCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				CreationCount++;
			}
		}

		if (ChaosCount != 1 || (type == 0 && SoulOfDarkHorseCount != 1) || (type == 1 && SoulOfDarkSpiritCount != 1) || BlessCount != (5 - (type * 3)) || SoulCount != (5 - (type * 3)) || CreationCount != 1)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_PetMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		//pMsg.money = 5000000 - (4000000 * type);
		pMsg.money = gServerInfo.m_PetMixZen;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
#if(GAMESERVER_UPDATE>=201)
	case CHAOS_MIX_PIECE_OF_HORN:
	{
		int ChaosCount = 0;
		int SplinterOfArmorCount = 0;
		int BlessOfGuardianCount = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 32))
			{
				SplinterOfArmorCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 33))
			{
				BlessOfGuardianCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
		}

		if (ChaosCount != 1 || SplinterOfArmorCount != 20 || BlessOfGuardianCount != 20)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_PieceOfHornMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);
	} break;
	case CHAOS_MIX_BROKEN_HORN:
	{
		int ChaosCount = 0;
		int ClawOfBeastCount = 0;
		int PieceOfHornCount = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 34))
			{
				ClawOfBeastCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 35))
			{
				PieceOfHornCount++;
			}
		}

		if (ChaosCount != 1 || ClawOfBeastCount != 10 || PieceOfHornCount != 5)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_BrokenHornMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);
	} break;
	case CHAOS_MIX_HORN_OF_FENRIR:
	{
		int ChaosCount = 0;
		int BrokenHornCount = 0;
		int LifeCount = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 36))
			{
				BrokenHornCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 16))
			{
				LifeCount++;
			}
		}

		if (ChaosCount != 1 || BrokenHornCount != 1 || LifeCount != 3)
		{
			return;
		}

		pMsg.rate = gServerInfo.m_HornOfFenrirMixRate[lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = 10000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_HORN_OF_FENRIR_UPGRADE:
	{
		int ChaosCount = 0;
		int HornOfFenrirCount = 0;
		int LifeCount = 0;
		int WeaponCount = 0;
		int WeaponMoney = 0;
		int ArmorCount = 0;
		int ArmorMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 37))
			{
				HornOfFenrirCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 16))
			{
				LifeCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(0, 0) && lpObj->ChaosBox[n].m_Index < GET_ITEM(6, 0) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				WeaponCount++;
				WeaponMoney = lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(6, 0) && lpObj->ChaosBox[n].m_Index < GET_ITEM(12, 0) && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ArmorCount++;
				ArmorMoney = lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount != 1 || HornOfFenrirCount != 1 || LifeCount != 5 || (WeaponCount == 0 && ArmorCount == 0) || (WeaponCount != 0 && ArmorCount != 0))
		{
			return;
		}

		if (gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (WeaponMoney + ArmorMoney) / 10000;
		}
		else
		{
			pMsg.rate = gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_HornOfFenrirUpgradeMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 80) ? 80 : pMsg.rate);
		}

		pMsg.money = 10000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_SHIELD_POTION1:
	case CHAOS_MIX_SHIELD_POTION2:
	case CHAOS_MIX_SHIELD_POTION3:
	{
		int LargeHealingPotionCount = 0;
		int SmallCompoundPotionCount = 0;
		int MediumCompoundPotionCount = 0;
		int type = 0;

		switch (lpMsg->type)
		{
		case CHAOS_MIX_SHIELD_POTION1:
			type = 0;
			break;
		case CHAOS_MIX_SHIELD_POTION2:
			type = 1;
			break;
		case CHAOS_MIX_SHIELD_POTION3:
			type = 2;
			break;
		}

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 3))
			{
				LargeHealingPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 38))
			{
				SmallCompoundPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 39))
			{
				MediumCompoundPotionCount += (int)lpObj->ChaosBox[n].m_Durability;
			}
		}

		if ((type == 0 && LargeHealingPotionCount != 3) || (type == 1 && SmallCompoundPotionCount != 3) || (type == 2 && MediumCompoundPotionCount != 3))
		{
			return;
		}

		switch (type)
		{
		case 0:
			pMsg.rate = gServerInfo.m_ShieldPotionMixRate1[lpObj->AccountLevel];
			break;
		case 1:
			pMsg.rate = gServerInfo.m_ShieldPotionMixRate2[lpObj->AccountLevel];
			break;
		case 2:
			pMsg.rate = gServerInfo.m_ShieldPotionMixRate3[lpObj->AccountLevel];
			break;
		}

		//pMsg.rate = gServerInfo.m_ShieldPotionMixRate[type][lpObj->AccountLevel];

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = ((type == 0) ? 100000 : (500000 * type));

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_JEWEL_OF_HARMONY_ITEM_PURITY:
	case CHAOS_MIX_JEWEL_OF_HARMONY_ITEM_SMELT:
	{
		int GemStoneCount = 0;
		int ItemCount = 0;
		int ItemSlot = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 41))
			{
				GemStoneCount++;
			}

			if (gJewelOfHarmonyType.CheckJewelOfHarmonyItemType(&lpObj->ChaosBox[n]) != 0 && lpObj->ChaosBox[n].IsSetItem() == 0 && lpObj->ChaosBox[n].IsJewelOfHarmonyItem() == 0)
			{
				ItemCount++;
				ItemSlot = n;
			}
		}

		if (GemStoneCount == 1)
		{
			pMsg.rate = gServerInfo.m_JewelOfHarmonyItemPurityMixRate[lpObj->AccountLevel];

			//				pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);
		}
		else if (ItemCount == 1)
		{
			if (lpObj->ChaosBox[ItemSlot].IsExcItem() == 0)
			{
				pMsg.rate = gServerInfo.m_JewelOfHarmonyItemSmeltMixRate1[lpObj->AccountLevel];
			}
			else
			{
				pMsg.rate = gServerInfo.m_JewelOfHarmonyItemSmeltMixRate2[lpObj->AccountLevel];
			}

			//				pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);
		}
	} break;
	case CHAOS_MIX_ITEM_380:
	{
		int GuardianCount = 0;
		int HarmonyCount = 0;
		int ItemCount = 0;
		int ItemSlot = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 31))
			{
				GuardianCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 42))
			{
				HarmonyCount++;
			}
			else if (lpObj->ChaosBox[n].Is380Item() == 0 && lpObj->ChaosBox[n].m_Level >= 4 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ItemCount++;
				ItemSlot = n;
			}
		}

		if (GuardianCount != 1 || HarmonyCount != 1 || ItemCount != 1)
		{
			return;
		}

		if (lpObj->ChaosBox[ItemSlot].m_Level >= 7)
		{
			pMsg.rate = gServerInfo.m_Item380MixRate2[lpObj->AccountLevel];
		}
		else
		{
			pMsg.rate = gServerInfo.m_Item380MixRate1[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.money = 10000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
#endif
#if(GAMESERVER_UPDATE>=301)
	case CHAOS_MIX_ILLUSION_TEMPLE:
	{
		int ChaosCount = 0;
		int ScrollCount = 0;
		int ScrollLevel = 0;
		int PotionCount = 0;
		int PotionLevel = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 49))
			{
				ScrollCount++;
				ScrollLevel = lpObj->ChaosBox[n].m_Level;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 50))
			{
				PotionCount++;
				PotionLevel = lpObj->ChaosBox[n].m_Level;
			}
		}

		if (ChaosCount != 1 || ScrollCount != 1 || PotionCount != 1 || ScrollLevel != PotionLevel)
		{
			return;
		}

		if (ScrollLevel > 6 || PotionLevel > 6)
		{
			return;
		}

		switch (ScrollLevel)
		{
		case 1:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate1[lpObj->AccountLevel];
			pMsg.money = 3000000;
			break;
		case 2:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate2[lpObj->AccountLevel];
			pMsg.money = 5000000;
			break;
		case 3:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate3[lpObj->AccountLevel];
			pMsg.money = 7000000;
			break;
		case 4:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate4[lpObj->AccountLevel];
			pMsg.money = 9000000;
			break;
		case 5:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate5[lpObj->AccountLevel];
			pMsg.money = 11000000;
			break;
		case 6:
			pMsg.rate = gServerInfo.m_IllusionTempleMixRate6[lpObj->AccountLevel];
			pMsg.money = 13000000;
			break;
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		pMsg.rate += gCrywolfSync.GetPlusChaosRate();

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_FEATHER_OF_CONDOR:
	{
		int ChaosCount = 0;
		int CreationCount = 0;
		int SoulPack10 = 0;
		int WingCount = 0;
		int ItemCount = 0;
		int ItemMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				CreationCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 31) && lpObj->ChaosBox[n].m_Level == 0)
			{
				SoulPack10++;
			}
			else if (((lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 3) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 6)) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 42) || lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 49) || lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 30)) && (lpObj->ChaosBox[n].m_Level >= 9 && lpObj->ChaosBox[n].m_Option3 >= 1))
			{
				WingCount++;
			}
			else if (lpObj->ChaosBox[n].IsSetItem() != 0 && lpObj->ChaosBox[n].m_Level >= 7 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount != 1 || CreationCount != 1 || SoulPack10 != 1 || WingCount != 1 || ItemCount == 0)
		{
			return;
		}

		if (gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 300000) + 1;
		}
		else
		{
			pMsg.rate = gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_FeatherOfCondorMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 60) ? 60 : pMsg.rate);
		}
		else
		{
			pMsg.rate = ((pMsg.rate > 100) ? 100 : pMsg.rate);
		}

		pMsg.money = pMsg.rate * 200000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
	case CHAOS_MIX_WING4:
	{
		int ChaosCount = 0;
		int CreationCount = 0;
		int SoulPack10 = 0;
		int BlessPack10 = 0;
		int FlameCount = 0;
		int FeatherCount = 0;
		int ItemCount = 0;
		int ItemMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				CreationCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 31) && lpObj->ChaosBox[n].m_Level == 0)
			{
				SoulPack10++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 30) && lpObj->ChaosBox[n].m_Level == 0)
			{
				BlessPack10++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 52))
			{
				FlameCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(13, 53))
			{
				FeatherCount++;
			}
			else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 9 && lpObj->ChaosBox[n].m_Option3 >= 1)
			{
				ItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount != 1 || CreationCount != 1 || SoulPack10 != 1 || BlessPack10 != 1 || FlameCount != 1 || FeatherCount != 1 || ItemCount == 0)
		{
			return;
		}

		if (gServerInfo.m_Wing3MixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 3000000) + 1;
		}
		else
		{
			pMsg.rate = gServerInfo.m_Wing3MixRate[lpObj->AccountLevel];
		}

		if (this->GetTalismanOfLuckRate(lpObj, &pMsg.rate) == 0)
		{
			return;
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_Wing3MixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 40) ? 40 : pMsg.rate);
		}
		else
		{
			pMsg.rate = ((pMsg.rate > 100) ? 100 : pMsg.rate);
		}

		//pMsg.money = pMsg.rate * 200000;
		pMsg.money = gServerInfo.m_Wing3Price;


		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	} break;
#endif
#if(GAMESERVER_UPDATE>=401)
	case CHAOS_MIX_SOCKET_ITEM_CREATE_SEED:
	{
		int ChaosCount = 0;
		int CreationCount = 0;
		int HarmonyCount = 0;
		int ExcItemCount = 0;
		int SetItemCount = 0;
		int ItemMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				CreationCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 42))
			{
				HarmonyCount++;
			}
			else if (lpObj->ChaosBox[n].IsExcItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4 && ExcItemCount == 0)
			{
				ExcItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].IsSetItem() != 0 && lpObj->ChaosBox[n].m_Level >= 4 && SetItemCount == 0)
			{
				SetItemCount++;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount != 1 || CreationCount != 1 || HarmonyCount != 1 || ExcItemCount != 1 || SetItemCount != 1)
		{
			return;
		}

		if (gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 2000000) + 80;
		}
		else
		{
			pMsg.rate = gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel];
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_SocketItemCreateSeedMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 90) ? 90 : pMsg.rate);
		}

		pMsg.money = 1000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	}break;
	case CHAOS_MIX_SOCKET_ITEM_CREATE_SEED_SPHERE:
	{
		int ChaosCount = 0;
		int CreationCount = 0;
		int SeedCount = 0;
		int SeedType = 0;
		int SeedLevel = 0;
		int SphereCount = 0;
		int SphereType = 0;
		int ItemMoney = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].m_Index == GET_ITEM(12, 15))
			{
				this->GetCountIncrease(&lpObj->ChaosBox[n], ChaosCount);
			}
			else if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 22))
			{
				CreationCount++;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 60) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 66))
			{
				SeedCount++;
				SeedType = lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 60);
				SeedLevel = lpObj->ChaosBox[n].m_Level;
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
			else if (lpObj->ChaosBox[n].m_Index >= GET_ITEM(12, 70) && lpObj->ChaosBox[n].m_Index <= GET_ITEM(12, 74))
			{
				SphereCount++;
				SphereType = lpObj->ChaosBox[n].m_Index - GET_ITEM(12, 70);
				ItemMoney += lpObj->ChaosBox[n].m_BuyMoney;
			}
		}

		if (ChaosCount != 1 || CreationCount != 1 || SeedCount != 1 || SphereCount != 1)
		{
			return;
		}

		if (gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = (ItemMoney / 200000) + 80;
		}
		else
		{
			pMsg.rate = gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel];
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);

		if (gServerInfo.m_SocketItemCreateSeedSphereMixRate[lpObj->AccountLevel] == -1)
		{
			pMsg.rate = ((pMsg.rate > 90) ? 90 : pMsg.rate);
		}

		pMsg.money = 1000000;

		pMsg.tax = (pMsg.money * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
	}break;
#endif
#if(GAMESERVER_UPDATE>=602)
	case CHAOS_MIX_LUCKY_ITEM_REFINE:
	{
		int LuckyItemCount = 0;
		int LuckyItemSlot = 0;

		for (int n = 0; n < CHAOS_BOX_SIZE; n++)
		{
			if (lpObj->ChaosBox[n].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->ChaosBox[n].IsLuckyItem() != 0)
			{
				LuckyItemCount++;
				LuckyItemSlot = n;
			}
		}

		if (LuckyItemCount != 1)
		{
			return;
		}

		if (lpObj->ChaosBox[LuckyItemSlot].m_Durability == 255)
		{
			pMsg.rate = gServerInfo.m_LuckyItemRefineMixRate1[lpObj->AccountLevel];
		}
		else
		{
			pMsg.rate = gServerInfo.m_LuckyItemRefineMixRate2[lpObj->AccountLevel];
		}

		//			pMsg.rate = gBonusManager.GetBonusValue(lpObj,BONUS_INDEX_CHAOSMIX_RATE,pMsg.rate);
	}break;



#endif

	default:
	{

	}
	break;
	}

	pMsg.rate = ((pMsg.rate > 100) ? 100 : ((pMsg.rate < 0) ? 0 : pMsg.rate));

	DataSend(lpObj->Index, (BYTE*)&pMsg, pMsg.header.size);
}
#endif
//#if (IGMU_CUSTOMMIXINFO)
//void CChaosBox::CustomItemMixPlugin(LPOBJ lpObj, int HeadCode) // OK
//{
//
//	BCUSTOM_IGMUMIX* CustomMix = gIGMUCustomMix.BGetCustomMix(HeadCode);
//	gIGMUCustomMix.m_MixOptionStore[HeadCode] = CUSTOM_MIX_OPTION_STORE();
//	gIGMUCustomMix.CheckItemMixForIndex(lpObj, HeadCode);
//	
//	
//	// DEBUG kiểm tra giá trị đã cập nhật
//	//CUSTOM_MIX_OPTION_STORE& store = gIGMUCustomMix.m_MixOptionStore[HeadCode];
//	//LogAdd(LOG_BLUE, "[CustomMix] HeadCode %d: GetOpEXL=%d, GetOpLevel=%d, GetOpSkill=%d, GetOpLuck=%d, GetOption=%d, GetOpSet=%d, GetOpHarmory=%d",
//	//	HeadCode, store.GetOpEXL, store.GetOpLevel, store.GetOpSkill, store.GetOpLuck, store.GetOption, store.GetOpSet, store.GetOpHarmory);
//
//	if (CustomMix != 0)
//	{
//		int GetTongNguyenLieu = gIGMUCustomMix.GetSizeNguyenLieu(HeadCode);
//
//		int NguyenLieuDatVao = 0;
//
//		for (int i = 0; i < gIGMUCustomMix.m_BDataMixNguyenLieu.size(); i++)
//		{
//			if (HeadCode != gIGMUCustomMix.m_BDataMixNguyenLieu[i].Index) continue;
//
//			int Count = gIGMUCustomMix.GetChaoMixItemCount(lpObj, gIGMUCustomMix.m_BDataMixNguyenLieu[i].ItemIndexMin, gIGMUCustomMix.m_BDataMixNguyenLieu[i].ItemIndexMax
//				, gIGMUCustomMix.m_BDataMixNguyenLieu[i].LevelMin, gIGMUCustomMix.m_BDataMixNguyenLieu[i].LevelMax, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Op, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Luck, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Skill,
//				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Exl, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Item380, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Set, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Harmory, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Socket, gIGMUCustomMix.m_BDataMixNguyenLieu[i].Durability);
//
//			if (Count >= gIGMUCustomMix.m_BDataMixNguyenLieu[i].Count)
//			{
//				NguyenLieuDatVao++;
//			}
//
//		}
//
//
//		if (GetTongNguyenLieu > NguyenLieuDatVao) // Khong du nguyen lieu Mix
//		{
//			//LogAdd(LOG_RED, "Khong du Nguyen Lieu %d <> %d", GetTongNguyenLieu , NguyenLieuDatVao);
//			this->GCChaosMixSend(lpObj->Index, 7, 0);
//			return;
//		}
//
//
//		int baseRate = CustomMix->MixRate[lpObj->AccountLevel];
//		lpObj->ChaosSuccessRate = baseRate;
//
//		int TalismanAddRate = this->GetTalismanOfLuckRateSafe(lpObj);
//
//
//		if (TalismanAddRate == -1)
//		{
//			this->GCChaosMixSend(lpObj->Index, 240, 0); // thông báo lỗi talisman vượt giới hạn
//			return;
//		}
//
//		lpObj->ChaosSuccessRate += TalismanAddRate + lpObj->m_LastCustomBonusRate;
//
//		//LogAdd(LOG_BLUE, "[CustomMix] [%s][%s] BaseRate: %d, TalismanAdd: %d , TotalCustomBonusRate: %d => FinalRate: %d", lpObj->Account, lpObj->Name, baseRate, TalismanAddRate, lpObj->m_LastCustomBonusRate, lpObj->ChaosSuccessRate);
//
//		lpObj->ChaosMoney = CustomMix->MixMoney;
//
//		int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
//
//		lpObj->ChaosMoney += TaxMoney;
//
//		if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
//		{
//			this->GCChaosMixSend(lpObj->Index, 2, 0);
//			return;
//		}
//
//		lpObj->Money -= lpObj->ChaosMoney;
//
//		GCMoneySend(lpObj->Index, lpObj->Money);
//
//		gCastleSiegeSync.AddTributeMoney(TaxMoney);
//
//
//		int NumberData = 0;
//		WORD ItemIndex = 0;
//		int ItemLevel = 0;
//		BYTE ItemSkill = 0;
//		BYTE ItemLuck = 0;
//		BYTE ItemOption = 0;
//		BYTE ItemExcellent = 0;
//		BYTE ItemSetAncestral = 0;
//		BYTE ItemHarmony = 0;
//		bool ItemLock;
//		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
//
//		CRandomManager RandomManager = gIGMUCustomMix.BRandomManager(HeadCode);
//
//		RandomManager.GetRandomElement(&NumberData);
//
//		BCUSTOM_IGMUMIX_ITEMKETQUA* ItemCreate = &gIGMUCustomMix.m_BDataMixItemKetQua[NumberData];
//
//
//		ItemIndex = ItemCreate->ItemIndex;
//
//		if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
//		{
//			if (CustomMix->CheckItemNewOption != 0)
//			{
//				gItemOptionRate.GetItemOption3(CustomMix->CheckItemOption, &ItemOption);
//				gItemOptionRate.GetItemOption4(CustomMix->CheckItemNewOption, &ItemExcellent);
//			}
//			else
//			{
//				ItemExcellent = ItemCreate->Exl;
//				ItemOption = (ItemCreate->Op > 7) ? 7 : (ItemCreate->Op < 0 ? 0 : ItemCreate->Op);
//			}
//
//
//			if (ItemCreate->RandomEXL != 0)
//			{
//				ItemExcellent = gItemBag.GetItemNewOption_Mix(ItemCreate->RandomEXL);
//			}
//
//			if (CustomMix->CheckItemKeep /*&& CustomMix->CheckItemNewOption == 0 && ItemCreate->RandomEXL == 0*/)
//			{
//				// Lấy giá trị đúng theo HeadCode đang mix từ m_MixOptionStore
//				CUSTOM_MIX_OPTION_STORE& store = gIGMUCustomMix.m_MixOptionStore[HeadCode];
//			
//				ItemExcellent = store.GetOpEXL;
//				ItemOption = store.GetOption;
//				ItemLevel = store.GetOpLevel;
//				ItemLuck = store.GetOpLuck;
//				ItemSkill = store.GetOpSkill;
//				ItemSetAncestral = store.GetOpSet;
//				ItemHarmony = store.GetOpHarmory;
//				ItemLock = store.GetOpLock;
//
//				/*LogAdd(LOG_RED, "[CustomMix][%s][%s] Apply Keep: Exl=%d, Opt=%d, Lv=%d, Luck=%d, Skill=%d, Set=%d, Har=%d, Lock=%d",
//					lpObj->Account, lpObj->Name,
//					ItemExcellent, ItemOption, ItemLevel, ItemLuck, ItemSkill, ItemSetAncestral, ItemHarmony, ItemLock);*/
//			}
//			else
//			{
//				CUSTOM_MIX_OPTION_STORE& store = gIGMUCustomMix.m_MixOptionStore[HeadCode];
//
//				ItemLevel = ItemCreate->Level;
//				ItemLuck = ItemCreate->Luck;
//				ItemSkill = ItemCreate->Skill;
//				ItemSetAncestral = ItemCreate->Set;
//				ItemHarmony = store.GetOpHarmory;
//				ItemLock = store.GetOpLock;
//
//			}
//
//			/*LogAdd(LOG_RED, "[CustomMix][%s][%s] Exl=%d, Opt=%d, Lv=%d, Luck=%d, Skill=%d, Set=%d, Har=%d, Lock=%d",
//				lpObj->Account, lpObj->Name,
//				ItemExcellent, ItemOption, ItemLevel, ItemLuck, ItemSkill, ItemSetAncestral, ItemHarmony, ItemLock);*/
//
//			//if (CustomMix->CheckItemKeep)
//			//{
//			//	// Lấy giá trị Exl từ nguyên liệu
//			//	for (int i = 0; i < gIGMUCustomMix.m_BDataMixNguyenLieu.size(); i++)
//			//	{
//			//		// Kiểm tra HeadCode và các điều kiện khớp với nguyên liệu
//			//		if (HeadCode == gIGMUCustomMix.m_BDataMixNguyenLieu[i].Index)
//			//		{
//			//			// Nếu tìm thấy nguyên liệu phù hợp, lấy thuộc tính Exl từ nguyên liệu
//			//			ItemExcellent = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpEXL;
//			//			ItemOption = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOption;
//			//			ItemLevel = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpLevel;
//			//			ItemLuck = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpLuck;
//			//			ItemSkill = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpSkill;
//			//			ItemSetAncestral = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpSet;
//			//			ItemHarmony = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpHarmory;
//			//			ItemLock = gIGMUCustomMix.m_BDataMixNguyenLieu[i].GetOpLock;
//			//			//LogAdd(LOG_RED, "[DEBUG MIX] [%s][%s] ItemExcellent %d, ItemOption %d, ItemLevel %d, ItemLuck %d, ItemSkill %d, ItemSetAncestral %d, ItemHarmony %d, ItemLock %d", lpObj->Account, lpObj->Name, ItemExcellent, ItemOption, ItemLevel, ItemLuck, ItemSkill, ItemSetAncestral, ItemHarmony, ItemLock);
//			//			break;
//			//		}
//			//	}
//
//			//}
//
//			// Xác định số lượng socket
//			int qtd = gSocketItemType.GetSocketItemMaxSocket(ItemIndex);
//
//			ItemSocketOption[0] = (BYTE)((qtd > 0) ? ((ItemCreate->Socket[0] != 255) ? ItemCreate->Socket[0] : 255) : SOCKET_ITEM_OPTION_NONE);
//			ItemSocketOption[1] = (BYTE)((qtd > 1) ? ((ItemCreate->Socket[1] != 255) ? ItemCreate->Socket[1] : 255) : SOCKET_ITEM_OPTION_NONE);
//			ItemSocketOption[2] = (BYTE)((qtd > 2) ? ((ItemCreate->Socket[2] != 255) ? ItemCreate->Socket[2] : 255) : SOCKET_ITEM_OPTION_NONE);
//			ItemSocketOption[3] = (BYTE)((qtd > 3) ? ((ItemCreate->Socket[3] != 255) ? ItemCreate->Socket[3] : 255) : SOCKET_ITEM_OPTION_NONE);
//			ItemSocketOption[4] = (BYTE)((qtd > 4) ? ((ItemCreate->Socket[4] != 255) ? ItemCreate->Socket[4] : 255) : SOCKET_ITEM_OPTION_NONE);
//
//			// Gửi lệnh tạo item tùy thuộc vào cờ kiểm tra
//			GDCreateItemSendLock(
//				lpObj->Index,
//				0xFF, 0, 0, ItemIndex,
//				ItemLevel,
//				0,
//				CustomMix->CheckItemKeep ? ItemSkill : ((ItemCreate->Skill != 0) ? gItemManager.CheckItemSkill(ItemIndex) : 0),
//				ItemLuck,
//				ItemOption,
//				-1, ItemExcellent,
//				ItemSetAncestral,
//				ItemHarmony,
//				0, ItemSocketOption, 0xFF, 0, ItemLock);
//
//			//THÔNG BÁO LÊN DISCORD
//			char buff[256];
//			wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
//			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);
//
//			gLog.Output(LOG_CHAOS_MIX,
//				"[CustomMix][Success][%s][%s] ép thành công [%s] - (Level: %d, Skill: %d, Luck: %d, Option: %d, Excellent: %d, Set: %d, "
//				"Harmony: %d, Socket: [%d, %d, %d, %d, %d], Lock: %d, ChaosSuccessRate: %d, ChaosMoney: %d) HeadCode: %d",
//				lpObj->Account, lpObj->Name, gItemManager.GetItemName(ItemIndex),
//				ItemLevel,
//				CustomMix->CheckItemKeep ? ItemSkill : ((ItemCreate->Skill != 0) ? gItemManager.CheckItemSkill(ItemIndex) : 0),
//				ItemLuck,
//				ItemOption,
//				ItemExcellent,
//				ItemSetAncestral,
//				ItemHarmony,
//				ItemSocketOption[0], ItemSocketOption[1], ItemSocketOption[2], ItemSocketOption[3], ItemSocketOption[4],
//				ItemLock,
//				lpObj->ChaosSuccessRate, lpObj->ChaosMoney, HeadCode);
//		}
//		else
//		{
//			//this->ChaosBoxInit(lpObj);
//			for (int n = 0; n < CHAOS_BOX_SIZE; n++)
//			{
//				//LogAdd(LOG_RED, "[DEBUG] CustomItemMix - Slot: %d, IsLock: %d", n, lpObj->ChaosBox[n].m_Lock);
//
//				if (!lpObj->ChaosBox[n].IsItem()) continue;
//
//				int FailDelItem = gIGMUCustomMix.GetFailDelItem(lpObj->ChaosBox[n].m_Index, HeadCode);
//				//LogAdd(LOG_RED, "GetFailDelItem [%d] %d", lpObj->ChaosBox[n].m_Index, FailDelItem);
//
//
//				switch (FailDelItem)
//				{
//				case 0:
//				{
//					continue;
//				}
//				break;
//				case 2:
//				{
//					
//					CItem* lpItem = &lpObj->ChaosBox[n];
//
//					int previousLockStatus = lpObj->ChaosBox[n].m_IsLockItem; // Lưu trạng thái Lock trước khi nâng cấp
//
//					lpItem->m_Level = 0;
//
//					float dur = (float)gItemManager.GetItemDurability(lpItem->m_Index, lpItem->m_Level, lpItem->IsExcItem(), lpItem->IsSetItem());
//
//					lpItem->m_Durability = dur * (lpItem->m_Durability / lpItem->m_BaseDurability);
//
//					lpItem->m_IsLockItem = previousLockStatus;
//
//					lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);
//				}
//				break;
//				default:
//					lpObj->ChaosBox[n].Clear();
//					lpObj->ChaosBoxMap[n] = 0xFF;
//					break;
//				}
//			}
//
//			gItemManager.GCItemListSend(lpObj->Index);
//
//			this->GCChaosBoxSend(lpObj, 0);
//
//			this->GCChaosMixSend(lpObj->Index, 0, 0);
//
//			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(1559), lpObj->Name, gItemManager.GetItemName(ItemIndex));
//
//			gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Failure][%s][%s] - (ChaosSuccessRate: %d, ChaosMoney: %d) HeadCode %d", lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, HeadCode);
//		}
//	}
//	else
//	{
//		gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Failure][%s][%s] - CustomMix No Existente HeadCode %d", lpObj->Account, lpObj->Account, lpObj->Name, HeadCode);
//	}
//}
//
//#endif
#if (IGMU_CUSTOMMIXINFO)
void CChaosBox::CustomItemMixPlugin(LPOBJ lpObj, int HeadCode) // OK
{
	BCUSTOM_IGMUMIX* CustomMix = gIGMUCustomMix.BGetCustomMix(HeadCode);
	gIGMUCustomMix.m_MixOptionStore[HeadCode] = CUSTOM_MIX_OPTION_STORE();
	gIGMUCustomMix.CheckItemMixForIndex(lpObj, HeadCode);

	if (CustomMix != 0)
	{
		int GetTongNguyenLieu = gIGMUCustomMix.GetSizeNguyenLieu(HeadCode);
		int NguyenLieuDatVao = 0;

		for (size_t i = 0; i < gIGMUCustomMix.m_BDataMixNguyenLieu.size(); ++i)
		{
			if (HeadCode != gIGMUCustomMix.m_BDataMixNguyenLieu[i].Index)
				continue;

			int Count = gIGMUCustomMix.GetChaoMixItemCount(lpObj,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].ItemIndexMin,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].ItemIndexMax,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].LevelMin,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].LevelMax,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Op,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Luck,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Skill,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Exl,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Item380,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Set,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Harmory,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Socket,
				gIGMUCustomMix.m_BDataMixNguyenLieu[i].Durability);

			if (Count >= gIGMUCustomMix.m_BDataMixNguyenLieu[i].Count)
			{
				NguyenLieuDatVao++;
			}
		}

		if (GetTongNguyenLieu > NguyenLieuDatVao)
		{
			this->GCChaosMixSend(lpObj->Index, 7, 0);
			return;
		}

		int baseRate = CustomMix->MixRate[lpObj->AccountLevel];
		lpObj->ChaosSuccessRate = baseRate;

		int TalismanAddRate = this->GetTalismanOfLuckRateSafe(lpObj);
		if (TalismanAddRate == -1)
		{
			this->GCChaosMixSend(lpObj->Index, 240, 0);
			return;
		}

		lpObj->ChaosSuccessRate += TalismanAddRate + lpObj->m_LastCustomBonusRate;
		lpObj->ChaosMoney = CustomMix->MixMoney;

		int TaxMoney = (lpObj->ChaosMoney * gCastleSiegeSync.GetTaxRateChaos(lpObj->Index)) / 100;
		lpObj->ChaosMoney += TaxMoney;

		if (lpObj->Money < ((DWORD)lpObj->ChaosMoney))
		{
			this->GCChaosMixSend(lpObj->Index, 2, 0);
			return;
		}

		lpObj->Money -= lpObj->ChaosMoney;
		GCMoneySend(lpObj->Index, lpObj->Money);
		gCastleSiegeSync.AddTributeMoney(TaxMoney);

		int NumberData = 0;
		WORD ItemIndex = 0;
		int ItemLevel = 0;
		BYTE ItemSkill = 0;
		BYTE ItemLuck = 0;
		BYTE ItemOption = 0;
		BYTE ItemExcellent = 0;
		BYTE ItemSetAncestral = 0;
		BYTE ItemHarmony = 0;
		bool ItemLock = false;
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

		CRandomManager RandomManager = gIGMUCustomMix.BRandomManager(HeadCode);
		RandomManager.GetRandomElement(&NumberData);
		BCUSTOM_IGMUMIX_ITEMKETQUA* ItemCreate = &gIGMUCustomMix.m_BDataMixItemKetQua[NumberData];
		ItemIndex = ItemCreate->ItemIndex;

		// ==========================================================
		// FIX HOÀN HẢO 100%: KHÔNG GỌI ChaosBoxItemKeep TRƯỚC GDCreateItemSendLock
		// ==========================================================
		int slot = -1;
		CItem* pKeepItem = NULL;

		if (CustomMix->CheckItemKeep)
		{
			BCUSTOM_IGMUMIX_NGUYENLIEU* pMainNL = NULL;
			for (size_t i = 0; i < gIGMUCustomMix.m_BDataMixNguyenLieu.size(); ++i)
			{
				if (gIGMUCustomMix.m_BDataMixNguyenLieu[i].Index == HeadCode &&
					gIGMUCustomMix.m_BDataMixNguyenLieu[i].IsMainItem != false)
				{
					pMainNL = &gIGMUCustomMix.m_BDataMixNguyenLieu[i];
					break;
				}
			}

			if (pMainNL == NULL)
			{
				gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Error] Config thiếu IsMainItem=1 HeadCode %d", HeadCode);
				this->GCChaosMixSend(lpObj->Index, 0, 0);
				return;
			}

			for (int n = 0; n < CHAOS_BOX_SIZE; ++n)
			{
				CItem* boxItem = &lpObj->ChaosBox[n];
				if (!boxItem->IsItem()) continue;

				if (boxItem->m_Index >= pMainNL->ItemIndexMin && boxItem->m_Index <= pMainNL->ItemIndexMax)
				{
					slot = n;
					pKeepItem = boxItem;
					gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Keep] MAIN ITEM LOCKED -> SLOT %d (Level %d | Exl %d)", n, boxItem->m_Level, boxItem->m_NewOption);
					break;
				}
			}

			if (pKeepItem == NULL)
			{
				this->GCChaosMixSend(lpObj->Index, 0, 0);
				return;
			}
		}
		else
		{
			for (int n = 0; n < CHAOS_BOX_SIZE; ++n)
			{
				if (lpObj->ChaosBox[n].IsItem())
				{
					slot = n;
					break;
				}
			}
			if (slot == -1)
			{
				this->GCChaosMixSend(lpObj->Index, 0, 0);
				return;
			}
		}

		// ==================== THÀNH CÔNG: COPY OPTION + OVERRIDE TỪ STORE ====================
		if ((GetLargeRand() % 100) < lpObj->ChaosSuccessRate)
		{
			// --- 1. Lấy option mặc định từ config (nếu có CheckItemNewOption) ---
			if (CustomMix->CheckItemNewOption != 0)
			{
				gItemOptionRate.GetItemOption3(CustomMix->CheckItemOption, &ItemOption);
				gItemOptionRate.GetItemOption4(CustomMix->CheckItemNewOption, &ItemExcellent);
			}
			else
			{
				ItemExcellent = ItemCreate->Exl;
				ItemOption = (ItemCreate->Op > 7) ? 7 : (ItemCreate->Op < 0 ? 0 : ItemCreate->Op);
			}
			if (ItemCreate->RandomEXL != 0)
				ItemExcellent = gItemBag.GetItemNewOption_Mix(ItemCreate->RandomEXL);

			// --- 2. COPY TỪ ITEM CHÍNH (nếu CheckItemKeep) ---
			BCUSTOM_IGMUMIX_NGUYENLIEU* pMainNL = NULL;
			if (CustomMix->CheckItemKeep && pKeepItem != NULL)
			{
				// Tìm nguyên liệu chính
				for (size_t i = 0; i < gIGMUCustomMix.m_BDataMixNguyenLieu.size(); ++i)
				{
					if (gIGMUCustomMix.m_BDataMixNguyenLieu[i].Index == HeadCode &&
						gIGMUCustomMix.m_BDataMixNguyenLieu[i].IsMainItem)
					{
						pMainNL = &gIGMUCustomMix.m_BDataMixNguyenLieu[i];
						break;
					}
				}

				// === COPY THEO TỪNG GetOp...Enable ===
				if (!pMainNL || pMainNL->GetLevel == 1)     ItemLevel = pKeepItem->m_Level;
				else                                                ItemLevel = ItemCreate->Level;

				if (!pMainNL || pMainNL->GetSkill == 1)     ItemSkill = pKeepItem->m_Option1;
				else                                                ItemSkill = (ItemCreate->Skill != 0) ? gItemManager.CheckItemSkill(ItemIndex) : 0;

				if (!pMainNL || pMainNL->GetLuck == 1)      ItemLuck = pKeepItem->m_Option2;
				else                                                ItemLuck = ItemCreate->Luck;

				if (!pMainNL || pMainNL->GetOption == 1)    ItemOption = pKeepItem->m_Option3;
				else                                                ItemOption = (ItemCreate->Op > 7) ? 7 : (ItemCreate->Op < 0 ? 0 : ItemCreate->Op);

				if (!pMainNL || pMainNL->GetEXL == 1)       ItemExcellent = pKeepItem->m_NewOption;
				else                                                ItemExcellent = ItemCreate->Exl;

				if (!pMainNL || pMainNL->GetSet == 1)       ItemSetAncestral = pKeepItem->m_SetOption;
				else                                                ItemSetAncestral = ItemCreate->Set;

				if (!pMainNL || pMainNL->GetHarmory == 1)   ItemHarmony = pKeepItem->m_JewelOfHarmonyOption;
				else                                               ItemHarmony = gIGMUCustomMix.m_MixOptionStore[HeadCode].GetOpHarmory;

				 ItemLock = pKeepItem->m_IsLockItem;
			
				/*ItemLevel = pKeepItem->m_Level;
				ItemSkill = pKeepItem->m_Option1;
				ItemLuck = pKeepItem->m_Option2;
				ItemOption = pKeepItem->m_Option3;
				ItemExcellent = pKeepItem->m_NewOption;
				ItemSetAncestral = pKeepItem->m_SetOption;
				ItemHarmony = pKeepItem->m_JewelOfHarmonyOption;
				ItemLock = pKeepItem->m_IsLockItem;*/

				
			}
			else
			{
				ItemLevel = ItemCreate->Level;
				ItemSkill = (ItemCreate->Skill != 0) ? gItemManager.CheckItemSkill(ItemIndex) : 0;
				ItemLuck = ItemCreate->Luck;
				ItemOption = (ItemCreate->Op > 7) ? 7 : (ItemCreate->Op < 0 ? 0 : 0);
				ItemExcellent = ItemCreate->Exl;
				ItemSetAncestral = ItemCreate->Set;
				ItemHarmony = gIGMUCustomMix.m_MixOptionStore[HeadCode].GetOpHarmory;
				ItemLock = (gIGMUCustomMix.m_MixOptionStore[HeadCode].GetOpLock != 0);

			}

			// === SOCKET XỬ LÝ THEO GetOpSocket TRONG NGUYÊN LIỆU (SIÊU CHUẨN) ===
			if (pMainNL && pMainNL->GetOpSocket == 1)
			{
				for (int s = 0; s < MAX_SOCKET_OPTION; ++s)
					ItemSocketOption[s] = pKeepItem->m_SocketOption[s];
				gLog.Output(LOG_CHAOS_MIX, "[CustomMix][SOCKET] GetOpSocket=1 → COPY từ item chính [%d,%d,%d,%d,%d]",
					ItemSocketOption[0], ItemSocketOption[1], ItemSocketOption[2], ItemSocketOption[3], ItemSocketOption[4]);
			}
			else if (pMainNL && pMainNL->GetOpSocket == 0)
			{
				int qtd = gSocketItemType.GetSocketItemMaxSocket(ItemIndex);
				ItemSocketOption[0] = (qtd > 0) ? ((ItemCreate->Socket[0] != 255) ? ItemCreate->Socket[0] : 255) : SOCKET_ITEM_OPTION_NONE;
				ItemSocketOption[1] = (qtd > 1) ? ((ItemCreate->Socket[1] != 255) ? ItemCreate->Socket[1] : 255) : SOCKET_ITEM_OPTION_NONE;
				ItemSocketOption[2] = (qtd > 2) ? ((ItemCreate->Socket[2] != 255) ? ItemCreate->Socket[2] : 255) : SOCKET_ITEM_OPTION_NONE;
				ItemSocketOption[3] = (qtd > 3) ? ((ItemCreate->Socket[3] != 255) ? ItemCreate->Socket[3] : 255) : SOCKET_ITEM_OPTION_NONE;
				ItemSocketOption[4] = (qtd > 4) ? ((ItemCreate->Socket[4] != 255) ? ItemCreate->Socket[4] : 255) : SOCKET_ITEM_OPTION_NONE;
				gLog.Output(LOG_CHAOS_MIX, "[CustomMix][SOCKET] GetOpSocket=0 → LẤY từ config ItemCreate");
			}
			else
			{
				// Mặc định: nếu CheckItemKeep thì copy, không thì lấy từ config
				if (CustomMix->CheckItemKeep && pKeepItem != NULL)
				{
					for (int s = 0; s < MAX_SOCKET_OPTION; ++s)
						ItemSocketOption[s] = pKeepItem->m_SocketOption[s];
				}
				else
				{
					int qtd = gSocketItemType.GetSocketItemMaxSocket(ItemIndex);
					ItemSocketOption[0] = (qtd > 0) ? ((ItemCreate->Socket[0] != 255) ? ItemCreate->Socket[0] : 255) : SOCKET_ITEM_OPTION_NONE;
					ItemSocketOption[1] = (qtd > 1) ? ((ItemCreate->Socket[1] != 255) ? ItemCreate->Socket[1] : 255) : SOCKET_ITEM_OPTION_NONE;
					ItemSocketOption[2] = (qtd > 2) ? ((ItemCreate->Socket[2] != 255) ? ItemCreate->Socket[2] : 255) : SOCKET_ITEM_OPTION_NONE;
					ItemSocketOption[3] = (qtd > 3) ? ((ItemCreate->Socket[3] != 255) ? ItemCreate->Socket[3] : 255) : SOCKET_ITEM_OPTION_NONE;
					ItemSocketOption[4] = (qtd > 4) ? ((ItemCreate->Socket[4] != 255) ? ItemCreate->Socket[4] : 255) : SOCKET_ITEM_OPTION_NONE;
				}
			}

			// --- 4. Reset item chính TRƯỚC khi tạo item mới ---
			if (CustomMix->CheckItemKeep)
				ChaosBoxItemKeep(lpObj, slot);

			// --- 5. Tạo item ---
			GDCreateItemSendLock(
				lpObj->Index, 0xFF, 0, 0, ItemIndex, ItemLevel, 0,
				CustomMix->CheckItemKeep ? ItemSkill : ((ItemCreate->Skill != 0) ? gItemManager.CheckItemSkill(ItemIndex) : 0),
				ItemLuck, ItemOption, -1, ItemExcellent, ItemSetAncestral,
				ItemHarmony, 0, ItemSocketOption, 0xFF, 0, ItemLock);

			// Thông báo & log
			char buff[256];
			wsprintf(buff, gMessage.GlobalText(1560), lpObj->Name, gItemManager.GetItemName(ItemIndex));
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, buff);

			gLog.Output(LOG_CHAOS_MIX,
				"[CustomMix][Success][%s][%s] ép thành công [%s] - (Level: %d, Skill: %d, Luck: %d, Option: %d, Excellent: %d, Set: %d, "
				"Harmony: %d, Socket: [%d,%d,%d,%d,%d], Lock: %d, Rate: %d, Zen: %d) SLOT_KEEP: %d HeadCode: %d",
				lpObj->Account, lpObj->Name, gItemManager.GetItemName(ItemIndex),
				ItemLevel, ItemSkill, ItemLuck, ItemOption, ItemExcellent, ItemSetAncestral,
				ItemHarmony, ItemSocketOption[0], ItemSocketOption[1], ItemSocketOption[2],
				ItemSocketOption[3], ItemSocketOption[4], ItemLock, lpObj->ChaosSuccessRate,
				lpObj->ChaosMoney, slot, HeadCode);
		}
		else
		{
			// ==== THẤT BẠI ====
			for (int n = 0; n < CHAOS_BOX_SIZE; ++n)
			{
				if (!lpObj->ChaosBox[n].IsItem())
					continue;

				int FailDelItem = gIGMUCustomMix.GetFailDelItem(lpObj->ChaosBox[n].m_Index, HeadCode);

				switch (FailDelItem)
				{
				case 0:  continue; break;
				case 2:
				{
					CItem* lpItem = &lpObj->ChaosBox[n];
					int previousLock = lpItem->m_IsLockItem;
					lpItem->m_Level = 0;
					float dur = (float)gItemManager.GetItemDurability(lpItem->m_Index, 0, lpItem->IsExcItem(), lpItem->IsSetItem());
					lpItem->m_Durability = dur * (lpItem->m_Durability / lpItem->m_BaseDurability);
					lpItem->m_IsLockItem = previousLock;
					lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3,
						lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption,
						lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);
				}
				break;
				default:
					lpObj->ChaosBox[n].Clear();
					lpObj->ChaosBoxMap[n] = 0xFF;
					break;
				}
			}

			gItemManager.GCItemListSend(lpObj->Index);
			this->GCChaosBoxSend(lpObj, 0);
			this->GCChaosMixSend(lpObj->Index, 0, 0);

			gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(1559), lpObj->Name, gItemManager.GetItemName(ItemIndex));

			gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Failure][%s][%s] Rate: %d Zen: %d HeadCode %d",
				lpObj->Account, lpObj->Name, lpObj->ChaosSuccessRate, lpObj->ChaosMoney, HeadCode);
		}
	}
	else
	{
		gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Failure][%s][%s] - CustomMix No Exist HeadCode %d", lpObj->Account, lpObj->Name, HeadCode);
	}
}
#endif