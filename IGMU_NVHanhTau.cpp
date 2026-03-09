#include "StdAfx.h"
#if(BNhiemVuHanhTau)
#include "IGMU_NVHanhTau.h"
#include "Util.h"
#include "MonsterSetBase.h"
#include "User.h"
#include "Protocol.h"
#include "Notice.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "ItemBagManager.h"
#include "ItemLevel.h"
#include "Party.h"
#include "RandomManager.h"
#include "Log.h"
#include "IGMU_WindowsQuest.h"
#include "ObjectManager.h"
#include "ServerInfo.h"
#include "Monster.h"

CBNVHanhTau gCBNVHanhTau;

CBNVHanhTau::CBNVHanhTau()
{
	this->m_DataNPC = new NPCONFIG;
}


CBNVHanhTau::~CBNVHanhTau()
{
}

char* CBNVHanhTau::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO>::iterator it = this->m_MessageInfoBP.find(index);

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
void CBNVHanhTau::SetNPC()
{
	if (this->Enable)
	{

		int index = gObjAddMonster(this->m_DataNPC->NPCMap);

		if (OBJECT_RANGE(index) == 0)
		{
			return;
		}

		LPOBJ lpObj = &gObj[index];

		int px = this->m_DataNPC->NPCX;
		int py = this->m_DataNPC->NPCY;

		lpObj->PosNum = -1;
		lpObj->X = px;
		lpObj->Y = py;
		lpObj->TX = px;
		lpObj->TY = py;
		lpObj->OldX = px;
		lpObj->OldY = py;
		lpObj->StartX = px;
		lpObj->StartY = py;
		lpObj->Dir = this->m_DataNPC->NPCDir;
		lpObj->Map = this->m_DataNPC->NPCMap;

		if (gObjSetMonster(index, this->m_DataNPC->NPCClass) == 0)
		{
			gObjDel(index);
			return;
		}

		LogAdd(LOG_RED, "SET NPC HANH TAU");
	}
}

void CBNVHanhTau::LoadXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	//--
	pugi::xml_node oNVHanhTau = file.child("NVHanhTau");
	this->Enable = oNVHanhTau.attribute("Enable").as_int();


	this->m_DataNPC->Clear();
	//= Config NPC
	pugi::xml_node EventConfigNPC = oNVHanhTau.child("NPC");
	this->m_DataNPC->NPCClass = EventConfigNPC.attribute("NPCClass").as_int();
	this->m_DataNPC->NPCMap = EventConfigNPC.attribute("NPCMap").as_int();
	this->m_DataNPC->NPCX = EventConfigNPC.attribute("NPCX").as_int();
	this->m_DataNPC->NPCY = EventConfigNPC.attribute("NPCY").as_int();
	this->m_DataNPC->NPCDir = EventConfigNPC.attribute("NPCDir").as_int();

	//= Mess Load
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oNVHanhTau.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO>(info.Index, info));
	}
	//==Load Data Quest
	this->m_DataNVHanhTau.clear();
	pugi::xml_node DataQuest = oNVHanhTau.child("DataQuest");
	for (pugi::xml_node Quest = DataQuest.child("Quest"); Quest; Quest = Quest.next_sibling())
	{
		DataNVHanhTau info = { 0 };
		info.Type = Quest.attribute("Type").as_int();
		char GetCol[35] = { 0 };
		for (int st = 0; st < 8; st++)
		{
			wsprintf(GetCol, "Col_%d", st + 1);
			info.Col[st] = Quest.attribute(GetCol).as_int();;
		}

		info.Reward = Quest.attribute("Reward").as_int();
		this->m_DataNVHanhTau.push_back(info);
	}

	//==Load Data Reward
	this->m_DataReward.clear();
	pugi::xml_node oDataReward = oNVHanhTau.child("DataReward");
	int mIndex = 0;
	for (pugi::xml_node Reward = oDataReward.child("Reward"); Reward; Reward = Reward.next_sibling())
	{
		DataReward info = { 0 };
		info.Index = mIndex++;
		info.Type = Reward.attribute("Type").as_int();
		info.Rate = Reward.attribute("Rate").as_int();
		char GetCol[35] = { 0 };
		for (int st = 0; st < 8; st++)
		{
			wsprintf(GetCol, "Col_%d", st + 1);
			info.Col[st] = Reward.attribute(GetCol).as_int();;
		}

		this->m_DataReward.insert(std::pair<int, DataReward>(info.Index, info));
	}

	this->m_DataRewardBonus.clear();
	pugi::xml_node oDataRewardBonus = oNVHanhTau.child("RewardBonus");
	//int mIndex = 0;
	for (pugi::xml_node bData = oDataRewardBonus.child("Data"); bData; bData = bData.next_sibling())
	{
		DATA_REWARD_BONUS info = { 0 };
		info.NhiemVu = bData.attribute("NhiemVu").as_int();
		info.WC = bData.attribute("WC").as_int();
		info.WP = bData.attribute("WP").as_int();
		info.GP = bData.attribute("GP").as_int();
		info.ItemBag = bData.attribute("ItemBag").as_int();

		this->m_DataRewardBonus.insert(std::pair<int, DATA_REWARD_BONUS>(info.NhiemVu, info));
	}
	LogAdd(LOG_BLUE, "[NVHanhTau] %s DataNV (%d) DataReward (%d)", (this->Enable == 1 ? "ON" : "OFF"), this->m_DataNVHanhTau.size(), this->m_DataReward.size());
}


