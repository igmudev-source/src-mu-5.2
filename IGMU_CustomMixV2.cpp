#include "stdafx.h"
#include "Util.h"
#include "ItemManager.h"
#include "Message.h"
#include "User.h"
#include "Path.h"
#include "MemScript.h"
#include "RandomManager.h"
#include "IGMU_CustomMixV2.h"
#include "Log.h"
#include "ChaosBox.h"
#if (IGMU_CUSTOMMIXINFO)
CIGMUCustomMix gIGMUCustomMix;

void CIGMUCustomMix::Load(const char* path)
{
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(path);

	if (!result)
	{
		ErrorMessageBox("Error loading XML file: %s\nError description: %s", path, result.description());
		return;
	}

	// Xóa dữ liệu cũ
	m_BData_Mix.clear();
	m_BData_Mix_Info.clear();
	m_BDataMixNguyenLieu.clear();
	m_BDataMixItemKetQua.clear();
	m_CustomBonusItems.clear(); // tránh cộng dồn trùng
	m_CustomBonusItems.reserve(1000); // pre-allocate tránh realloc liên tục

	// Duyệt qua MixConfigs
	pugi::xml_node mixConfigs = doc.child("CustomMix");

	for (pugi::xml_node mixConfig = mixConfigs.child("MixConfig"); mixConfig; mixConfig = mixConfig.next_sibling("MixConfig"))
	{
		BCUSTOM_IGMUMIX mix;


		// Load Mix
		pugi::xml_node mixNode = mixConfig.child("Mix");
		if (mixNode)
		{
			mix.Index = mixNode.attribute("HeadCode").as_int();
			mix.MixMoney = mixNode.attribute("MixMoney").as_int();
			mix.MixRate[0] = mixNode.attribute("MixRate1").as_int();
			mix.MixRate[1] = mixNode.attribute("MixRate2").as_int();
			mix.MixRate[2] = mixNode.attribute("MixRate3").as_int();
			mix.MixRate[3] = mixNode.attribute("MixRate4").as_int();
			mix.CheckItemOption = mixNode.attribute("CheckItemOption").as_int();
			mix.CheckItemNewOption = mixNode.attribute("CheckItemNewOption").as_int();
			mix.CheckItemKeep = mixNode.attribute("CheckItemKeep").as_int();
		

			m_BData_Mix.insert(std::make_pair(mix.Index, mix));
		}

		// Load MixInfo
		pugi::xml_node mixInfoNode = mixConfig.child("MixInfo");
		if (mixInfoNode)
		{
			BCUSTOM_IGMUMIX_INFO mixInfo;
			mixInfo.Index = mixInfoNode.attribute("HeadCode").as_int();
			mixInfo.Name1 = mixInfoNode.attribute("Name1").as_int();
			mixInfo.Name2 = mixInfoNode.attribute("Name2").as_int();
			mixInfo.Name3 = mixInfoNode.attribute("Name3").as_int();
			mixInfo.Des1 = mixInfoNode.attribute("Des1").as_int();
			mixInfo.Des2 = mixInfoNode.attribute("Des2").as_int();
			mixInfo.Des3 = mixInfoNode.attribute("Des3").as_int();
			mixInfo.Advice1 = mixInfoNode.attribute("Advice1").as_int();
			mixInfo.Advice2 = mixInfoNode.attribute("Advice2").as_int();
			mixInfo.Advice3 = mixInfoNode.attribute("Advice3").as_int();

			m_BData_Mix_Info.insert(std::make_pair(mixInfo.Index, mixInfo));
		}

		// Load Bonus Items for dynamic Talisman-like bonus
		for (pugi::xml_node bonusNode = mixConfig.child("BonusRate").child("Item"); bonusNode; bonusNode = bonusNode.next_sibling("Item"))
		{
			CustomMixBonusRateItem bonusItem;
			bonusItem.HeadCode = bonusNode.attribute("HeadCode").as_int(); // -1 = áp dụng cho mọi công thức nếu bạn muốn
			bonusItem.ItemIndex = bonusNode.attribute("ItemIndex").as_int();
			bonusItem.AddRate = bonusNode.attribute("AddRate").as_int();
			bonusItem.LevelMin = bonusNode.attribute("LevelMin").as_int(0);
			bonusItem.LevelMax = bonusNode.attribute("LevelMax").as_int(15);
			bonusItem.OptionMin = bonusNode.attribute("Option").as_int(0);
			bonusItem.ExlOptionCount = bonusNode.attribute("ExlOptionCount").as_int(0);


			this->m_CustomBonusItems.push_back(bonusItem);

			//LogAdd(LOG_BLACK, "[CustomMix] Loaded BonusRate ItemIndex:%d AddRate:%d", bonusItem.ItemIndex, bonusItem.AddRate);
		}


		// Load Ingredients
		for (pugi::xml_node ingredientNode = mixConfig.child("ReqItemMix"); ingredientNode; ingredientNode = ingredientNode.next_sibling("ReqItemMix"))
		{
			BCUSTOM_IGMUMIX_NGUYENLIEU ingredient;
			ingredient.Index = ingredientNode.attribute("HeadCode").as_int();
			ingredient.ItemIndexMin = ingredientNode.attribute("ItemIndexMin").as_int();
			ingredient.ItemIndexMax = ingredientNode.attribute("ItemIndexMax").as_int();
			ingredient.LevelMin = ingredientNode.attribute("LevelMin").as_int();
			ingredient.LevelMax = ingredientNode.attribute("LevelMax").as_int();
			ingredient.Durability = ingredientNode.attribute("Durability").as_int();
			ingredient.Skill = ingredientNode.attribute("Skill").as_int();
			ingredient.Luck = ingredientNode.attribute("Luck").as_int();
			ingredient.Op = ingredientNode.attribute("Op").as_int();
			ingredient.Exl = ingredientNode.attribute("Exl").as_int();
			ingredient.Item380 = ingredientNode.attribute("Item380").as_int();
			ingredient.Set = ingredientNode.attribute("Set").as_int();
			ingredient.Harmory = ingredientNode.attribute("Harmory").as_int();
			ingredient.Socket = ingredientNode.attribute("Socket").as_int();
			ingredient.Count = ingredientNode.attribute("Count").as_int();
			ingredient.GetEXL = ingredientNode.attribute("GetEXL").as_int();
			ingredient.GetLevel = ingredientNode.attribute("GetLevel").as_int();
			ingredient.GetOp = ingredientNode.attribute("GetOp").as_int();
			ingredient.GetSkill = ingredientNode.attribute("GetSkill").as_int();
			ingredient.GetLuck = ingredientNode.attribute("GetLuck").as_int();
			ingredient.GetHarmory = ingredientNode.attribute("GetHarmory").as_int();
			ingredient.GetSet = ingredientNode.attribute("GetSet").as_int();
			ingredient.GetOpSocket = ingredientNode.attribute("GetSocket").as_int();
			ingredient.FailDelItem = ingredientNode.attribute("FailDelItem").as_int();
			ingredient.IsMainItem = ingredientNode.attribute("IsMainItem").as_bool(false);

			m_BDataMixNguyenLieu.push_back(ingredient);
		}

		// Load ResultItem
		for (pugi::xml_node resultNode = mixConfig.child("SuccessItemMix"); resultNode; resultNode = resultNode.next_sibling("SuccessItemMix"))
		{
			BCUSTOM_IGMUMIX_ITEMKETQUA resultItem;
			resultItem.Index = resultNode.attribute("HeadCode").as_int();
			resultItem.ItemIndex = resultNode.attribute("ItemIndex").as_int();
			resultItem.Level = resultNode.attribute("LevelMin").as_int();
			resultItem.LevelMax = resultNode.attribute("LevelMax").as_int();
			resultItem.Skill = resultNode.attribute("Skill").as_int();
			resultItem.Luck = resultNode.attribute("Luck").as_int();
			resultItem.Op = resultNode.attribute("Op").as_int();
			resultItem.Exl = resultNode.attribute("Exl").as_int();
			resultItem.RandomEXL = resultNode.attribute("RandomEXL").as_int();
			resultItem.Set = resultNode.attribute("Set").as_int();
			resultItem.Socket[0] = resultNode.attribute("Socket1").as_int();
			resultItem.Socket[1] = resultNode.attribute("Socket2").as_int();
			resultItem.Socket[2] = resultNode.attribute("Socket3").as_int();
			resultItem.Socket[3] = resultNode.attribute("Socket4").as_int();
			resultItem.Socket[4] = resultNode.attribute("Socket5").as_int();
			resultItem.SuccessRate = resultNode.attribute("SuccessRate").as_int();

			m_BDataMixItemKetQua.push_back(resultItem);
		}
	}

	LogAdd(LOG_BLACK, "[CustomMix] Successfully loaded from XML");
}



