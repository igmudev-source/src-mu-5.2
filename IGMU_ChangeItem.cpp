#include "stdafx.h"
#include "IGMU_ChangeItem.h"
#include "Monster.h"
#include "ItemManager.h"
#include "ObjectManager.h"
#include "SkillManager.h"
#include "EffectManager.h"
#include "MasterSkillTree.h"
#include "ServerInfo.h"
#include "MemScript.h"
#include "Util.h"
#include "CashShop.h"
#include "Message.h"
#include "Notice.h"
#include "Trade.h"
#include "DSProtocol.h"
#include "Log.h"
#include "ItemLevel.h"
#include "GameMain.h"
#include "CSProtocol.h"
#include "MonsterSetBase.h"
#include "MapServerManager.h"
#include "Protect.h"
#include "CustomMenu.h"
#include "UserPanel.h"
#include "InventoryLock.h"
#if(DOIITEMCLASS)

ChangeItem gChangeItem;

ChangeItem::ChangeItem()
{
	this->Enable = 0;
	this->mNPCData = new NPC_DATA_DOIITEM;
}

ChangeItem::~ChangeItem()
{

}

void ChangeItem::SetNPC()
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

		LogAdd(LOG_RED, "SET NPC CHANGE ITEM");
	}
}
void ChangeItem::LoadConfig(char* FilePath)
{
	this->m_GroupDoiItemData.clear();
	this->Enable = 0;
	this->mNPCData->Clear();

	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oDungLuyenItem = file.child("DoiItem");
	this->Enable = oDungLuyenItem.attribute("Enable").as_int();

	//= Mess Load
	pugi::xml_node Message = oDungLuyenItem.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		DOIITEM_MSG info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, DOIITEM_MSG>(info.Index, info));
	}

	//= Config NPC
	pugi::xml_node EventConfigNPC = oDungLuyenItem.child("NPC");
	this->mNPCData->NPCClass = EventConfigNPC.attribute("NPCClass").as_int();
	this->mNPCData->NPCMap = EventConfigNPC.attribute("NPCMap").as_int();
	this->mNPCData->NPCX = EventConfigNPC.attribute("NPCX").as_int();
	this->mNPCData->NPCY = EventConfigNPC.attribute("NPCY").as_int();
	this->mNPCData->NPCDir = EventConfigNPC.attribute("NPCDir").as_int();
	//=== Load Data
	int mIndex = 0;
	for (pugi::xml_node GroupDungLuyen = oDungLuyenItem.child("GroupDoiItem"); GroupDungLuyen; GroupDungLuyen = GroupDungLuyen.next_sibling())
	{
		GROUPDOIITEM_DATA infoGroup;
		infoGroup.Index = mIndex++;
		infoGroup.Notice = GroupDungLuyen.attribute("Notice").as_int();
		strncpy_s(infoGroup.Name, GroupDungLuyen.attribute("Name").as_string(), sizeof(infoGroup.Name));
		infoGroup.Wcoin = GroupDungLuyen.attribute("Wcoin").as_int();

		//Config ItemChinh
		pugi::xml_node ItemChinh = GroupDungLuyen.child("ItemChinh");
		infoGroup.ItemChinh.IndexItem = ItemChinh.attribute("IndexItem").as_int();
		infoGroup.ItemChinh.Level = ItemChinh.attribute("Level").as_int();
		infoGroup.ItemChinh.Skill = ItemChinh.attribute("Skill").as_int();
		infoGroup.ItemChinh.Luck = ItemChinh.attribute("Luck").as_int();
		infoGroup.ItemChinh.Option = ItemChinh.attribute("Option").as_int();
		infoGroup.ItemChinh.Exc = ItemChinh.attribute("Exc").as_int();

		//Config KetQua
		pugi::xml_node ItemKetQua = GroupDungLuyen.child("ItemKetQua");
		infoGroup.ItemKetQua.IndexItem = ItemKetQua.attribute("IndexItem").as_int(-1);
		infoGroup.ItemKetQua.IndexItem1 = ItemKetQua.attribute("IndexItem1").as_int(-1);
		infoGroup.ItemKetQua.IndexItem2 = ItemKetQua.attribute("IndexItem2").as_int(-1);
		infoGroup.ItemKetQua.IndexItem3 = ItemKetQua.attribute("IndexItem3").as_int(-1);
		infoGroup.ItemKetQua.IndexItem4 = ItemKetQua.attribute("IndexItem4").as_int(-1);
		infoGroup.ItemKetQua.IndexItem5 = ItemKetQua.attribute("IndexItem5").as_int(-1);

		this->m_GroupDoiItemData.insert(std::pair<int, GROUPDOIITEM_DATA>(infoGroup.Index, infoGroup));
		
	}

	LogAdd(LOG_BLUE, "[DoiItem] Load OK Enable = %d, Size %d", this->Enable, this->m_GroupDoiItemData.size());
}