CBNVHanhTau::DataReward* CBNVHanhTau::GetRewardIndex(int Index)
{
	std::map<int, DataReward>::iterator it = this->m_DataReward.find(Index);

	if (it != this->m_DataReward.end())
	{
		return &it->second;
	}
	return 0;
}

int CBNVHanhTau::GetRandomReward()
{
	CRandomManager RandomManager;

	for (std::map<int, DataReward>::iterator it = this->m_DataReward.begin(); it != this->m_DataReward.end(); it++)
	{
		if (it->second.Rate > 0)
		{
			RandomManager.AddElement((int)(&(*it)), it->second.Rate);
		}
	}
	DataReward* GetRandomReward = 0;

	if (RandomManager.GetRandomElement((int*)& GetRandomReward) == 0)
	{
		return -1;
	}
	if (!GetRandomReward)
	{
		return -1;
	}
	return GetRandomReward->Index;
}
void CBNVHanhTau::ResetDay()
{

	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		if (gObj[n].Type == OBJECT_USER && gObj[n].Connected == OBJECT_ONLINE)
		{
			gObj[n].NVHanhTau = -1;
			gObj[n].NVHanhTauCount = 0;
			gObj[n].NVHanhTauDaLam = 0;
			//===Quest
			gObj[n].DSkipNhiemVu = 0;
			gObj[n].DNhanItemNV = 0;
			gObj[n].DaNhanDaily = 0;

			SendInfoNV(n, eNoData);

			LogAdd(LOG_RED, "[%s] [%d ]ResetDay HANH TAU", gObj[n].Account, gObj[n].Name);
		}
	}
}
void CBNVHanhTau::SendInfoNV(int aIndex, int Type)
{
	if (!this->Enable)
	{
		//gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(0));
		return;
	}
	if (OBJECT_RANGE(aIndex) == 0 || gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	BYTE send[4096];

	PMSG_INFO_HANHTAU pMsg;

	pMsg.header.set(0xD3, 0x0A, 0);

	int size = sizeof(pMsg);

	pMsg.Count = 0;
	pMsg.TypeSend = Type;
	pMsg.NVHanhTau = gObj[aIndex].NVHanhTau;
	pMsg.NVHanhTauCount = gObj[aIndex].NVHanhTauCount;
	pMsg.NVHanhTauDaLam = gObj[aIndex].NVHanhTauDaLam;


	if (Type > eNoData && gObj[aIndex].NVHanhTau != -1)
	{
		//===
		int IndexNV = gObj[aIndex].NVHanhTau;

		if (IndexNV < 0 || IndexNV >= (int)this->m_DataNVHanhTau.size())
		{
			//LogAdd(LOG_RED, "[SendInfoNV] IndexNV (%d) out of range! size=%d (Account:%s, Name:%s)",
				//IndexNV, this->m_DataNVHanhTau.size(), gObj[aIndex].Account, gObj[aIndex].Name);
			return;
		}
		SendInfoQuestClient info;
		info.Type = this->m_DataNVHanhTau[IndexNV].Type;
		info.Reward = this->m_DataNVHanhTau[IndexNV].Reward;
		info.Reward_Type = 0;
		DataReward* InfoReward = NULL;
		if (info.Reward != -1)
		{
			InfoReward = this->GetRewardIndex(info.Reward);

		}
		if (InfoReward)
		{
			info.Reward_Type = InfoReward->Type;
			//LogAdd(LOG_RED, "%d", InfoReward->Type);
		}

		for (int i = 0; i < 8; i++)
		{
			info.Col[i] = this->m_DataNVHanhTau[IndexNV].Col[i];
			if (info.Reward_Type > 0) info.Reward_Col[i] = InfoReward->Col[i];
		}

		pMsg.Count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		//=====
	}


	LogAdd(LOG_GREEN, "[%s] [%s] SEND NVHanhTau (%d) NVHanhTauDaLam (%d) NVHanhTauCount (%d)", gObj[aIndex].Account, gObj[aIndex].Name, gObj[aIndex].NVHanhTau, gObj[aIndex].NVHanhTauDaLam, gObj[aIndex].NVHanhTauCount);


	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(aIndex, send, size);
}

void CBNVHanhTau::OnCharacterLogin(int aIndex)
{
	if (!this->Enable)
	{
		return;
	}

	if (OBJECT_RANGE(aIndex) == 0 || gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}
	if (gObj[aIndex].NVHanhTau != -1) //Da nhan nv
	{
		SendInfoNV(gObj[aIndex].Index, eInfoMini);
	}


}

bool CBNVHanhTau::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{
	if (!this->Enable)
	{
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessageA(0));
		return false;
	}

	this->NVTimNPC(lpObj->Index, lpNpc->Index);

	if (lpNpc->Class == this->m_DataNPC->NPCClass &&
		lpNpc->Map == this->m_DataNPC->NPCMap &&
		lpNpc->X == this->m_DataNPC->NPCX &&
		lpNpc->Y == this->m_DataNPC->NPCY)
	{
		if (lpObj->NVHanhTau == -1) //Chua nhan NV
		{
			SendInfoNV(lpObj->Index, eOpenNPC);
		}
		else if (lpObj->NVHanhTau != -1) //Da nhan nv
		{
			SendInfoNV(lpObj->Index, eInfoQuest);
		}

		g_ExWinQuestSystem.GC_OpenWindow(lpObj->Index);

		return true;
	}

	return false;
}
bool CBNVHanhTau::NhanThuongNV(int aIndex)
{
	if (!this->Enable)
	{
		//gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(0));
		return false;
	}
	if (OBJECT_RANGE(aIndex) == 0 || gObj[aIndex].Type != OBJECT_USER)
	{
		return false;
	}
	if (gObj[aIndex].NVHanhTau == -1)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(1));
		return false;
	}
	DataReward* InfoReward = NULL;
	int IndexReward = this->m_DataNVHanhTau[gObj[aIndex].NVHanhTau].Reward;
	if (IndexReward != -1)
	{
		InfoReward = this->GetRewardIndex(IndexReward);
	}
	else
	{
		InfoReward = this->GetRewardIndex(this->GetRandomReward());
	}

	if (!InfoReward)
	{
		return false;
	}
	LPOBJ lpObj = &gObj[aIndex];

	switch (InfoReward->Type)
	{

	case 1: //Coin
	{
		if ((lpObj->Money + InfoReward->Col[0]) < INT_MAX)
		{
			lpObj->Money += InfoReward->Col[0];
			GDSetCoinSend(lpObj->Index, +(InfoReward->Col[1]), +(InfoReward->Col[2]), +(InfoReward->Col[3]), "HANHTAU+Coin");
			GCMoneySend(lpObj->Index, lpObj->Money);
		}
	}
	break;
	case 2: //Item
	{
		int ItemCount = gItemManager.CheckItemInventorySpaceCount(lpObj, SafeGetItem(GET_ITEM(InfoReward->Col[0], InfoReward->Col[1])));
		if (ItemCount < InfoReward->Col[7] + 1)
		{
			//LogAdd(LOG_RED, "Check COunt %d ~ %d ", ItemCount, InfoReward->Col[7] + 1);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(8));
			return false;
		}
		for (int d = 0; d < InfoReward->Col[7]; d++)
		{
			GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, SafeGetItem(GET_ITEM(InfoReward->Col[0], InfoReward->Col[1])), InfoReward->Col[2], 0, InfoReward->Col[3], InfoReward->Col[4], InfoReward->Col[5], -1, InfoReward->Col[6], 0, 0, 0, 0, 0xFF, 0);
		}

		gLog.Output(LOG_Quest, "[Hành Tẩu] Chúc mừng [%s] đã nhận thưởng thành công [%s] - [%d] [%d] [%d] [%d] [%d]", lpObj->Name, gItemManager.GetItemName(SafeGetItem(GET_ITEM(InfoReward->Col[0], InfoReward->Col[1]))), InfoReward->Col[3], InfoReward->Col[4], InfoReward->Col[5], InfoReward->Col[6], InfoReward->Col[7]);
	}
	break;
	case 3: //Buff
	{
		gEffectManager.AddEffect(lpObj, 1, InfoReward->Col[0], (InfoReward->Col[4] > 0 ? (int)(time(0) + (InfoReward->Col[7] * 60)) : (1 * 60)), InfoReward->Col[1], InfoReward->Col[2], InfoReward->Col[3], InfoReward->Col[4]);
		
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(6));

		gLog.Output(LOG_Quest, "[Hành Tẩu] Chúc mừng [%s] đã nhận thưởng thành công ID QUEST [%d]", lpObj->Name, InfoReward->Col[0]);

	}
	break;
	case 4: //ItemBag
	{
		for (int d = 0; d < InfoReward->Col[7]; d++)
		{
			if (!gItemBagManager.DropItemByIndexItemBag(InfoReward->Col[0], lpObj)) //Gui Item cho NV
			{
				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(8));
				return false;
			}
		}
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(6));

		gLog.Output(LOG_Quest, "[Hành Tẩu] Chúc mừng [%s] đã nhận thưởng thành công ID BAG [%d]", lpObj->Name, InfoReward->Col[0]);

	}
	break;
	case 5: //exp
	{
		GCRewardExperienceSend(lpObj->Index, InfoReward->Col[0]);
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(10), InfoReward->Col[0]);
		gLog.Output(LOG_Quest, "[Hành Tẩu] Chúc mừng [%s] đã nhận thưởng thành công EXP + [%d]", lpObj->Name, InfoReward->Col[0]);
	}
	break;
	default:
		return false;
		break;
	}

	if (!this->m_DataRewardBonus.empty())
	{
		std::map<int, CBNVHanhTau::DATA_REWARD_BONUS>::iterator itBonus = this->m_DataRewardBonus.find(gObj[aIndex].NVHanhTauDaLam);

		if (itBonus != this->m_DataRewardBonus.end())
		{
			if ((lpObj->Money + itBonus->second.Zen) < INT_MAX)
			{
				lpObj->Money += itBonus->second.Zen;
				GCMoneySend(lpObj->Index, lpObj->Money);
			}

			GDSetCoinSend(lpObj->Index, +(itBonus->second.WC), +(itBonus->second.WP), +(itBonus->second.GP), "HANHTAUBonus+Coin");

			if (itBonus->second.ItemBag > 0)
			{
				if (!gItemBagManager.DropItemByIndexItemBag(itBonus->second.ItemBag, lpObj)) //Gui Item cho NV
				{
					gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(8));
					return false;
				}
			}
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(9), gObj[aIndex].NVHanhTauDaLam);
		}
	}
	//===
	gObj[aIndex].NVHanhTau = -1;
	gObj[aIndex].NVHanhTauCount = 0;
	gObj[aIndex].NVHanhTauDaLam++;

	GDCharacterInfoSaveSend(aIndex);

	//LogAdd(LOG_RED, "QUEST FN %d ~ %d ~ %d ", gObj[aIndex].NVHanhTau, gObj[aIndex].NVHanhTauCount, gObj[aIndex].NVHanhTauDaLam);

	return true;
}

