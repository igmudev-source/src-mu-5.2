#include "stdafx.h"
#if(CustomTrader_Mix)
#include "IGMU_CustomTraderMix.h"
#include "DSProtocol.h"
#include "EffectManager.h"
#include "Map.h"
#include "MemScript.h"
#include "Notice.h"
#include "Util.h"
#include "ItemOptionRate.h"
#include "ObjectManager.h"
#include "Trade.h"
#include "Message.h"
#include "RandomManager.h"
#include "Log.h"
#include "ItemLevel.h"
#include "MonsterSetBase.h"
#include "MapServerManager.h"
#include "UserPanel.h"
#include "Monster.h"
#include "InventoryLock.h"

CBCustomTraderMix gCustomTraderMix;

CBCustomTraderMix::CBCustomTraderMix()
{
	this->Enable = 0;
	this->mNPCData = new NPC_DATA2;
	this->aIndexBotTrader = -1;
}

CBCustomTraderMix::~CBCustomTraderMix()
{

}


void CBCustomTraderMix::LoadFileXML(char* FilePath)
{
	this->Enable = 0;
	this->SaveLog = 0;
	this->mNPCData->Clear();
	this->mMixGroupData.clear();
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	//--
	pugi::xml_node oTraderMixSystem = file.child("TraderMixSystem");
	this->Enable = oTraderMixSystem.attribute("Enable").as_int();
	this->SaveLog = oTraderMixSystem.attribute("SaveLog").as_int();

	//= Mess Load
	pugi::xml_node Message = oTraderMixSystem.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_TRADERMIX info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_TRADERMIX>(info.Index, info));
	}
	//= Config NPC
	pugi::xml_node EventConfigNPC = oTraderMixSystem.child("NPC");
	this->mNPCData->NPCClass = EventConfigNPC.attribute("NPCClass").as_int();
	this->mNPCData->NPCMap = EventConfigNPC.attribute("NPCMap").as_int();
	this->mNPCData->NPCX = EventConfigNPC.attribute("NPCX").as_int();
	this->mNPCData->NPCY = EventConfigNPC.attribute("NPCY").as_int();
	this->mNPCData->NPCDir = EventConfigNPC.attribute("NPCDir").as_int();

	//=== Load Data
	int mIndex = 0;
	for (pugi::xml_node GroupMix = oTraderMixSystem.child("GroupMix"); GroupMix; GroupMix = GroupMix.next_sibling())
	{
		MIXGROUP_DATA_TRADEMIX infoGroupMix;

		infoGroupMix.Index = mIndex++;
		infoGroupMix.MixIndex = GroupMix.attribute("MixIndex").as_int();
		strncpy_s(infoGroupMix.Name, GroupMix.attribute("Name").as_string(), sizeof(infoGroupMix.Name));
		infoGroupMix.Rate = GroupMix.attribute("Rate").as_int();
		infoGroupMix.ZenMix = GroupMix.attribute("ZenMix").as_int();
		infoGroupMix.WCMix = GroupMix.attribute("WCMix").as_int();
		infoGroupMix.WPMix = GroupMix.attribute("WPMix").as_int();
		infoGroupMix.GPMix = GroupMix.attribute("GPMix").as_int();
		//==
		infoGroupMix.ItemDown = 0;
		infoGroupMix.ItemSlot = -1;
		infoGroupMix.m_Slot = -1;
		infoGroupMix.GetOpExc = 0;
		infoGroupMix.GetOpSkill = 0;
		infoGroupMix.GetOpLuck = 0;
		infoGroupMix.GetOpLife = 0;
		infoGroupMix.GetOpAnc = 0;
		infoGroupMix.GetLevelItem = 0;
		infoGroupMix.GetSocketItem = 0;
		FillMemory(&infoGroupMix.mSocketItem, 0, sizeof(infoGroupMix.mSocketItem));
		infoGroupMix.GetOpHamorny = 0;
		//==Data Req
		infoGroupMix.mReqItemMix.clear();
		pugi::xml_node ReqItemMix = GroupMix.child("ReqItemMix");
		for (pugi::xml_node ItemReq = ReqItemMix.child("Item"); ItemReq; ItemReq = ItemReq.next_sibling())
		{
			REQITEMMIX_DATA_TRADEMIX infoReq;
			infoReq.SubMix = ItemReq.attribute("SubMix").as_int();
			infoReq.IndexItem = ItemReq.attribute("IndexItem").as_int();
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
			//==
			infoReq.ItemSlot = ItemReq.attribute("itemslot").as_int(0); //=1 neu muon khong mat item goc
			infoReq.getExcOpt = ItemReq.attribute("getExcOpt").as_int(0); //Lay Opt Exc cua Item Goc
			infoReq.getSkillOpt = ItemReq.attribute("getSkillOpt").as_int(0); //Lay Opt Skill cua Item Goc
			infoReq.getLuckOpt = ItemReq.attribute("getLuckOpt").as_int(0); //Lay Opt Luck cua Item Goc
			infoReq.getLifeOpt = ItemReq.attribute("getLifeOpt").as_int(0); //Lay Opt life cua Item Goc
			infoReq.getAncOpt = ItemReq.attribute("getAncOpt").as_int(0); //Lay Opt Than cua Item Goc
			infoReq.getLevel = ItemReq.attribute("getLevel").as_int(0); //Lay getLevel cua Item Goc
			infoReq.getSocket = ItemReq.attribute("getSocket").as_int(0); //Lay getSocket cua Item Goc
			infoReq.getHarmony = ItemReq.attribute("getHarmony").as_int(0); //Lay getSocket cua Item Goc
			//===
			infoGroupMix.mReqItemMix.push_back(infoReq);
		}
		//==Data Success
		infoGroupMix.mSuccessItemMix.clear();
		pugi::xml_node SuccessItemMix = GroupMix.child("SuccessItemMix");
		for (pugi::xml_node ItemSuccess = SuccessItemMix.child("Item"); ItemSuccess; ItemSuccess = ItemSuccess.next_sibling())
		{
			SUCCESSMIX_DATA_TRADEMIX infoSuccess;
			infoSuccess.SubMix = ItemSuccess.attribute("SubMix").as_int();
			infoSuccess.IndexItem = ItemSuccess.attribute("IndexItem").as_int();
			infoSuccess.Dur = ItemSuccess.attribute("Dur").as_int();
			infoSuccess.Time = ItemSuccess.attribute("Time").as_int();
			infoSuccess.Level = ItemSuccess.attribute("Level").as_int();
			infoSuccess.Exc = ItemSuccess.attribute("Exc").as_int();
			infoSuccess.RateLevel = ItemSuccess.attribute("RateLevel").as_int();
			infoSuccess.RateSkill = ItemSuccess.attribute("RateSkill").as_int();
			infoSuccess.RateLuck = ItemSuccess.attribute("RateLuck").as_int();
			infoSuccess.RateOpt = ItemSuccess.attribute("RateOpt").as_int();
			infoSuccess.RateExc = ItemSuccess.attribute("RateExc").as_int();
			infoSuccess.RateSet = ItemSuccess.attribute("RateSet").as_int();
			infoSuccess.RateSocket = ItemSuccess.attribute("RateSocket").as_int();
			infoSuccess.SuccessRate = ItemSuccess.attribute("SuccessRate").as_int();
			infoGroupMix.mSuccessItemMix.push_back(infoSuccess);
		}
		this->mMixGroupData.insert(std::pair<int, MIXGROUP_DATA_TRADEMIX>(infoGroupMix.MixIndex, infoGroupMix));
	}

	LogAdd(LOG_BLUE, "[TraderMixSystem] Load OK Enable = %d", this->Enable);
}