bool CIGMUCustomMix::IsCustomBonusRateItem(int ItemIndex)
{
	for (int i = 0; i < this->m_CustomBonusItems.size(); i++)
	{
		if (this->m_CustomBonusItems[i].ItemIndex == ItemIndex)
		{
			/*LogAdd(LOG_BLUE, "[CustomMix][BonusRate] Found Bonus Item: Index=%d, AddRate=%d",
				this->m_CustomBonusItems[i].ItemIndex,
				this->m_CustomBonusItems[i].AddRate);*/
			return true;
		}
	}
	return false;
}

//int CIGMUCustomMix::GetTotalCustomBonusRate(LPOBJ lpObj, int HeadCode)
//{
//	int totalRate = 0;
//
//	for (int n = 0; n < CHAOS_BOX_SIZE; ++n)
//	{
//		if (!lpObj->ChaosBox[n].IsItem())
//			continue; // Bỏ qua slot trống
//
//		for (int i = 0; i < this->m_CustomBonusItems.size(); ++i)
//		{
//			CustomMixBonusRateItem& bonusItem = this->m_CustomBonusItems[i];
//
//			// ✅ Kiểm tra HeadCode trước
//			if (bonusItem.HeadCode != -1 && bonusItem.HeadCode != HeadCode)
//				continue;
//
//			// Kiểm tra ItemIndex
//			if (lpObj->ChaosBox[n].m_Index != bonusItem.ItemIndex)
//				continue;
//
//			// LevelMin / Max
//			if (bonusItem.LevelMin != -1 && lpObj->ChaosBox[n].m_Level < bonusItem.LevelMin)
//				continue;
//			if (bonusItem.LevelMax != -1 && lpObj->ChaosBox[n].m_Level > bonusItem.LevelMax)
//				continue;
//
//
//			// OptionMin
//			if (bonusItem.OptionMin != -1 && lpObj->ChaosBox[n].m_Option3 < bonusItem.OptionMin)
//				continue;
//
//			// ExlOptionCount
//			int currentExlCount = gIGMUCustomMix.getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption);
//
//			if (bonusItem.ExlOptionCount != 0)
//			{
//				if (bonusItem.ExlOptionCount > 100)
//				{
//					int requiredExlCount = bonusItem.ExlOptionCount - 100;
//					if (currentExlCount < requiredExlCount)
//					{
//
//						/*LogAdd(LOG_BLUE, "[CustomMix][BonusRate] Skip: ExlCount %d < Required %d for ItemIndex %d",
//							currentExlCount, requiredExlCount, lpObj->ChaosBox[n].m_Index);*/
//
//						continue;
//					}
//				}
//				else if (bonusItem.ExlOptionCount <= 63)
//				{
//					if (bonusItem.ExlOptionCount != lpObj->ChaosBox[n].m_NewOption)
//					{
//
//						/*LogAdd(LOG_BLUE, "[CustomMix][BonusRate] Skip: Exact Exl %d != %d for ItemIndex %d",
//							lpObj->ChaosBox[n].m_NewOption, bonusItem.ExlOptionCount, lpObj->ChaosBox[n].m_Index);*/
//
//						continue;
//					}
//				}
//			}
//
//			// ✅ Chỉ cộng AddRate khi TẤT CẢ điều kiện đạt
//			totalRate += bonusItem.AddRate;
//
//			/*LogAdd(LOG_BLUE, "[CustomMix][BonusRate] [Account:%s][Name:%s] Added BonusRate: +%d from ItemIndex %d (Level: %d, Option: %d, ExlCount: %d, CurrentTotal: %d)",
//				lpObj->Account, lpObj->Name, bonusItem.AddRate, lpObj->ChaosBox[n].m_Index,
//				lpObj->ChaosBox[n].m_Level, lpObj->ChaosBox[n].m_Option1, currentExlCount, totalRate);*/
//
//		}
//	}
//
//	//LogAdd(LOG_BLUE, "[CustomMix][BonusRate] [%s][%s] Total Custom Bonus Rate: %d",
//	//	lpObj->Account,
//	//	lpObj->Name,
//	//	totalRate);
//
//	return totalRate;
//}