void CBNVHanhTau::RecvInfoClient(int aIndex, BYTE * Recv)
{
	if (!this->Enable)
	{
		//gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(0));
		return;
	}
	if (OBJECT_RANGE(aIndex) == 0 || gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if (gObj[aIndex].ClickClientSend > GetTickCount())
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];
	XULY_CGPACKET* lpMsg = (XULY_CGPACKET*)Recv;
	if (!lpMsg->ThaoTac) return;
	gObj[aIndex].ClickClientSend = GetTickCount() + 1000;
	switch (lpMsg->ThaoTac)
	{
	case 3:
	{
		if (lpObj->NVHanhTau == -1) //Chua nhan NV
		{
			SendInfoNV(lpObj->Index, eOpenNPC);
		}
		else if (lpObj->NVHanhTau != -1) //Da nhan nv
		{
			SendInfoNV(lpObj->Index, eInfoQuest);
		}
		return;
	}
	break;
	case 1: //Nhan NV
	{
		if (gObj[aIndex].NVHanhTau != -1)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(4));
			return;
		}
		if (this->m_DataNVHanhTau.empty())
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(1));
			return;
		}
		std::srand(static_cast<unsigned int>(time(0)));
		int randomIndex = std::rand() % this->m_DataNVHanhTau.size();
		gObj[aIndex].NVHanhTau = randomIndex;
		SendInfoNV(aIndex, eInfoQuest);
		SendInfoNV(gObj[aIndex].Index, eInfoMini);
	}
	break;
	case 2: //Hoan Thanh va Nhan THuong
	{
		if (gObj[aIndex].NVHanhTau == -1)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(1));
			return;
		}
		int IndexNV = gObj[aIndex].NVHanhTau;

		if (this->m_DataNVHanhTau[IndexNV].Type == 3)//Tim Item THeo Op
		{
			//===DOan nay kiem tra item co du so luong chua
			int CheckItemCount = this->GetItemCountInInventory(aIndex, GET_ITEM(this->m_DataNVHanhTau[IndexNV].Col[0], this->m_DataNVHanhTau[IndexNV].Col[1]), this->m_DataNVHanhTau[IndexNV].Col[2], this->m_DataNVHanhTau[IndexNV].Col[6], this->m_DataNVHanhTau[IndexNV].Col[3], this->m_DataNVHanhTau[IndexNV].Col[4], this->m_DataNVHanhTau[IndexNV].Col[5]);
			if (CheckItemCount < this->m_DataNVHanhTau[IndexNV].Col[7])
			{
				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(7), this->m_DataNVHanhTau[IndexNV].Col[7], gItemLevel.GetItemName(GET_ITEM(this->m_DataNVHanhTau[IndexNV].Col[0], this->m_DataNVHanhTau[IndexNV].Col[1]), this->m_DataNVHanhTau[IndexNV].Col[2]));
				return;
			}

		}
		else
		{
			if (gObj[aIndex].NVHanhTauCount < this->m_DataNVHanhTau[IndexNV].Col[7])
			{
				gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(5));
				return;
			}
		}


		if (this->NhanThuongNV(aIndex) == true)
		{
			//=== Del item tim duoc
			if (this->m_DataNVHanhTau[IndexNV].Type == 3) this->GetItemCountInInventory(aIndex, GET_ITEM(this->m_DataNVHanhTau[IndexNV].Col[0], this->m_DataNVHanhTau[IndexNV].Col[1]), this->m_DataNVHanhTau[IndexNV].Col[2], this->m_DataNVHanhTau[IndexNV].Col[6], this->m_DataNVHanhTau[IndexNV].Col[3], this->m_DataNVHanhTau[IndexNV].Col[4], this->m_DataNVHanhTau[IndexNV].Col[5], this->m_DataNVHanhTau[IndexNV].Col[7]);
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, this->GetMessageA(6));
			
			gLog.Output(LOG_Quest, "[Hành Tẩu] Chúc mừng [%s] đã nhận thưởng thành công!", lpObj->Name);

			SendInfoNV(aIndex, eNoData);
		}
	}
	break;
	default:
		break;
	}
}
//===Ham check Item
int CBNVHanhTau::GetItemCountInInventory(int aIndex, int ItemID, int ItemLevel, int ExlOpt, int Skill, int Luck, int Option, int DeleteCount)
{
	LPOBJ lpObj = &gObj[aIndex];

	int Count = 0;
	for (int i = INVENTORY_WEAR_SIZE; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->Inventory[i].m_Index != ItemID)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Level != ItemLevel)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_NewOption != ExlOpt && ExlOpt != 0)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option1 != Skill && Skill != 0)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option2 != Luck && Luck != 0)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option3 != Option && Option != 0)
		{

			continue;
		}
		Count++;

		if (DeleteCount > 0)
		{
			gItemManager.InventoryDelItem(lpObj->Index, i);
			gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);

			if (DeleteCount == Count)
				break;

		}


	}
	return Count;
}
int CBNVHanhTau::PickUpItem(int aIndex, int ItemType)
{
	if (!this->Enable)
	{
		return 0;
	}


	LPOBJ lpUser = &gObj[aIndex];
	int n = lpUser->NVHanhTau;

	if (n == -1 || n < 0 || n >= (int)this->m_DataNVHanhTau.size() || this->m_DataNVHanhTau[n].Col[7] == NULL) //ko co nhan nv thi bo qua
	{
		return 0;
	}

	if (this->m_DataNVHanhTau[n].Type == Droping &&
		GET_ITEM(this->m_DataNVHanhTau[n].Col[0], this->m_DataNVHanhTau[n].Col[1]) == ItemType)
	{
		if (this->m_DataNVHanhTau[n].Col[7] > lpUser->NVHanhTauCount )
		{
			lpUser->NVHanhTauCount++;
			SendInfoNV(aIndex, eInfoMini);
			return 1;
		}
		else if (this->m_DataNVHanhTau[n].Col[7] >= lpUser->NVHanhTauCount)
		{

			return 2;
		}
	}

	return 0;
}
void CBNVHanhTau::NVTimNPC(int aIndex, int aNpcIndex)
{
	if (!this->Enable)
	{
		return;
	}

	//LogAdd(LOG_RED,"Dialog Check 1");
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 2");
	LPOBJ lpUser = &gObj[aIndex];
	LPOBJ lpNpc = &gObj[aNpcIndex];
	int n = lpUser->NVHanhTau;


	if (n == -1 || n < 0 || n >= (int)this->m_DataNVHanhTau.size() || this->m_DataNVHanhTau[n].Col[7] == NULL) //ko co nhan nv thi bo qua
	{
		return;
	}


	if (this->m_DataNVHanhTau[n].Type == TimNPC)
	{
		if (this->m_DataNVHanhTau[n].Col[7] > lpUser->NVHanhTauCount)
		{
			if (this->m_DataNVHanhTau[n].Col[0] == lpNpc->Class
				&& this->m_DataNVHanhTau[n].Col[1] == lpNpc->Map
				&& this->m_DataNVHanhTau[n].Col[2] == lpNpc->X
				&& this->m_DataNVHanhTau[n].Col[3] == lpNpc->Y)
			{
				lpUser->NVHanhTauCount++;
				SendInfoNV(aIndex, eInfoMini);
				//LogAdd(LOG_RED, "[ExWinQuestSystem] GC_MiniInfoEx [%d] [%d]",lpUser->ExWQuestStart[a],a,m);
			}
		}
	}
}