char* CBCustomTraderMix::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_TRADERMIX>::iterator it = this->m_MessageInfoBP.find(index);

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
BOOL CBCustomTraderMix::IsInTrade(int aIndex)
{
	if (gObj[aIndex].TargetNumber == this->aIndexBotTrader)
		return 1;
	else
		return 0;
}
void CBCustomTraderMix::TradeCancel(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_TRADE || lpObj->Interface.state == 0)
	{
		return;
	}
	gObjInventoryCommit(aIndex);
	gTrade.ResetTrade(aIndex);
	gTrade.GCTradeResultSend(aIndex, 0);
	lpObj->mMixIndexTrader = -1;
	lpObj->mSubMixIndexTrader = -1;
}
void CBCustomTraderMix::GetOptionItemSlot(LPOBJ lpObj, int Group, int Req) // OK
{
	int count = 0;


	for (int n = 0; n < TRADE_SIZE; n++)
	{
		int reqMin = this->mMixGroupData[Group].mReqItemMix[Req].MinLevel;
		int reqMax = this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel;
		int itLevel = lpObj->Trade[n].m_Level;

		if (lpObj->Trade[n].IsItem() != 0)
		{
			if (lpObj->Trade[n].m_Index != this->mMixGroupData[Group].mReqItemMix[Req].IndexItem)
			{
				continue;
			}
			/*if (this->mMixGroupData[Group].mReqItemMix[Req].MinLevel != 0 && this->mMixGroupData[Group].mReqItemMix[Req].MinLevel > lpObj->Trade[n].m_Level)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel != 0 && this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel < lpObj->Trade[n].m_Level)
			{
				continue;
			}*/
			// Case đặc biệt: cả Min & Max đều 0 -> chỉ chấp nhận level 0
			if (reqMin == 0 && reqMax == 0)
			{
				if (itLevel != 0)
					continue; // loại
			}
			else
			{
				// Các case còn lại giữ quy ước 0 = "không ràng buộc"
				if (reqMin != 0 && itLevel < reqMin)
					continue;

				if (reqMax != 0 && itLevel > reqMax)
					continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].Dur != 0 && this->mMixGroupData[Group].mReqItemMix[Req].Dur < lpObj->Trade[n].m_Durability)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].MinOpt > 0 && this->mMixGroupData[Group].mReqItemMix[Req].MinOpt > lpObj->Trade[n].m_Option3)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill != 0 && !lpObj->Trade[n].m_Option1)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck != 0 && !lpObj->Trade[n].m_Option2)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].NeedExl != 0 && this->mMixGroupData[Group].mReqItemMix[Req].NeedExl < lpObj->Trade[n].m_NewOption)
			{
				continue;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].NeedAnc != 0 && !lpObj->Trade[n].IsSetItem())
			{
				continue;
			}

			if (this->mMixGroupData[Group].mReqItemMix[Req].ItemSlot == 1)
			{
				this->mMixGroupData[Group].ItemDown = 1;
				this->mMixGroupData[Group].ItemSlot = n;
				this->mMixGroupData[Group].m_Slot = lpObj->Trade[n].m_Slot;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].ItemSlot == 2)
			{
				this->mMixGroupData[Group].ItemDown = 2;
				this->mMixGroupData[Group].ItemSlot = n;
				this->mMixGroupData[Group].m_Slot = lpObj->Trade[n].m_Slot;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getExcOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpExc = lpObj->Trade[n].m_NewOption;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getSkillOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpSkill = lpObj->Trade[n].m_Option1;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getLuckOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpLuck = lpObj->Trade[n].m_Option2;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getLifeOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpLife = lpObj->Trade[n].m_Option3;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getAncOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpAnc = lpObj->Trade[n].m_SetOption;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getAncOpt == 1) { //OK

				this->mMixGroupData[Group].GetOpAnc = lpObj->Trade[n].m_SetOption;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getLevel == 1) { //OK

				this->mMixGroupData[Group].GetLevelItem = lpObj->Trade[n].m_Level;
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getSocket == 1)
			{
				this->mMixGroupData[Group].GetSocketItem = 1;

				for (int i = 0; i < 5; i++)
				{
					this->mMixGroupData[Group].mSocketItem[i] = lpObj->Trade[n].m_SocketOption[i];
				}
			}
			if (this->mMixGroupData[Group].mReqItemMix[Req].getHarmony == 1)
			{
				this->mMixGroupData[Group].GetOpHamorny = lpObj->Trade[n].m_JewelOfHarmonyOption;

			}
		}
	}

	return;
}
int CBCustomTraderMix::GetTraderItemCount(LPOBJ lpObj, int index, int MinLevel, int MaxLevel, int Dur, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl, int NeedAnc) // OK
{
	int count = 0;

	for (int n = 0; n < TRADE_SIZE; n++)
	{
		int itLevel = lpObj->Trade[n].m_Level;

		if (lpObj->Trade[n].IsItem() != 0)
		{
			if (lpObj->Trade[n].m_Index != index)
			{
				continue;
			}
			/*if (MinLevel != 0 && MinLevel > lpObj->Trade[n].m_Level)
			{
				continue;
			}
			if (MaxLevel != 0 && lpObj->Trade[n].m_Level > MaxLevel)
			{
				continue;
			}*/

			// Case đặc biệt: cả Min & Max đều 0 -> chỉ chấp nhận level 0
			if (MinLevel == 0 && MaxLevel == 0)
			{
				if (itLevel != 0)
					continue; // loại
			}
			else
			{
				// Các case còn lại giữ quy ước 0 = "không ràng buộc"
				if (MinLevel != 0 && itLevel < MinLevel)
					continue;

				if (MaxLevel != 0 && itLevel > MaxLevel)
					continue;
			}

			if (Dur != 0 && lpObj->Trade[n].m_Durability < Dur)
			{
				continue;
			}
			if (MinOpt > 0 && MinOpt > lpObj->Trade[n].m_Option3)
			{
				continue;
			}
			if (NeedSkill != 0 && !lpObj->Trade[n].m_Option1)
			{
				continue;
			}
			if (NeedLuck != 0 && !lpObj->Trade[n].m_Option2)
			{
				continue;
			}
			if (NeedExl != 0 && !lpObj->Trade[n].m_NewOption)
			{
				continue;
			}
			if (NeedAnc != 0 && !lpObj->Trade[n].IsSetItem())
			{
				continue;
			}

			count += 1;

		}
	}

	return count;
}
int CBCustomTraderMix::GetSizeSubMix(int aIndex, int MixIndex)
{
	if (gObjIsConnected(aIndex) == 0 || gObj[aIndex].mSubMixIndexTrader == -1)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];

	std::map<int, MIXGROUP_DATA_TRADEMIX>::iterator it = this->mMixGroupData.find(MixIndex);
	if (it == this->mMixGroupData.end())
	{
		return 0;
	}
	int SizeSubMix = 0;
	for (std::vector<SUCCESSMIX_DATA_TRADEMIX>::iterator ItemSuccess = it->second.mSuccessItemMix.begin(); ItemSuccess != it->second.mSuccessItemMix.end(); ItemSuccess++)
	{

		if (ItemSuccess->SubMix == lpObj->mSubMixIndexTrader)
		{
			SizeSubMix++;
		}

	}
	return SizeSubMix;
}
void CBCustomTraderMix::ClearCacheOptionSlot(int Group)
{
	this->mMixGroupData[Group].ItemDown = 0;
	this->mMixGroupData[Group].ItemSlot = -1;
	this->mMixGroupData[Group].m_Slot = -1;
	this->mMixGroupData[Group].GetOpExc = 0;
	this->mMixGroupData[Group].GetOpSkill = 0;
	this->mMixGroupData[Group].GetOpLuck = 0;
	this->mMixGroupData[Group].GetOpLife = 0;
	this->mMixGroupData[Group].GetOpAnc = 0;
	this->mMixGroupData[Group].GetLevelItem = 0;
	this->mMixGroupData[Group].GetSocketItem = 0;
	FillMemory(&this->mMixGroupData[Group].mSocketItem, 0, sizeof(this->mMixGroupData[Group].mSocketItem));
	this->mMixGroupData[Group].GetOpHamorny = 0;
}
bool CBCustomTraderMix::ProcessMix(int aIndex, int MixIndex, int Group)
{
	if (gObjIsConnected(aIndex) == 0)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];

	if (gInventoryLock.IsLocked(aIndex))
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Kho đồ đang bị khóa, vui lòng thử lại!");
		return false;
	}

	gInventoryLock.LockTagged(aIndex, "TRADEMIX");


	std::map<int, MIXGROUP_DATA_TRADEMIX>::iterator it = this->mMixGroupData.find(lpObj->mMixIndexTrader);
	if (it == this->mMixGroupData.end())
	{
		return 0;
	}
	//LogAdd(LOG_RED, "Mix Index %d ~ %s Name %d submix", lpObj->mMixIndexTrader, it->second.Name, it->second.mSuccessItemMix, lpObj->mSubMixIndexTrader);
	//===CHeck Coin
	if (lpObj->Money < it->second.ZenMix)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.ZenMix, "Zen");
		return 0;
	}
	if (lpObj->Coin1 < it->second.WCMix)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.WCMix, "WC");
		return 0;
	}
	if (lpObj->Coin2 < it->second.WPMix)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.WPMix, "WP");
		return 0;
	}
	if (lpObj->Coin3 < it->second.GPMix)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->second.GPMix, "GP");
		return 0;
	}

	if (!ValidateMixRate(it->second.Rate))
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Tỉ lệ mix không hợp lệ!");
		return false;
	}
	//== Tru Coin 

	if (it->second.ZenMix > 0)
	{
		lpObj->Money -= it->second.ZenMix;
		GCMoneySend(lpObj->Index, lpObj->Money);
	}

	GDSetCoinSend(lpObj->Index, -(it->second.WCMix>0 ? it->second.WCMix : 0), -(it->second.WPMix > 0 ? it->second.WPMix : 0), -(it->second.GPMix > 0 ? it->second.GPMix : 0), "TruCoinTraderMix");


	srand(static_cast<int>(time(NULL)));
	int random = GetLargeRand() % 100;

	if (this->SaveLog)
	{
		SaveLogTraderMix(lpObj->Index);

	}
	//==Tinh Rate
	if (random <= it->second.Rate)
	{
		//==Make Item List Rate
		CRandomManager RandomManager;
		if (it->second.mSuccessItemMix.size() < 1)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "[1] Khong Co Item Thanh Cong, LH Admin !");
			return 0;
		}
		int GetSize = this->GetSizeSubMix(aIndex, lpObj->mMixIndexTrader);
		int CalcRate = (100000 / (GetSize == 0 ? 100000 : GetSize));

		for (std::vector<SUCCESSMIX_DATA_TRADEMIX>::iterator ItemSuccess = it->second.mSuccessItemMix.begin(); ItemSuccess != it->second.mSuccessItemMix.end(); ItemSuccess++)
		{
			if (ItemSuccess->SubMix == lpObj->mSubMixIndexTrader)
			{
				RandomManager.AddElement((int)(&(*ItemSuccess)), (ItemSuccess->SuccessRate == -1) ? CalcRate : ItemSuccess->SuccessRate);
			}
		}

		SUCCESSMIX_DATA_TRADEMIX* lpItemBagDropInfo = 0;

		if (RandomManager.GetRandomElement((int*)& lpItemBagDropInfo) == 0)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "[2] Khong Co Item Thanh Cong, LH Admin !");
			return 0;
		}

		//== Make Item opt
		WORD ItemIndex = lpItemBagDropInfo->IndexItem;
		BYTE ItemLevel = lpItemBagDropInfo->Level;
		//BYTE ItemDur = (BYTE)255;
		BYTE ItemDur = 0;
		BYTE ItemOption1 = 0; //Skill
		BYTE ItemOption2 = 0; //Luck
		BYTE ItemOption3 = 0; //OptLife
		BYTE ItemNewOption = lpItemBagDropInfo->Exc; //Exc
		BYTE ItemSetOption = 0; //Anc
		BYTE ItemOptionHamony = 0; //Anc
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };

		//LogAdd(LOG_RED, "ItemNewOption %d / %d", ItemNewOption, lpItemBagDropInfo->Exc);
		//==Lay OptionItemCu
		if (this->mMixGroupData[Group].ItemDown != 0)
		{
			ITEM_INFO ItemInfo;

			if (gItemManager.GetInfo(lpItemBagDropInfo->IndexItem, &ItemInfo) == 0)
			{
				goto ItemKhacSlot;
			}
			if (ItemInfo.Slot != this->mMixGroupData[Group].m_Slot)
			{
				goto ItemKhacSlot;
			}

			if (lpItemBagDropInfo->RateExc != -1)
			{
				gItemOptionRate.GetItemOption4(lpItemBagDropInfo->RateExc, &ItemNewOption);
				gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);
			}
			else if (this->mMixGroupData[Group].GetOpExc != 0)
			{
				ItemNewOption = this->mMixGroupData[Group].GetOpExc;
				this->mMixGroupData[Group].GetOpExc = 0;
			}

			if (lpItemBagDropInfo->RateSkill != -1)
			{
				gItemOptionRate.GetItemOption1(lpItemBagDropInfo->RateSkill, &ItemOption1);
			}
			else if (this->mMixGroupData[Group].GetOpSkill != 0)
			{
				ItemOption1 = this->mMixGroupData[Group].GetOpSkill;
				this->mMixGroupData[Group].GetOpSkill = 0;
			}

			if (lpItemBagDropInfo->RateLuck != -1)
			{
				gItemOptionRate.GetItemOption2(lpItemBagDropInfo->RateLuck, &ItemOption2);
			}
			else if (this->mMixGroupData[Group].GetOpLuck != 0)
			{
				ItemOption2 = this->mMixGroupData[Group].GetOpLuck;
				this->mMixGroupData[Group].GetOpLuck = 0;
			}

			if (lpItemBagDropInfo->RateOpt != -1)
			{
				// Ép dùng random theo tỉ lệ (ngay cả khi có GetLevelItem)
				gItemOptionRate.GetItemOption3(lpItemBagDropInfo->RateOpt, &ItemOption3);
			}
			else if (this->mMixGroupData[Group].GetOpLife != 0)
			{
				ItemOption3 = this->mMixGroupData[Group].GetOpLife;
				this->mMixGroupData[Group].GetOpLife = 0;
			}

			if (lpItemBagDropInfo->RateSet != -1)
			{
				// Ép dùng random theo tỉ lệ (ngay cả khi có GetLevelItem)
				gItemOptionRate.GetItemOption5(lpItemBagDropInfo->RateSet, &ItemSetOption);
				gItemOptionRate.MakeSetOption(ItemIndex, ItemSetOption, &ItemSetOption);
			}
			else if (this->mMixGroupData[Group].GetOpAnc != 0)
			{
				ItemSetOption = this->mMixGroupData[Group].GetOpAnc;
				this->mMixGroupData[Group].GetOpAnc = 0;
			}

			if (lpItemBagDropInfo->RateLevel != -1)
			{
				// Ép dùng random theo tỉ lệ (ngay cả khi có GetLevelItem)
				gItemOptionRate.GetItemOption0(lpItemBagDropInfo->RateLevel, &ItemLevel);
			}
			else if (this->mMixGroupData[Group].GetLevelItem != 0)
			{
				ItemLevel = this->mMixGroupData[Group].GetLevelItem;
				this->mMixGroupData[Group].GetLevelItem = 0;
			}
			
			//==lay Socket
			if (lpItemBagDropInfo->RateSocket != -1)
			{
				gItemOptionRate.GetItemOption6(lpItemBagDropInfo->RateSocket, &ItemSocketOption[0]);
				gItemOptionRate.MakeSocketOption(ItemIndex, ItemSocketOption[0], &ItemSocketOption[0]);
			}
			else if (this->mMixGroupData[Group].GetSocketItem == 1)
			{
				this->mMixGroupData[Group].GetSocketItem = 0;
				for (int i = 0; i < 5; i++)
				{
					ItemSocketOption[i] = this->mMixGroupData[Group].mSocketItem[i];

				}
			}

			if (this->mMixGroupData[Group].GetOpHamorny != 0)
			{
				ItemOptionHamony = this->mMixGroupData[Group].GetOpHamorny;

			}
		}
		else
		{
		ItemKhacSlot:

			gItemOptionRate.GetItemOption0(lpItemBagDropInfo->RateLevel, &ItemLevel);

			gItemOptionRate.GetItemOption1(lpItemBagDropInfo->RateSkill, &ItemOption1);

			gItemOptionRate.GetItemOption2(lpItemBagDropInfo->RateLuck, &ItemOption2);

			gItemOptionRate.GetItemOption3(lpItemBagDropInfo->RateOpt, &ItemOption3);

			gItemOptionRate.GetItemOption4(lpItemBagDropInfo->RateExc, &ItemNewOption);

			gItemOptionRate.GetItemOption5(lpItemBagDropInfo->RateSet, &ItemSetOption);

			gItemOptionRate.GetItemOption6(lpItemBagDropInfo->RateSocket, &ItemSocketOption[0]);

			gItemOptionRate.MakeNewOption(ItemIndex, ItemNewOption, &ItemNewOption);

			gItemOptionRate.MakeSetOption(ItemIndex, ItemSetOption, &ItemSetOption);

			gItemOptionRate.MakeSocketOption(ItemIndex, ItemSocketOption[0], &ItemSocketOption[0]);
		}

		ClearCacheOptionSlot(Group);
		GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, ItemIndex, ItemLevel, ItemDur, ItemOption1, ItemOption2, ItemOption3, lpObj->Index, ItemNewOption, ItemSetOption, ItemOptionHamony, 0, ItemSocketOption, 0xFF, ((lpItemBagDropInfo->Time > 0) ? ((DWORD)time(0) + (lpItemBagDropInfo->Time)) : 0));
		if (this->SaveLog)
		{
			gLog.Output(LOG_TRADE, "[TraderMix][%s][%s] Rate:[%d/%d] Name:[%s],Index: [%d],Time: [%d],level:%2d, Skill:%d, Luck:%d, Option:%d,NewOption:%d, SetOption:%d, JOH:%d, OptionEx:%2d, SocketOption:%03d, %03d, %03d, %03d, %03d \n===============================", lpObj->Account, lpObj->Name, it->second.Rate, random, gItemManager.GetItemName(ItemIndex), ItemIndex, (lpItemBagDropInfo->Time), ItemLevel, ItemOption1, ItemOption2,
				ItemOption3, ItemNewOption, ItemSetOption, 0, ItemNewOption, ItemSocketOption[0], ItemSocketOption[1], ItemSocketOption[2], ItemSocketOption[3], ItemSocketOption[4]);//
		}

		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessage(5), gItemManager.GetItemName(ItemIndex));

		ChatSend(&gObj[this->aIndexBotTrader], this->GetMessage(4));

	}
	else
	{
		if (this->SaveLog)
		{
			gLog.Output(LOG_TRADE, "[TraderMix][%s][%s] Mix Failure (Rate %d/%d)  \n===============================", lpObj->Account, lpObj->Name, it->second.Rate, random);//
		}
		ChatSend(&gObj[this->aIndexBotTrader], this->GetMessage(6));
		//==Make Item Cu
		if (this->mMixGroupData[Group].ItemDown != 0)
		{
			int n = this->mMixGroupData[Group].ItemSlot;
			if (this->mMixGroupData[Group].ItemDown == 1)
			{
				CItem* lpItem = &lpObj->Trade[n];

				lpItem->m_Level = 0;
				
				float dur = (float)gItemManager.GetItemDurability(lpItem->m_Index, lpItem->m_Level, lpItem->IsExcItem(), lpItem->IsSetItem());

				lpItem->m_Durability = dur * (lpItem->m_Durability / lpItem->m_BaseDurability);

				//gItemManager.SafeConvertWithRarity(lpItem, lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);

				lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);
			}

			//== Make Item opt
			WORD ItemIndex = lpObj->Trade[n].m_Index;
			BYTE ItemLevel = lpObj->Trade[n].m_Level;
			BYTE ItemDur = (BYTE)lpObj->Trade[n].m_Durability;
			BYTE ItemOption1 = lpObj->Trade[n].m_Option1; //Skill
			BYTE ItemOption2 = lpObj->Trade[n].m_Option2; //Luck
			BYTE ItemOption3 = lpObj->Trade[n].m_Option3; //OptLife
			BYTE ItemNewOption = lpObj->Trade[n].m_NewOption; //Exc
			BYTE ItemSetOption = lpObj->Trade[n].m_SetOption; //Anc

			BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF };
			for (int i = 0; i < 5; i++)
			{
				ItemSocketOption[i] = lpObj->Trade[this->mMixGroupData[Group].ItemSlot].m_SocketOption[i];

			}
			GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, ItemIndex, ItemLevel, ItemDur, ItemOption1, ItemOption2, ItemOption3, lpObj->Index, ItemNewOption, ItemSetOption, 0, 0, ItemSocketOption, 0xFF, 0);
		}
		this->mMixGroupData[Group].ItemDown = 0;
		this->mMixGroupData[Group].ItemSlot = -1;
		gObjInventoryRollback(aIndex);
	}

	//==Clear Trade
	
	gObjInventoryCommit(aIndex);
	gItemManager.GCItemListSend(aIndex);
	gObjectManager.CharacterMakePreviewCharSet(aIndex);
	GDCharacterInfoSaveSend(aIndex);
	GDPetItemInfoSend(aIndex, 0);

	gInventoryLock.Unlock(aIndex, "TRADEMIX");
	lpObj->Interface.use = 0;
	lpObj->Interface.type = INTERFACE_NONE;
	lpObj->Interface.state = 0;
	lpObj->TargetNumber = -1;
	lpObj->Transaction = 0;
	lpObj->TradeOk = 0;
	lpObj->TradeOkTime = 0;
	lpObj->TradeMoney = 0;
	gTrade.GCTradeResultSend(aIndex, 1);
	gTrade.ClearTrade(lpObj);

	return 1;

}
void CBCustomTraderMix::TradeOk(int aIndex)
{
	if (!OBJECT_RANGE(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gInventoryLock.IsLocked(aIndex))
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, "Kho đồ đang bị khóa, vui lòng thử lại!");
		return;
	}

	if (!lpObj || lpObj->mSubMixIndexTrader == -1)
	{
		return;
	}

	if (this->aIndexBotTrader == -1 || !OBJECT_RANGE(this->aIndexBotTrader))
	{
		return;
	}
	int MixNum = -1;
	int MixItem = -1;

	int number = this->aIndexBotTrader;

	if (number == -1)
	{
		gObj[aIndex].Interface.state = 0;
		gObj[aIndex].Interface.type = 0;
		gObj[aIndex].TargetShopNumber = -1;
		gObj[aIndex].Transaction = 0;
		this->TradeCancel(aIndex);
		return;
	}

	if (gObj[aIndex].mSubMixIndexTrader == -1)
	{
		goto Cancel;
	}
	//==Xu ly Mix Item
	for (int Group = 0; Group < this->mMixGroupData.size(); Group++)
	{
		int GetCountReq = 0;
		int SizeSubMix = 0;

		for (int Req = 0; Req < this->mMixGroupData[Group].mReqItemMix.size(); Req++)
		{
			if (this->mMixGroupData[Group].mReqItemMix[Req].Count > 0)
			{
				if (this->mMixGroupData[Group].mReqItemMix[Req].SubMix != gObj[aIndex].mSubMixIndexTrader)
				{
					continue;
				}
				SizeSubMix++;
				int Count = GetTraderItemCount(&gObj[aIndex], this->mMixGroupData[Group].mReqItemMix[Req].IndexItem,
					this->mMixGroupData[Group].mReqItemMix[Req].MinLevel,
					this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel,
					this->mMixGroupData[Group].mReqItemMix[Req].Dur,
					this->mMixGroupData[Group].mReqItemMix[Req].MinOpt,
					this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck,
					this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill,
					this->mMixGroupData[Group].mReqItemMix[Req].NeedExl,
					this->mMixGroupData[Group].mReqItemMix[Req].NeedAnc);


				if (Count >= this->mMixGroupData[Group].mReqItemMix[Req].Count)
				{
					GetCountReq++;
					GetOptionItemSlot(&gObj[aIndex], Group, Req);
				}
			}
		}
		if (GetCountReq == SizeSubMix)
		{
			//== Neu co du Item bat dau Mixx
			//char sbuf[255] = { 0 };
			//wsprintf(sbuf, "MixIndex %d Size %d", this->mMixGroupData[Group].MixIndex, this->mMixGroupData[Group].mReqItemMix.size());
			//ChatSend(&gObj[this->aIndexBotTrader], sbuf);
			if (!this->ProcessMix(aIndex, this->mMixGroupData[Group].MixIndex, Group))
			{
				goto Cancel;
			}

			return;
		}
	}

	ChatSend(&gObj[this->aIndexBotTrader], this->GetMessage(3));