int CIGMUCustomMix::GetTotalCustomBonusRate(LPOBJ lpObj, int HeadCode)
{
	int totalRate = 0;
	if (m_CustomBonusItems.empty()) return 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; ++n)
	{
		if (!lpObj->ChaosBox[n].IsItem()) continue;

		int itemCode = lpObj->ChaosBox[n].m_Index;

		for (size_t i = 0; i < m_CustomBonusItems.size(); ++i)
		{
			CustomMixBonusRateItem* pBonus = &m_CustomBonusItems[i];

			if (pBonus->HeadCode != -1 && pBonus->HeadCode != HeadCode) continue;

			int configItemCode = pBonus->ItemIndex;

			if (itemCode != configItemCode) continue;

			// Check điều kiện phức tạp
			if (pBonus->LevelMin != -1 && lpObj->ChaosBox[n].m_Level < pBonus->LevelMin) continue;
			if (pBonus->LevelMax != -1 && lpObj->ChaosBox[n].m_Level > pBonus->LevelMax) continue;
			if (pBonus->OptionMin > 0 && lpObj->ChaosBox[n].m_Option3 < pBonus->OptionMin) continue;

			int currentExlCount = getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption);
			if (pBonus->ExlOptionCount > 100)
			{
				if (currentExlCount < (pBonus->ExlOptionCount - 100)) continue;
			}
			else if (pBonus->ExlOptionCount > 0 && pBonus->ExlOptionCount <= 63)
			{
				if (pBonus->ExlOptionCount != lpObj->ChaosBox[n].m_NewOption) continue;
			}

			totalRate += pBonus->AddRate;
			gLog.Output(LOG_CHAOS_MIX, "[CustomMix][Bonus] +%d%% từ %s (Lv:%d, Opt:%d, Exl:%d)",
				pBonus->AddRate, gItemManager.GetItemName(itemCode),
				lpObj->ChaosBox[n].m_Level, lpObj->ChaosBox[n].m_Option3, currentExlCount);
			break;
		}
	}
	return totalRate;
}