// ----------------------------------------------------------------------------------------------
void CBNVHanhTau::NVHoanThanhSuKien(int aIndex, int IDSuKien)
{
	if (!this->Enable)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 1");
	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}
	//LogAdd(LOG_RED,"Dialog Check 2");
	LPOBJ lpUser = &gObj[aIndex];
	int n = lpUser->NVHanhTau;

	if (n == -1 || n < 0 || n >= (int)this->m_DataNVHanhTau.size() || this->m_DataNVHanhTau[n].Col[7] == NULL) //ko co nhan nv thi bo qua
	{
		return;
	}

	if (this->m_DataNVHanhTau[n].Type == HoanThanhSuKien)
	{
		if (this->m_DataNVHanhTau[n].Col[7] > lpUser->NVHanhTauCount)
		{
			if (this->m_DataNVHanhTau[n].Col[0] == IDSuKien)
			{
				lpUser->NVHanhTauCount++;
				SendInfoNV(aIndex, eInfoMini);
			}
		}
	}
}
bool CBNVHanhTau::MonsterKiller(int aIndexMonster, int aIndexUser)
{
	bool Result = false;

	if (!this->Enable)
	{
		return Result;
	}
	LPOBJ lpUser = &gObj[aIndexUser];
	LPOBJ lpMonster = &gObj[aIndexMonster];
	int n = lpUser->NVHanhTau;

	if (n == -1 || n < 0 || n >= (int)this->m_DataNVHanhTau.size() || this->m_DataNVHanhTau[n].Col[7] == NULL) //ko co nhan nv thi bo qua
	{
		return Result;
	}

	// -> Monsterr Mission
	if (this->m_DataNVHanhTau[n].Type == Hunting)
	{
		if (this->m_DataNVHanhTau[n].Col[7] > lpUser->NVHanhTauCount)
		{
			if (this->m_DataNVHanhTau[n].Col[3] == lpMonster->Map || this->m_DataNVHanhTau[n].Col[3] == -1)
			{
				if (this->m_DataNVHanhTau[n].Col[0] == lpMonster->Class)	// Tinh quai theo class monter
				{
					lpUser->NVHanhTauCount++;
					SendInfoNV(aIndexUser, eInfoMini);

				}
				else if (this->m_DataNVHanhTau[n].Col[0] == -1)	// neu monter class = -1 thi tinh theo cap do tu monter
				{
					if (lpMonster->Level >= this->m_DataNVHanhTau[n].Col[4] && lpMonster->Level <= this->m_DataNVHanhTau[n].Col[5])
					{
						lpUser->NVHanhTauCount++;
						SendInfoNV(aIndexUser, eInfoMini);
					}
				}
				//LogAdd(LOG_RED, "[ExWinQuestSystem] GC_MiniInfoEx [%d] [%d]",lpUser->ExWQuestStart[a],a,m);
			}
		}

	}
	// -> Drop Mission
	if (this->m_DataNVHanhTau[n].Type == Droping)
	{
		if (this->m_DataNVHanhTau[n].Col[7] > lpUser->NVHanhTauCount )
		{
			if (this->m_DataNVHanhTau[n].Col[3] == lpMonster->Map || this->m_DataNVHanhTau[n].Col[3] == -1)
			{
				if (lpMonster->Level >= this->m_DataNVHanhTau[n].Col[4] && lpMonster->Level <= this->m_DataNVHanhTau[n].Col[5])
				{
					if ((rand() % 100) < this->m_DataNVHanhTau[n].Col[6])
					{
						int ItemType = SafeGetItem(GET_ITEM(this->m_DataNVHanhTau[n].Col[0], this->m_DataNVHanhTau[n].Col[1]));
						GDCreateItemSendLock(aIndexUser, lpMonster->Map, lpMonster->X, lpMonster->Y, ItemType, this->m_DataNVHanhTau[n].Col[2], 0, 0, 0, 0, aIndexUser, 0, 0, 0, 0, 0, 0xFF, (DWORD)time(0) + (60 * 1000));//Gioi han item nv 60 giay
						//GDCreateItemSendLock(aIndexUser, lpMonster->Map, lpMonster->X, lpMonster->Y, ItemType, this->m_DataNVHanhTau[n].Col[2], 0, 0, 0, 0, aIndexUser, 0, 0, 0, 0, 0, 0xFF, 0);
						//ItemSerialCreateSend(aIndexUser,lpMonster->MapNumber,lpMonster->X,lpMonster->Y,ItemType,0,0,0,0,0,aIndexUser,0,0);
						Result = true;
					}
				}
			}
		}
	}
	//===Party
	if (OBJECT_RANGE(lpUser->PartyNumber) != 0) // Kiem tra xem co patyy ko
	{
		PARTY_INFO* lpParty = &gParty.m_PartyInfo[lpUser->PartyNumber];
		for (int n = 0; n < MAX_PARTY_USER; n++) //get danh sach thanh vien party
		{
			if (OBJECT_RANGE(lpParty->Index[n]) != 0) // neu la thanh vien trong party
			{
				LPOBJ ThanhVienParty = &gObj[lpParty->Index[n]];
				int nPT = ThanhVienParty->NVHanhTau;
				if (nPT == -1) //ko co nhan nv thi bo qua
				{
					continue;
				}
				// -> Monsterr Mission
				if (this->m_DataNVHanhTau[nPT].Type == Hunting)
				{
					if (this->m_DataNVHanhTau[nPT].Col[7] > ThanhVienParty->NVHanhTauCount)
					{
						if (this->m_DataNVHanhTau[nPT].Col[3] == lpMonster->Map || this->m_DataNVHanhTau[nPT].Col[3] == -1)
						{
							if (this->m_DataNVHanhTau[nPT].Col[0] == lpMonster->Class)	// Tinh quai theo class monter
							{
								ThanhVienParty->NVHanhTauCount++;
								SendInfoNV(ThanhVienParty->Index, eInfoMini);

							}
							else if (this->m_DataNVHanhTau[nPT].Col[0] == -1)	// neu monter class = -1 thi tinh theo cap do tu monter
							{
								if (lpMonster->Level >= this->m_DataNVHanhTau[nPT].Col[4] && lpMonster->Level <= this->m_DataNVHanhTau[nPT].Col[5])
								{
									ThanhVienParty->NVHanhTauCount++;
									SendInfoNV(ThanhVienParty->Index, eInfoMini);
								}
							}
							//LogAdd(LOG_RED, "[ExWinQuestSystem] GC_MiniInfoEx [%d] [%d]",lpUser->ExWQuestStart[a],a,m);
						}
					}

				}
			}

		}
	}
	return Result;
}
#endif