Cancel:
	this->TradeCancel(aIndex);//test nen huy
}


//void CBCustomTraderMix::SendListGroupMix(int aIndex)
//{
//
//	if (gObjIsConnected(aIndex) == false)
//	{
//		return;
//	}
//	LPOBJ lpObj = &gObj[aIndex];
//
//	BYTE send[8192];
//
//	CSEV_COUNTLIST3 pMsg;
//
//	pMsg.header.set(0xD3, 0x34, 0);
//
//	int size = sizeof(pMsg);
//	pMsg.Count = 0;
//	pMsg.Clear = true;
//	for (int Group = 0; Group < this->mMixGroupData.size(); Group++)
//	{
//		
//		MIXGROUP_DATA_TRADEMIX_SEND info = { 0 };
//		info.MixIndex = this->mMixGroupData[Group].MixIndex;
//		strncpy_s(info.Name, this->mMixGroupData[Group].Name, sizeof(info.Name));
//		info.Rate = this->mMixGroupData[Group].Rate;
//		info.ZenMix = this->mMixGroupData[Group].ZenMix;
//		info.WCMix = this->mMixGroupData[Group].WCMix;
//		info.WPMix = this->mMixGroupData[Group].WPMix;
//		info.GPMix = this->mMixGroupData[Group].GPMix;
//		pMsg.Count++;
//		memcpy(&send[size], &info, sizeof(info));
//		size += sizeof(info);
//
//		if (pMsg.Count <= 10)
//		{
//			pMsg.header.size[0] = SET_NUMBERHB(size);
//			pMsg.header.size[1] = SET_NUMBERLB(size);
//			// ---
//			memcpy(send, &pMsg, sizeof(pMsg));
//
//			DataSend(aIndex, send, size);
//
//			size = sizeof(CSEV_COUNTLIST3);
//			pMsg.Clear = false;
//			pMsg.Count = 0;
//		}
//		
//	}
//
//
//	if (pMsg.Count)
//	{
//		pMsg.header.size[0] = SET_NUMBERHB(size);
//		pMsg.header.size[1] = SET_NUMBERLB(size);
//		// ---
//		memcpy(send, &pMsg, sizeof(pMsg));
//		DataSend(aIndex, send, size);
//	}
//
//}