int CIGMUCustomMix::GetTotalTalismanRate(LPOBJ lpObj)
{
	int addRate = 0;
	for (int i = 0; i < CHAOS_BOX_SIZE; i++)
	{
		if (lpObj->ChaosBox[i].IsItem() && lpObj->ChaosBox[i].m_Index == GET_ITEM(14, 53))
		{
			addRate += (int)lpObj->ChaosBox[i].m_Durability;
		}
	}
	if (addRate > MAX_TALISMAN_OF_LUCK)
	{
		addRate = MAX_TALISMAN_OF_LUCK;
	}
	return addRate;
}

void CIGMUCustomMix::SendInfoCustomMix(int aIndex, int IndexMix)
{
	if (gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	/*if (gObj[aIndex].Map == 107 || gObj[aIndex].Map == 109)
	{
		return;
	}*/

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0*/)
	{
		return;
	}

	int TalismanAddRate = this->GetTotalTalismanRate(&gObj[aIndex]);
	int CustomBonusRate = this->GetTotalCustomBonusRate(&gObj[aIndex], IndexMix);

	BYTE send[8192];

	PMSG_BCUSTOM_IGMUMIX_INFO pMsg = { 0 };
	// ---
	pMsg.header.set(0xD3, 0x71, 0);

	int size = sizeof(pMsg);


	pMsg.count = 0;

	pMsg.Index = IndexMix;

	std::map<int, BCUSTOM_IGMUMIX>::iterator it = this->m_BData_Mix.find(IndexMix);
	std::map<int, BCUSTOM_IGMUMIX_INFO>::iterator itInfo = this->m_BData_Mix_Info.find(IndexMix);
	std::vector<BCUSTOM_IGMUMIX_NGUYENLIEU>::iterator iter;


	if (IndexMix == -1) goto SendClearInfo;


	if (it == this->m_BData_Mix.end())
	{
		LogAdd(LOG_RED, "Khong co du lieu indexmix %d", IndexMix);
		return;
	}

	pMsg.Index = IndexMix;
	pMsg.MixMoney = it->second.MixMoney;
	pMsg.MixRate = it->second.MixRate[gObj[aIndex].AccountLevel]
	/*	+ ((TalismanAddRate > 0) ? TalismanAddRate : 0)*/
		+ ((CustomBonusRate > 0) ? CustomBonusRate : 0);

	/*LogAdd(LOG_BLUE, "[CustomMix][RateSend] [%s][%s] BaseRate=%d, TalismanRate=%d, CustomBonusRate=%d, FinalMixRate=%d",
		gObj[aIndex].Account, gObj[aIndex].Name,
		it->second.MixRate[gObj[aIndex].AccountLevel],
		TalismanAddRate,
		CustomBonusRate,
		pMsg.MixRate);*/

	if (itInfo == this->m_BData_Mix_Info.end())
	{
		LogAdd(LOG_RED, "Khong co du lieu info indexmix %d", IndexMix);
		return;
	}
	pMsg.Name1 = itInfo->second.Name1;
	pMsg.Name2 = itInfo->second.Name2;
	pMsg.Name3 = itInfo->second.Name3;
	pMsg.Des1 = itInfo->second.Des1;
	pMsg.Des2 = itInfo->second.Des2;
	pMsg.Des3 = itInfo->second.Des3;
	pMsg.Advice1 = itInfo->second.Advice1;
	pMsg.Advice2 = itInfo->second.Advice2;
	pMsg.Advice3 = itInfo->second.Advice3;




	for (iter = m_BDataMixNguyenLieu.begin(); iter != m_BDataMixNguyenLieu.end(); ++iter)
	{
		if (iter->Index != IndexMix) continue;

		BCUSTOM_IGMUMIX_NGUYENLIEU info;
		memset(&info, 0, sizeof(info));
		info.Index = iter->Index;
		info.ItemIndexMin = iter->ItemIndexMin;
		info.ItemIndexMax = iter->ItemIndexMax;
		info.LevelMin = iter->LevelMin;
		info.LevelMax = iter->LevelMax;
		info.Durability = iter->Durability;
		info.Skill = iter->Skill;
		info.Luck = iter->Luck;
		info.Op = iter->Op;
		info.Exl = iter->Exl;
		info.Item380 = iter->Item380;
		info.Set = iter->Set;
		info.Harmory = iter->Harmory;
		info.Socket = iter->Socket;
		info.Count = iter->Count;
		info.FailDelItem = iter->FailDelItem;

		if ((size + sizeof(info)) > 8192) break;
		
		pMsg.count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}


SendClearInfo:

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
#if (IGMU_CUSTOMMIXINFO)
	gObj[aIndex].CustomIndexMix = IndexMix;
#endif
	//LogAdd(LOG_RED, "SendInfoCustomMix %d -> %s", IndexMix, gObj[aIndex].Name);

}
int CIGMUCustomMix::getNumberOfExcOptions(int checksum)
{
	int optionscount = 0;
	int ExcOrgArr[6];

	ExcOrgArr[0] = 1;
	ExcOrgArr[1] = 2;
	ExcOrgArr[2] = 4;
	ExcOrgArr[3] = 8;
	ExcOrgArr[4] = 16;
	ExcOrgArr[5] = 32;

	if (checksum > 0)
	{
		for (int i = 0; i < 6; i++)
		{
			int and_val = checksum & ExcOrgArr[i];
			if (and_val != 0)
				optionscount += 1;
		}
	}

	return optionscount;
}
int CIGMUCustomMix::GetChaoMixItemCount(LPOBJ lpObj, int IndexMin, int IndexMax, int MinLevel, int MaxLevel, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl, int Need380, int NeedAnc, int NeedHarmory, int NeedSocket, int Durability) // OK
{
	int count = 0;

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() != 0)
		{
			if (lpObj->ChaosBox[n].m_Index < IndexMin || lpObj->ChaosBox[n].m_Index > IndexMax)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  1");
				continue;
			}
			if (MinLevel != 0 && MinLevel > lpObj->ChaosBox[n].m_Level)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  2 %d", lpObj->ChaosBox[n].m_Index);
				continue;
			}
			
			//if (MaxLevel != 0 && lpObj->ChaosBox[n].m_Level >  MaxLevel)
			//{
			//	//LogAdd(LOG_RED, "[GetTraderItemCount]  2 %d", lpObj->ChaosBox[n].m_Index);
			//	continue;
			//}

			if (Durability != 0 && lpObj->ChaosBox[n].m_Durability < Durability)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  2 %d", lpObj->ChaosBox[n].m_Index);
				continue;
			}
			if (MinOpt > 0 && MinOpt > lpObj->ChaosBox[n].m_Option3)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  3");
				continue;
			}
			if (NeedSkill != 0 && !lpObj->ChaosBox[n].m_Option1)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  4");
				continue;
			}
			if (NeedLuck != 0 && !lpObj->ChaosBox[n].m_Option2)
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  5");
				continue;
			}
			if (NeedExl != 0)
			{
				if (NeedExl > 100)
				{
					int CountExl = (NeedExl - 100);
					if (CountExl > getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption))
					{
						//LogAdd(LOG_RED, "[Check Exl ]  Item %d %d <> %d", lpObj->ChaosBox[n].m_Index, CountExl , getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption));
						continue;
					}
				}
				else if (NeedExl <= 63)
				{
					if (NeedExl != lpObj->ChaosBox[n].m_NewOption)
					{
						continue;
					}
				}
			}
			if (NeedHarmory != 0 && !lpObj->ChaosBox[n].IsJewelOfHarmonyItem())
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  6");
				continue;
			}
			if (Need380 != 0 && !lpObj->ChaosBox[n].Is380Item())
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  6");
				continue;
			}
			// Check Set Item theo kiểu ChaosBox gốc
			if (NeedAnc != 0)
			{
				if (lpObj->ChaosBox[n].IsSetItem() == 0) // Không phải Set Item
				{
					continue;
				}
				// Không phân biệt loại Set 1 hay Set 2, miễn là Set item
			}


			//if (NeedAnc != 0 && !lpObj->ChaosBox[n].IsSetItem())
			//{
			//	//LogAdd(LOG_RED, "[GetTraderItemCount]  7");
			//	continue;
			//}
			if (NeedSocket != 0 && !lpObj->ChaosBox[n].IsSocketItem())
			{
				//LogAdd(LOG_RED, "[GetTraderItemCount]  7");
				continue;
			}
			count += 1;

		}
	}

	return count;
}