char* ChangeItem::GetMessage(int index) // OK
{
	std::map<int, DOIITEM_MSG>::iterator it = this->m_MessageInfoBP.find(index);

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
void ChangeItem::SetStateInterface(int aIndex,int Type)
{

	if (Type == 1)
	{
		gObj[aIndex].Interface.state = 1;
		gObj[aIndex].Interface.use = 1;
		gObj[aIndex].Interface.type = INTERFACE_DOIITEM;
		gObj[aIndex].Transaction = 0;
		gObjInventoryTransaction(aIndex);
	}
	else
	{


		if (gObj[aIndex].DOIITEM_StatusMix > 0) //SAVE Neu Da Mix
		{
			if (gObj[aIndex].DOIITEM_StatusMix == 1)
			{
				gItemManager.InventoryInsertItem(aIndex, gObj[aIndex].DOIITEM_ItemChinh);
			}
			else
			{
				for(int n=0;n < 6;n++)
				{
				gItemManager.InventoryInsertItem(aIndex, gObj[aIndex].DOIITEM_ItemKetQua[n]);
				}

			}	
		}
		else
		{
			gObjInventoryRollback(aIndex);
		}

		//==Clear Cache
		gObj[aIndex].DOIITEM_IndexMix = -1;
		gObj[aIndex].DOIITEM_ItemChinh.Clear();
		for(int n=0;n < 6;n++)
		{
		gObj[aIndex].DOIITEM_ItemKetQua[n].Clear();
		}
		
		gObj[aIndex].DOIITEM_StatusMix = -1;
		SendInfoItemCache(aIndex);
		gItemManager.GCItemListSend(aIndex);
		gObjectManager.CharacterMakePreviewCharSet(aIndex);
		gItemManager.GCItemEquipmentSend(aIndex);

		gObj[aIndex].Interface.use = 0;
		gObj[aIndex].Interface.type = INTERFACE_NONE;
		gObj[aIndex].Interface.state = 0;
		gObj[aIndex].TargetNumber = -1;
		
	}
}



void ChangeItem::SendInfoItemCache(int aIndex)
{
	if (!OBJMAX_RANGE(aIndex))
	{
		return;
	}


	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0 */|| !this->Enable)
	{
		return;

	}

	if (lpObj->Interface.type != INTERFACE_DOIITEM)
	{

		return;
	}

	std::map<int, GROUPDOIITEM_DATA>::iterator it = this->m_GroupDoiItemData.find(lpObj->DOIITEM_IndexMix);

	BYTE send[8192];

	INFOITEM_DOIITEM_CLIENT pMsg;

	pMsg.header.set(0xD3, 0x8B, 0);

	int size = sizeof(pMsg);

	pMsg.ActiveMix = 1;

	if (!lpObj->DOIITEM_ItemChinh.IsItem()
		|| !lpObj->DOIITEM_ItemChinh.IsItem())
		//|| !lpObj->DL_ItemKetQua.IsItem()
	
	{

		pMsg.ActiveMix = 0;
	}

	gItemManager.ItemByteConvert(pMsg.ItemChinh, lpObj->DOIITEM_ItemChinh); // Set Info Item

	for (int n = 0; n < 6; n++)
	{
		gItemManager.ItemByteConvert(pMsg.ItemKetQua[n], lpObj->DOIITEM_ItemKetQua[n]); // Set Info Item
	}
	pMsg.Rate =it->second.Wcoin ;
	
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
#if (LOCKITEM)
	gItemManager.LockItemSend(aIndex, 0);
#endif

}