void CBCustomTraderMix::SendListGroupMix(int aIndex)
{
	if (gObjIsConnected(aIndex) == false)
	{
		//LogAdd(LOG_RED, "[SendListGroupMix] Failed: Player index %d not connected", aIndex);
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	//LogAdd(LOG_RED, "[SendListGroupMix] Start sending Mix Group List to [%s][%s] (Index: %d)", lpObj->Account, lpObj->Name, aIndex);

	BYTE send[8192];

	CSEV_COUNTLIST3 pMsg;
	pMsg.header.set(0xD3, 0x34, 0);

	int size = sizeof(pMsg);
	pMsg.Count = 0;
	pMsg.Clear = true;

	for (int Group = 0; Group < this->mMixGroupData.size(); Group++)
	{
		MIXGROUP_DATA_TRADEMIX_SEND info = { 0 };
		info.MixIndex = this->mMixGroupData[Group].MixIndex;
		strncpy_s(info.Name, this->mMixGroupData[Group].Name, sizeof(info.Name));
		info.Rate = this->mMixGroupData[Group].Rate;
		info.ZenMix = this->mMixGroupData[Group].ZenMix;
		info.WCMix = this->mMixGroupData[Group].WCMix;
		info.WPMix = this->mMixGroupData[Group].WPMix;
		info.GPMix = this->mMixGroupData[Group].GPMix;

		/*LogAdd(LOG_RED, "[SendListGroupMix] Group %d: Index=%d | Name=%s | Rate=%d | Zen=%d | WC=%d | WP=%d | GP=%d",
			Group, info.MixIndex, info.Name, info.Rate, info.ZenMix, info.WCMix, info.WPMix, info.GPMix);*/

		pMsg.Count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);

		if (pMsg.Count <= 10)
		{
			pMsg.header.size[0] = SET_NUMBERHB(size);
			pMsg.header.size[1] = SET_NUMBERLB(size);

			memcpy(send, &pMsg, sizeof(pMsg));
			DataSend(aIndex, send, size);

			/*LogAdd(LOG_RED, "[SendListGroupMix] Sent packet with %d group(s) to [%s][%s], size = %d",
				pMsg.Count, lpObj->Account, lpObj->Name, size);*/

			// Reset for next packet
			size = sizeof(CSEV_COUNTLIST3);
			pMsg.Clear = false;
			pMsg.Count = 0;
		}
	}

	if (pMsg.Count)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);

		memcpy(send, &pMsg, sizeof(pMsg));
		DataSend(aIndex, send, size);

		/*LogAdd(LOG_RED, "[SendListGroupMix] Sent final packet with %d group(s) to [%s][%s], size = %d",
			pMsg.Count, lpObj->Account, lpObj->Name, size);*/
	}

	//LogAdd(LOG_RED, "[SendListGroupMix] Finished sending Mix Group List to [%s][%s]", lpObj->Account, lpObj->Name);
}