int CIGMUCustomMix::GetSizeNguyenLieu(int IndexMix)
{
	int SizeOut = 0;
	for (int i = 0; i < this->m_BDataMixNguyenLieu.size(); i++)
	{
		if (IndexMix != this->m_BDataMixNguyenLieu[i].Index) continue;

		SizeOut++;

	}
	return SizeOut;
}
int CIGMUCustomMix::CheckItemMixForIndex(LPOBJ lpObj, int IndexMix)
{
	int GetMixNumber = -1;
	bool IsItemCheck = true;
	bool updatedStore = false; // ngăn overwrite store nhiều lần

	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (!IsItemCheck) continue;

		//==TalismanOfLuck + Dynamic Bonus Item
		if (lpObj->ChaosBox[n].m_Index == GET_ITEM(14, 53) || this->IsCustomBonusRateItem(lpObj->ChaosBox[n].m_Index))
		{
			continue;
		}

		if (lpObj->ChaosBox[n].IsItem() != 0)
		{
			for (int i = 0; i < this->m_BDataMixNguyenLieu.size(); i++)
			{
				// Chỉ kiểm tra HeadCode nếu IndexMix đã được xác định
				if (IndexMix != -1 && this->m_BDataMixNguyenLieu[i].Index != IndexMix) continue;
				if (GetMixNumber != -1 && GetMixNumber != this->m_BDataMixNguyenLieu[i].Index) continue;

				if (lpObj->ChaosBox[n].m_Index < this->m_BDataMixNguyenLieu[i].ItemIndexMin || lpObj->ChaosBox[n].m_Index > this->m_BDataMixNguyenLieu[i].ItemIndexMax)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 1");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (lpObj->ChaosBox[n].m_Level < this->m_BDataMixNguyenLieu[i].LevelMin || lpObj->ChaosBox[n].m_Level > this->m_BDataMixNguyenLieu[i].LevelMax)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex Level %d - Item %d", this->m_BDataMixNguyenLieu[i].Level, lpObj->ChaosBox[n].m_Level);
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Durability != 0 && this->m_BDataMixNguyenLieu[i].Durability != lpObj->ChaosBox[n].m_Durability)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex Durability %d - Item %d", this->m_BDataMixNguyenLieu[i].Durability, lpObj->ChaosBox[n].m_Durability);
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Op != 0 && this->m_BDataMixNguyenLieu[i].Op > lpObj->ChaosBox[n].m_Option3)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 3");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Skill != 0 && !lpObj->ChaosBox[n].m_Option1)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 4");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Luck != 0 && !lpObj->ChaosBox[n].m_Option2)
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 5");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				
				if (this->m_BDataMixNguyenLieu[i].Exl != 0 && this->m_BDataMixNguyenLieu[i].Exl < getNumberOfExcOptions(lpObj->ChaosBox[n].m_NewOption))
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 6");

					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Harmory != 0 && !lpObj->ChaosBox[n].IsJewelOfHarmonyItem())
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 7");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Item380 != 0 && !lpObj->ChaosBox[n].Is380Item())
				{
					//LogAdd(LOG_RED, "CheckItemMixForIndex 8");
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Set != 0 && !lpObj->ChaosBox[n].IsSetItem())
				{
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				if (this->m_BDataMixNguyenLieu[i].Socket != 0 && !lpObj->ChaosBox[n].IsSocketItem())
				{
					if (GetMixNumber != -1)
					{
						goto SetIndexMix;
					}
					continue;
				}
				


				int ResultLevel = 0;
				int ResultSkill = 0;
				int ResultLuck = 0;
				int ResultOp = 0;
				int ResultExl = 0;
				int ResultSet = 0;
				int LevelMax = 0;
				int j;

				for (j = 0; j < this->m_BDataMixItemKetQua.size(); j++)
				{
					if (this->m_BDataMixItemKetQua[j].Index == this->m_BDataMixNguyenLieu[i].Index)
					{
						ResultLevel = this->m_BDataMixItemKetQua[j].Level;

						LevelMax = this->m_BDataMixItemKetQua[j].LevelMax;

						if (LevelMax > ResultLevel) {
							ResultLevel = ResultLevel + (GetLargeRand() % (LevelMax - ResultLevel + 1));
						}
						ResultSkill = this->m_BDataMixItemKetQua[j].Skill;
						ResultLuck = this->m_BDataMixItemKetQua[j].Luck;
						ResultOp = this->m_BDataMixItemKetQua[j].Op;
						ResultExl = this->m_BDataMixItemKetQua[j].Exl;
						ResultSet = this->m_BDataMixItemKetQua[j].Set;
						break;
					}
				}

				if (!updatedStore) // chỉ update store duy nhất 1 lần
				{
					GetMixNumber = this->m_BDataMixNguyenLieu[i].Index;
					CUSTOM_MIX_OPTION_STORE& store = this->m_MixOptionStore[GetMixNumber];

					store.GetOpEXL = (this->m_BDataMixNguyenLieu[i].GetEXL != 0) ? lpObj->ChaosBox[n].m_NewOption : ResultExl;
					store.GetOpLevel = (this->m_BDataMixNguyenLieu[i].GetLevel != 0) ? lpObj->ChaosBox[n].m_Level : ResultLevel;
					store.GetOpSkill = (this->m_BDataMixNguyenLieu[i].GetSkill != 0) ? lpObj->ChaosBox[n].m_Option1 : ResultSkill;
					store.GetOpLuck = (this->m_BDataMixNguyenLieu[i].GetLuck != 0) ? lpObj->ChaosBox[n].m_Option2 : ResultLuck;
					store.GetOption = (this->m_BDataMixNguyenLieu[i].GetOp != 0) ? lpObj->ChaosBox[n].m_Option3 : ResultOp;
					store.GetOpSet = (this->m_BDataMixNguyenLieu[i].GetSet != 0) ? lpObj->ChaosBox[n].m_SetOption : ResultSet;
					store.GetOpHarmory = (this->m_BDataMixNguyenLieu[i].GetHarmory != 0) ? lpObj->ChaosBox[n].m_JewelOfHarmonyOption : 0;
					store.GetOpLock = lpObj->ChaosBox[n].m_IsLockItem ? true : false;

					/*LogAdd(LOG_BLUE, "[CustomMix] HeadCode %d Loaded: Exl=%d Lv=%d Skill=%d Luck=%d Opt=%d Set=%d Har=%d Lock=%d",
						GetMixNumber, store.GetOpEXL, store.GetOpLevel, store.GetOpSkill,
						store.GetOpLuck, store.GetOption, store.GetOpSet, store.GetOpHarmory, store.GetOpLock);*/

				/*	LogAdd(LOG_BLUE, "[CustomMix] HeadCode %d Loaded: Exl=%d Lv=%d Skill=%d Luck=%d Opt=%d Set=%d Har=%d Lock=%d",
						GetMixNumber, lpObj->ChaosBox[n].m_NewOption, lpObj->ChaosBox[n].m_Level, lpObj->ChaosBox[n].m_Option1,
						lpObj->ChaosBox[n].m_Option2, lpObj->ChaosBox[n].m_Option3, lpObj->ChaosBox[n].m_SetOption, lpObj->ChaosBox[n].m_JewelOfHarmonyOption, lpObj->ChaosBox[n].m_IsLockItem);*/

					updatedStore = true; // đánh dấu đã update
				}

	
				break;

		SetIndexMix:
				if ((i + 1) < this->m_BDataMixNguyenLieu.size())
				{
					GetMixNumber = this->m_BDataMixNguyenLieu[i+1].Index;
				}
				else
				{
					GetMixNumber = -1;
				}
				//LogAdd(LOG_RED, "2 SetIndexMix %d", GetMixNumber);

			}

			if (GetMixNumber == -1)
				IsItemCheck = false;
		}

	}

	return GetMixNumber;

}