void ChangeItem::ProcItemSend(int aIndex, int SlotItem)
{
	if (!OBJMAX_RANGE(aIndex))
	{
		return;
	}


	LPOBJ lpObj = &gObj[aIndex];

	//gInventoryLock.Lock(aIndex);

	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0*/ || !this->Enable)
	{
		return;

	}

	if (lpObj->Interface.type != INTERFACE_DOIITEM)
	{

		return;
	}


	if (gItemManager.CheckItemMoveToTrade(lpObj, &lpObj->Inventory[SlotItem], 0) == 0)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));//
		return;
	}

	if (gItemManager.ChaosBoxHasItem(lpObj) || gItemManager.TradeHasItem(lpObj))
	{	
		return;
	}
	if (!lpObj->Inventory[SlotItem].IsItem())
	{
		//Vi tri nay khong co Item do
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));//
		return;
	}
	if (gObj[aIndex].DOIITEM_StatusMix > 0)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(6));// That Bai
		return;
	}
	//==Cache Item Chinh
	if (!lpObj->DOIITEM_ItemChinh.IsItem())
	{
		for (std::map<int, GROUPDOIITEM_DATA>::iterator it = this->m_GroupDoiItemData.begin(); it != this->m_GroupDoiItemData.end(); it++)
		{
			if (it == this->m_GroupDoiItemData.end())
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));//
				return;
			}
			if (lpObj->Inventory[SlotItem].m_Index == it->second.ItemChinh.IndexItem)

			{
				if ((it->second.ItemChinh.Level != -1 && it->second.ItemChinh.Level > lpObj->Inventory[SlotItem].m_Level)
					|| (it->second.ItemChinh.Skill != -1 && it->second.ItemChinh.Skill > lpObj->Inventory[SlotItem].m_Option1)
					|| (it->second.ItemChinh.Luck != -1 && it->second.ItemChinh.Luck > lpObj->Inventory[SlotItem].m_Option2)
					|| (it->second.ItemChinh.Option != -1 && it->second.ItemChinh.Option > lpObj->Inventory[SlotItem].m_Option3)
					|| it->second.ItemChinh.Exc != 0 && !lpObj->Inventory[SlotItem].IsExcItem())
				{
					gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(1));//
					return;
				}

				
				lpObj->DOIITEM_IndexMix = it->second.Index;
				lpObj->DOIITEM_ItemChinh = lpObj->Inventory[SlotItem];
				//=== Set Item Ket Qua
				

				lpObj->DOIITEM_ItemKetQua[0] = lpObj->Inventory[SlotItem];
				lpObj->DOIITEM_ItemKetQua[1] = lpObj->Inventory[SlotItem];
				lpObj->DOIITEM_ItemKetQua[2] = lpObj->Inventory[SlotItem];
				lpObj->DOIITEM_ItemKetQua[3] = lpObj->Inventory[SlotItem];
				lpObj->DOIITEM_ItemKetQua[4] = lpObj->Inventory[SlotItem];
				lpObj->DOIITEM_ItemKetQua[5] = lpObj->Inventory[SlotItem];

				lpObj->DOIITEM_ItemKetQua[0].m_Index = it->second.ItemKetQua.IndexItem;
				lpObj->DOIITEM_ItemKetQua[1].m_Index = it->second.ItemKetQua.IndexItem1;
				lpObj->DOIITEM_ItemKetQua[2].m_Index = it->second.ItemKetQua.IndexItem2;
				lpObj->DOIITEM_ItemKetQua[3].m_Index = it->second.ItemKetQua.IndexItem3;
				lpObj->DOIITEM_ItemKetQua[4].m_Index = it->second.ItemKetQua.IndexItem4;
				lpObj->DOIITEM_ItemKetQua[5].m_Index = it->second.ItemKetQua.IndexItem5;

				lpObj->DOIITEM_ItemKetQua[0].m_JewelOfHarmonyOption = 0;
				lpObj->DOIITEM_ItemKetQua[1].m_JewelOfHarmonyOption = 0;
				lpObj->DOIITEM_ItemKetQua[2].m_JewelOfHarmonyOption = 0;
				lpObj->DOIITEM_ItemKetQua[3].m_JewelOfHarmonyOption = 0;
				lpObj->DOIITEM_ItemKetQua[4].m_JewelOfHarmonyOption = 0;
				lpObj->DOIITEM_ItemKetQua[5].m_JewelOfHarmonyOption = 0;

				lpObj->DOIITEM_ItemKetQua[0].m_ItemOptionEx = 0;
				lpObj->DOIITEM_ItemKetQua[1].m_ItemOptionEx = 0;
				lpObj->DOIITEM_ItemKetQua[2].m_ItemOptionEx = 0;
				lpObj->DOIITEM_ItemKetQua[3].m_ItemOptionEx = 0;
				lpObj->DOIITEM_ItemKetQua[4].m_ItemOptionEx = 0;
				lpObj->DOIITEM_ItemKetQua[5].m_ItemOptionEx = 0;

				if (it->second.ItemKetQua.IndexItem == -1)lpObj->DOIITEM_ItemKetQua[0].Clear();
				if (it->second.ItemKetQua.IndexItem1 == -1)lpObj->DOIITEM_ItemKetQua[1].Clear();
				if (it->second.ItemKetQua.IndexItem2 == -1)lpObj->DOIITEM_ItemKetQua[2].Clear();
				if (it->second.ItemKetQua.IndexItem3 == -1)lpObj->DOIITEM_ItemKetQua[3].Clear();
				if (it->second.ItemKetQua.IndexItem4 == -1)lpObj->DOIITEM_ItemKetQua[4].Clear();
				if (it->second.ItemKetQua.IndexItem5 == -1)lpObj->DOIITEM_ItemKetQua[5].Clear();
				
				//=== Send Del item
				gItemManager.InventoryDelItem(aIndex, SlotItem);
				gItemManager.GCItemDeleteSend(aIndex, SlotItem, 1);
				this->SendInfoItemCache(aIndex);
				//====
				return;
				
			}
		}
		
	}
	//gInventoryLock.Unlock(aIndex);
}
void ChangeItem::BackItem(int aIndex, int BackSlot)
{
	if (!OBJMAX_RANGE(aIndex))
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	//gInventoryLock.Lock(aIndex);

	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0*/ || !this->Enable)
	{
		return;

	}
	std::map<int, GROUPDOIITEM_DATA>::iterator it = this->m_GroupDoiItemData.find(lpObj->DOIITEM_IndexMix);

	if (lpObj->Interface.type != INTERFACE_DOIITEM)
	{

		return;
	}

	//===Kiem tra thung do
	if (gItemManager.CheckItemInventorySpace(lpObj, 4, 4) == 0)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(5));
		return;
	}

	//int Slot1 = gItemManager.GetInventoryItemSlotBySerial(lpObj, lpObj->DOIITEM_ItemChinh.m_Index, lpObj->DOIITEM_ItemChinh.m_Level, lpObj->DOIITEM_ItemChinh.m_Serial);

	if ( BackSlot >= 1 && lpObj->Coin1 < it->second.Wcoin)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(2));//
		return;
	}
	//LogAdd(LOG_RED, "BackSlot %d %d", BackSlot,lpObj->DOIITEM_ItemKetQua[BackSlot - 1].m_Index);
	if (BackSlot > 1)
	{
		if (lpObj->DOIITEM_ItemKetQua[BackSlot - 1].IsItem() == 0)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
			return;
		}
	}

	BYTE SlotRecv = 0xFF;
	switch (BackSlot)
	{
		case 0: //Item Chinh
		{
			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemChinh); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for(int n=0;n < 6;n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
		}
		break;
		case 1: //Item Phu 1
		{
			if ( lpObj->DOIITEM_ItemKetQua[0].IsItem() == 0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
				return;
			}
			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[0]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;
		case 2: //Item Phu 2
		{
			if ( lpObj->DOIITEM_ItemKetQua[1].IsItem() ==0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
				return;
			}

			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[1]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;
		case 3: //Item Phu 3
		{

			if ( lpObj->DOIITEM_ItemKetQua[2].IsItem() ==0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
				return;
			}

			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[2]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;
		case 4: //Item KQ
		{
			if ( lpObj->DOIITEM_ItemKetQua[3].IsItem() ==0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
				return;
			}

			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[3]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;

		case 5: //Item KQ
		{

			if ( lpObj->DOIITEM_ItemKetQua[4].IsItem() ==0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));//
				return;
			}

			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[4]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;

		case 6: //Item KQ
		{

			if ( lpObj->DOIITEM_ItemKetQua[5].IsItem() ==0)
			{
				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessage(3));	//
				return;
			}

			if (lpObj->DOIITEM_ItemChinh.IsItem())
			{
				SlotRecv = gItemManager.InventoryInsertItem(aIndex, lpObj->DOIITEM_ItemKetQua[5]); // Roll back lai Item
				lpObj->DOIITEM_ItemChinh.Clear();
				for (int n = 0; n < 6; n++)
				{
					lpObj->DOIITEM_ItemKetQua[n].Clear();
				}
			}
			gObjInventoryCommit(aIndex); //Save Trang Thai Da Mix
		}
		break;

	default:
		break;
	}

	if ( BackSlot >= 1)
	{
		GDSetCoinSend(lpObj->Index, -it->second.Wcoin, 0, 0, "changeitem");

		char tmp[255];
		char tmp2[255];

		if (it->second.Notice == 1)
		{ //Thong Bao trong Sub
			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(4), lpObj->Name, it->second.Name);
		}
		else if (it->second.Notice == 2)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->GetMessage(4), lpObj->Name, it->second.Name);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
		}
		else if (it->second.Notice == 3)
		{ //Thong Bao Toan Sub
			wsprintf(tmp, this->GetMessage(4), lpObj->Name, it->second.Name);
			wsprintf(tmp2, "[%s] %s", gServerInfo.m_ServerName, tmp);
			GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp2);

		}

		gLog.Output(LOG_QUYDOI, "[Doi Item] Char [%s] Doi Thanh Cong Item [%s]", lpObj->Name, it->second.Name);
	}
	

	if (SlotRecv != 0xFF)
	{
		gItemManager.GCItemModifySend(aIndex, SlotRecv);
		this->SendInfoItemCache(aIndex);
	}
	//gInventoryLock.Unlock(aIndex);


}

bool ChangeItem::Dialog(LPOBJ lpObj, LPOBJ lpNpc)
{

	if (!this->Enable || lpObj->Interface.type != INTERFACE_NONE /*|| !gUserPanel.plugin_active_[7]*/)
	{
		//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0));
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 12");
		return false;
	}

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
		|| lpObj->ChaosLock != 0
		|| lpObj->SkillSummonPartyTime != 0)
	{
		return false;
	}

	if (lpNpc->Class == this->mNPCData->NPCClass &&
		lpNpc->Map == this->mNPCData->NPCMap &&
		lpNpc->X == this->mNPCData->NPCX &&
		lpNpc->Y == this->mNPCData->NPCY)
	{
		//lpObj->DL_StatusMix = TRUE;
		//====Open Window
		XULY_CGPACKET1 pMsg;
		pMsg.header.set(0xD3, 0x8A, sizeof(pMsg));
		pMsg.ThaoTac = 111;	//Open NPC
		DataSend(lpObj->Index, (BYTE*)& pMsg, pMsg.header.size);
		SetStateInterface(lpObj->Index, 1);
		return true;
	}

	return false;
}

#endif