void CBCustomTraderMix::SaveLogTraderMix(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	for (int n = 0; n < TRADE_SIZE; n++)
	{
		if (lpObj->Trade[n].IsItem() != 0)
		{
			gLog.Output(LOG_TRADE, "[ListItemTrader][%s][%s] - (NameItem: %s, Index: %04d, Level: %02d, Serial: %08X, Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmonyOption: %03d, ItemOptionEx: %03d, SocketOption: %03d, %03d, %03d, %03d, %03d)", lpObj->Account, lpObj->Name, gItemManager.GetItemName(lpObj->Trade[n].m_Index), lpObj->Trade[n].m_Index, lpObj->Trade[n].m_Level, lpObj->Trade[n].m_Serial, lpObj->Trade[n].m_Option1, lpObj->Trade[n].m_Option2, lpObj->Trade[n].m_Option3, lpObj->Trade[n].m_NewOption, lpObj->Trade[n].m_JewelOfHarmonyOption, lpObj->Trade[n].m_ItemOptionEx, lpObj->Trade[n].m_SocketOption[0], lpObj->Trade[n].m_SocketOption[1], lpObj->Trade[n].m_SocketOption[2], lpObj->Trade[n].m_SocketOption[3], lpObj->Trade[n].m_SocketOption[4]);
		}
	}
}
bool CBCustomTraderMix::GetSubMixTrader(int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->mMixIndexTrader == -1) return 0;

	if (gObjIsConnected(aIndex) == false)
	{
		return 0;
	}

	std::map<int, MIXGROUP_DATA_TRADEMIX>::iterator it = this->mMixGroupData.find(lpObj->mMixIndexTrader);
	if (it == this->mMixGroupData.end())
	{
		return 0;
	}
	int Group = it->second.Index;
	int CheckSizeSubMix = 0;
	if (lpObj->mSubMixIndexTrader != -1)
	{
		for (int Req = 0; Req < this->mMixGroupData[Group].mReqItemMix.size(); Req++)
		{
			if (lpObj->mSubMixIndexTrader != this->mMixGroupData[Group].mReqItemMix[Req].SubMix)
			{
				continue;
			}
			int Count = GetTraderItemCount(&gObj[aIndex], this->mMixGroupData[Group].mReqItemMix[Req].IndexItem,
				this->mMixGroupData[Group].mReqItemMix[Req].MinLevel,
				this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel,
				this->mMixGroupData[Group].mReqItemMix[Req].Dur,
				this->mMixGroupData[Group].mReqItemMix[Req].MinOpt, 
				this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedExl,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedAnc);

			if (Count > 0)
			{
				CheckSizeSubMix++;
			}
		}

	}
	if (CheckSizeSubMix > 0)
	{
		return 1;
	}
	else
	{
		for (int Req = 0; Req < this->mMixGroupData[Group].mReqItemMix.size(); Req++)
		{

			int Count = GetTraderItemCount(&gObj[aIndex], this->mMixGroupData[Group].mReqItemMix[Req].IndexItem,
				this->mMixGroupData[Group].mReqItemMix[Req].MinLevel,
				this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel,
				this->mMixGroupData[Group].mReqItemMix[Req].Dur,
				this->mMixGroupData[Group].mReqItemMix[Req].MinOpt,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedExl,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedAnc);

			if (Count > 0)
			{
				lpObj->mSubMixIndexTrader = this->mMixGroupData[Group].mReqItemMix[Req].SubMix;
				return 1;
			}
		}
	}
	lpObj->mSubMixIndexTrader = -1;
	return 0;
}