void CIGMUCustomMix::GetSendInfoMix(LPOBJ lpObj)
{
	int GetCustomIndexMix = this->CheckItemMixForIndex(lpObj, lpObj->CustomIndexMix);

	int currentTalismanRate = this->GetTotalTalismanRate(lpObj);
	int currentCustomBonusRate = this->GetTotalCustomBonusRate(lpObj, lpObj->CustomIndexMix); // LẤY BONUS RATE CUSTOM

	// Nếu có sự thay đổi IndexMix hoặc thay đổi Talisman/BonusRate thì gửi lại thông tin mix
	if (GetCustomIndexMix != lpObj->CustomIndexMix ||
		lpObj->m_LastHasTalisman != currentTalismanRate ||
		lpObj->m_LastCustomBonusRate != currentCustomBonusRate)
	{
		this->SendInfoCustomMix(lpObj->Index, GetCustomIndexMix);
		lpObj->CustomIndexMix = GetCustomIndexMix; // đồng bộ lại tránh sai lệch

		/*LogAdd(LOG_BLUE, "[CustomMix][InfoUpdate] [%s][%s] Update Info: IndexMix=%d, TalismanRate=%d, CustomBonusRate=%d",
			lpObj->Account, lpObj->Name, GetCustomIndexMix, currentTalismanRate, currentCustomBonusRate);*/
	}

	lpObj->m_LastHasTalisman = currentTalismanRate;
	lpObj->m_LastCustomBonusRate = currentCustomBonusRate; // LƯU ĐỂ TRACK TIẾP
}

BCUSTOM_IGMUMIX* CIGMUCustomMix::BGetCustomMix(int IndexMix)
{

	BCUSTOM_IGMUMIX* value;

	std::map<int, BCUSTOM_IGMUMIX>::iterator it = this->m_BData_Mix.find(IndexMix);

	if (it != this->m_BData_Mix.end())
	{
		value = &it->second;

		return value;
	}

	return 0;
}


//CRandomManager CIGMUCustomMix::BRandomManager(int IndexMix)
//{
//	CRandomManager RandomManager;
//
//	for (int n = 0 ; n < this->m_BDataMixItemKetQua.size(); n++)
//	{
//		if (IndexMix != this->m_BDataMixItemKetQua[n].Index) continue;
//
//		RandomManager.AddElement(n, 1);
//	}
//
//	return RandomManager;
//}

CRandomManager CIGMUCustomMix::BRandomManager(int IndexMix)
{
	CRandomManager RandomManager;

	for (int n = 0; n < this->m_BDataMixItemKetQua.size(); n++)
	{
		if (this->m_BDataMixItemKetQua[n].Index != IndexMix)
			continue;

		int rate = this->m_BDataMixItemKetQua[n].SuccessRate;

		// Nếu chưa có config SuccessRate thì mặc định = 1
		if (rate <= 0)
			rate = 1;

		RandomManager.AddElement(n, rate);
	}

	return RandomManager;
}