bool CBCustomTraderMix::IsItemAlreadyTraded(LPOBJ lpObj, int itemIndex, int serial)
{
	for (int n = 0; n < TRADE_SIZE; n++)
	{
		if (lpObj->Trade[n].IsItem() && lpObj->Trade[n].m_Index == itemIndex && lpObj->Trade[n].m_Serial == serial)
		{
			return true; // Item đã có trong trade, chặn!
		}
	}
	return false;
}

bool CBCustomTraderMix::ValidateMixRate(int rate)
{
	return (rate > 0 && rate <= 100);
}

void CBCustomTraderMix::CheckItemIsTrade(int aIndex)
{
	
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->mMixIndexTrader == -1) return;

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}


	BYTE send[8192];

	CSEV_COUNTLIST3 pMsg;

	pMsg.header.set(0xD3, 0x35, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	std::map<int, MIXGROUP_DATA_TRADEMIX>::iterator it = this->mMixGroupData.find(lpObj->mMixIndexTrader);

	if (it == this->mMixGroupData.end())
	{
		return;
	}
	else
	{
		int Group = it->second.Index;
		GetSubMixTrader(aIndex);
		//if (!GetSubMixTrader(aIndex)) return;
		//LogAdd(LOG_RED, "Size Item Req %d", this->mMixGroupData[Group].mReqItemMix.size());
		for (int Req = 0; Req < this->mMixGroupData[Group].mReqItemMix.size(); Req++)
		{

			//if (lpObj->mSubMixIndexTrader != this->mMixGroupData[Group].mReqItemMix[Req].SubMix)
			//{
			//	continue;
			//}
			int Count = GetTraderItemCount(&gObj[aIndex], 
				this->mMixGroupData[Group].mReqItemMix[Req].IndexItem, 
				this->mMixGroupData[Group].mReqItemMix[Req].MinLevel, 
				this->mMixGroupData[Group].mReqItemMix[Req].MaxLevel,
				this->mMixGroupData[Group].mReqItemMix[Req].Dur,
				this->mMixGroupData[Group].mReqItemMix[Req].MinOpt, 
				this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill, 
				this->mMixGroupData[Group].mReqItemMix[Req].NeedExl,
				this->mMixGroupData[Group].mReqItemMix[Req].NeedAnc);


			CItem m_ItemCache;
			m_ItemCache.m_Level = this->mMixGroupData[Group].mReqItemMix[Req].MinLevel;
			m_ItemCache.m_Durability = this->mMixGroupData[Group].mReqItemMix[Req].Dur;
			m_ItemCache.Convert(this->mMixGroupData[Group].mReqItemMix[Req].IndexItem, this->mMixGroupData[Group].mReqItemMix[Req].NeedSkill, this->mMixGroupData[Group].mReqItemMix[Req].NeedLuck, this->mMixGroupData[Group].mReqItemMix[Req].MinOpt, this->mMixGroupData[Group].mReqItemMix[Req].NeedExl, 0, 0, 0, 0, 0xFF);

			ITEMINFO_DATA_CHECKMIX info = { 0 };
			gItemManager.ItemByteConvert(info.Item, m_ItemCache); // Set Info Item
			info.Count = this->mMixGroupData[Group].mReqItemMix[Req].Count;
			info.Count = this->mMixGroupData[Group].mReqItemMix[Req].Count;

			strncpy_s(info.Name, this->mMixGroupData[Group].mReqItemMix[Req].Name, sizeof(info.Name));

			if (Count >= this->mMixGroupData[Group].mReqItemMix[Req].Count)
			{
				info.Status = 1;
			}
			else
			{
				info.Status = 0;
			}
			pMsg.Count++;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}
void CBCustomTraderMix::OpenTraderMix(LPOBJ lpObj, int MixIndex)
{
	if (!this->Enable || this->aIndexBotTrader == -1)
	{
		return;
	}
	
	//===OpenTrade
	lpObj->mMixIndexTrader = MixIndex; //Test

	if (lpObj->Interface.type == INTERFACE_CHAOS_BOX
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
		return;
	}
	//LogAdd(LOG_RED, "OpenTraderMix %d ~ %d ", lpObj->mMixIndexTrader, MixIndex);

	/*if (lpObj->Interface.use > 0)
	{
		return;
	}*/
	else
	{

		for (int n = 0; n < TRADE_SIZE; n++)
		{
			lpObj->Trade[n].Clear();
		}
		memset(lpObj->TradeMap, (BYTE)-1, TRADE_SIZE);

		gObjInventoryTransaction(lpObj->Index);

		gTrade.GCTradeResponseSend(lpObj->Index, 1, "Doi Do", 400, 0);

		gTrade.GCTradeOkButtonSend(lpObj->Index, 1);
		lpObj->Interface.state = 1;
		lpObj->Interface.use = 1;
		lpObj->Interface.type = 1;
		lpObj->TradeMoney = 0;
		lpObj->TargetNumber = this->aIndexBotTrader;
		lpObj->Transaction = 1;
		CheckItemIsTrade(lpObj->Index); //Send List Item Check
		ChatSend(&gObj[this->aIndexBotTrader], this->GetMessage(7));
		//CBOpenWindowCustom(lpObj->Index, 389);//eWindowInfoTraderMix
	}
}
bool CBCustomTraderMix::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	if (!this->Enable)
	{
		//ChatSend(&gObj[this->aIndexBotTrader], this->GetMessage(0));
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 15");
		return false;
	}

	if (lpNpc->Class == this->mNPCData->NPCClass &&
		lpNpc->Map == this->mNPCData->NPCMap &&
		lpNpc->X == this->mNPCData->NPCX &&
		lpNpc->Y == this->mNPCData->NPCY)
	{

		this->aIndexBotTrader = lpNpc->Index;
		SendListGroupMix(lpObj->Index);
		return true;
	}

	return false;
}

void CBCustomTraderMix::SetNPC()
{
	if (this->Enable)
	{
		int index = gObjAddMonster(this->mNPCData->NPCMap);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->mNPCData->NPCX;
		int py = this->mNPCData->NPCY;

		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = this->mNPCData->NPCDir;
		lpObj->Map = this->mNPCData->NPCMap;

		if (gObjSetMonster(index, this->mNPCData->NPCClass) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC TRADEMIX");
	}
}
#endif