int CIGMUCustomMix::GetFailDelItem(int ItemIndex,int IndexMix)
{

	for (int n = 0; n < this->m_BDataMixNguyenLieu.size(); n++)
	{
		if (IndexMix != this->m_BDataMixNguyenLieu[n].Index) continue;
		if (this->m_BDataMixNguyenLieu[n].ItemIndexMin > ItemIndex || ItemIndex > this->m_BDataMixNguyenLieu[n].ItemIndexMax)
		{
			//LogAdd(LOG_RED, "[GetTraderItemCount]  1");
			continue;
		}
		return this->m_BDataMixNguyenLieu[n].FailDelItem;
	}


	return 1;
}

//---
CUSTOM_IGMUMIX* CIGMUCustomMix::GetCustomMix(int IndexMix){

	CUSTOM_IGMUMIX* value;

	std::map<int, CUSTOM_IGMUMIX>::iterator it = this->m_Data_Mix.find(IndexMix);

	if(it != this->m_Data_Mix.end())
	{
		value = &it->second;

		return value;
	}

	return 0;
}

bool CIGMUCustomMix::istItemBagMix(int IndexMix, CItem boxItem){
	
	for(std::map<int,CUSTOMIGMU_BAG_MIX>::iterator it = this->m_Data_Bag.begin();it != this->m_Data_Bag.end();it++)
	{
		if(it->second.m_Index == IndexMix && it->second.m_ItemMix == boxItem.m_Index
			&& it->second.m_ItemLevel == boxItem.m_Level)
		{
			return true;
		}
	}

	return false;
}
//--
bool CIGMUCustomMix::istItemMix(int IndexMix, int group, CItem boxItem){

	for(std::map<int, CUSTOMIGMU_ITEM_MIX>::iterator it = this->m_Data_Item.begin(); it != this->m_Data_Item.end(); it++)
	{
		if(it->second.m_Index == IndexMix && it->second.m_Group == group && boxItem.m_Index >= it->second.m_ItemIndexMin && boxItem.m_Index <= it->second.m_ItemIndexMax)
		{

			if(it->second.m_ItemLevel != -1 && it->second.m_SetACC != 0)
			{
				if(boxItem.m_Level < it->second.m_ItemLevel)
				{
					return false;
				}
			}

			if(it->second.m_Skill != -1 && it->second.m_SetACC != 0)
			{
				if(it->second.m_Skill != boxItem.m_Option1)
				{
					return false;
				}
			}

			if(it->second.m_Luck != -1 && it->second.m_SetACC != 0)
			{
				if(it->second.m_Luck != boxItem.m_Option2)
				{
					return false;
				}
			}
			if(it->second.m_Opcion != -1 && it->second.m_SetACC != 0)
			{
				if(it->second.m_Opcion > boxItem.m_Option3)
				{
					return false;
				}
			}

			if(it->second.m_Excelent != -1 && it->second.m_SetACC != 0)
			{
				if(it->second.m_Excelent != boxItem.m_NewOption)
				{
					return false;
				}
			}

			if(it->second.m_SetACC != -1 && it->second.m_SetACC != 0)
			{
				if(it->second.m_SetACC != boxItem.m_SetOption)
				{
					return false;
				}
			}

			return true;
		}
	}

	return false;
}

int CIGMUCustomMix::GetCountItemBagMix(int IndexMix){

	int itemcount = 0;

	for(std::map<int,CUSTOMIGMU_BAG_MIX>::iterator it = this->m_Data_Bag.begin();it != this->m_Data_Bag.end();it++)
	{
		if( it->second.m_Index == IndexMix )
		{
			itemcount += it->second.m_Count;
		}
	}
	return itemcount;
}

int CIGMUCustomMix::GetCountItemMix(int IndexMix,int Group){

	int itemcount = 0;

	for(std::map<int,CUSTOMIGMU_ITEM_MIX>::iterator it = this->m_Data_Item.begin();it != this->m_Data_Item.end();it++)
	{
		if(it->second.m_Index == IndexMix && it->second.m_Group == Group)
		{
			itemcount += it->second.m_Count;
		}	
	}

	return itemcount;
}

CRandomManager CIGMUCustomMix::RandomManager(int IndexMix, int group)
{
	CRandomManager RandomManager;

	std::map<int, CUSTOMIGMU_ITEM_MIX_RESULT>::iterator it = this->DataResult[IndexMix].m_DataResult.find(group);

	if(it != this->DataResult[IndexMix].m_DataResult.end())
	{
		for(int n = it->second.m_ItemIndexMin; n <= it->second.m_ItemIndexMax ; n++)
		{

			RandomManager.AddElement(n, 1);
		}
	}
			
	return RandomManager;
}
//---
CUSTOMIGMU_ITEM_MIX_RESULT* CIGMUCustomMix::GetItemResult(int IndexMix, int group, int ItemIndex)
{
	std::map<int, CUSTOMIGMU_ITEM_MIX_RESULT>::iterator it = this->DataResult[IndexMix].m_DataResult.find(group);

	if(it != this->DataResult[IndexMix].m_DataResult.end())
	{
		if(ItemIndex >= it->second.m_ItemIndexMin && ItemIndex <= it->second.m_ItemIndexMax)
		{
			return &it->second;
		}
	}

	return 0;
}
#endif