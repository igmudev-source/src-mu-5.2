#include "stdafx.h"
#include "User.h"
#include "IGMU_RenderColor.h"
#include "ItemManager.h"
#include "CommandManager.h"
#include "Notice.h"
#include "Message.h"
#include "GameMain.h"
#include "Util.h"
#include "CashShop.h"
#include "DSProtocol.h"
#include "Trade.h"
#include "Guild.h"
#include "Viewport.h"
#include "GuildClass.h"

cIGMURenderColor IGMU_RenderColor;

cIGMURenderColor::cIGMURenderColor()
{
}

cIGMURenderColor::~cIGMURenderColor()
{
}


void cIGMURenderColor::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}

	this->m_RenderItemColor.clear();

	pugi::xml_node CustomArrow = file.child("RennderColor");
	this->Enable = CustomArrow.attribute("Enable").as_int();

	this->m_MessageInfo.clear();

	pugi::xml_node Message = file.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_COLOR info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfo.insert(std::pair<int, MESSAGE_COLOR>(info.Index, info));
	}

	for (pugi::xml_node ItemColor = CustomArrow.child("Item"); ItemColor; ItemColor = ItemColor.next_sibling())
	{

		RENDER_COLOR info;

		info.ItemIndexMin = ItemColor.attribute("ItemIndexMin").as_int();
		info.ItemIndexMax = ItemColor.attribute("ItemIndexMax").as_int();
		info.PriceWC = ItemColor.attribute("PriceWC").as_int();
		info.PriceWP = ItemColor.attribute("PriceWP").as_int();
		info.PriceGP = ItemColor.attribute("PriceGP").as_int();
		info.TicketID = ItemColor.attribute("TicketID").as_int();
		info.TicketLevel = ItemColor.attribute("TicketLevel").as_int();
		info.TicketCount = ItemColor.attribute("TicketCount").as_int();

		this->m_RenderItemColor.push_back(info);
	}
	//LogAdd(LOG_RED, "RenderItem Active Size %d", this->m_RenderItemColor.size());

}


char* cIGMURenderColor::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_COLOR>::iterator it = this->m_MessageInfo.find(index);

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



void cIGMURenderColor::SendListItemRender(int Index)
{
	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	if (!this->m_RenderItemColor.size())
	{
		return;
	}
	LPOBJ lpObj = &gObj[Index];



	BYTE send[4096];

	VCSEV_COUNTLIST pMsg;
	pMsg.header.set(0xD7, 0x48, sizeof(pMsg));

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	for (int i = 0; i < this->m_RenderItemColor.size(); i++)
	{

		if (size + sizeof(this->m_RenderItemColor[i]) > 4096)
		{
			return;
		}
		memcpy(&send[size], &this->m_RenderItemColor[i], sizeof(this->m_RenderItemColor[i]));
		size += sizeof(this->m_RenderItemColor[i]);

		pMsg.Count++;
	}
	if (pMsg.Count > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);

		pMsg.header.size[1] = SET_NUMBERLB(size);

		memcpy(send, &pMsg, sizeof(pMsg));
		DataSend(Index, send, size);
	}
}



RENDER_COLOR* cIGMURenderColor::GetRenderColorByItemIndex(int itemIndex)
{
	for (std::vector<RENDER_COLOR>::iterator it = m_RenderItemColor.begin(); it != m_RenderItemColor.end(); ++it)
	{
		if (itemIndex >= it->ItemIndexMin && itemIndex <= it->ItemIndexMax)
		{
			return &(*it);
		}
	}
	return NULL;
}

void cIGMURenderColor::XuLyNhuomMau(XULY_CGPACKET_RENDER* lpMsg, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	GCLifeSend(aIndex, 0xFD, (BYTE)lpObj->Life, lpObj->Shield);

	if (lpObj->DieRegen != 0)
	{
		return;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		return;
	}

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		return;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->slot) == 0)
	{
		return;
	}

	CItem* lpItem = &lpObj->Inventory[lpMsg->slot];

	if (lpItem->IsItem() == 0)
	{
		return;
	}

	RENDER_COLOR* pRenderColor = this->GetRenderColorByItemIndex(lpItem->m_Index);
	if (pRenderColor != NULL)
	{
		if (lpObj->Coin1 < pRenderColor->PriceWC)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), BNumberFormat(pRenderColor->PriceWC), "WC");
			return;
		}

		if (lpObj->Coin2 < pRenderColor->PriceWP)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), BNumberFormat(pRenderColor->PriceWP), "WP");
			return;
		}

		if (lpObj->Coin3 < pRenderColor->PriceGP)
		{
			gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), BNumberFormat(pRenderColor->PriceGP), "GP");
			return;
		}

		int count = gItemManager.GetInventoryItemCount(lpObj, pRenderColor->TicketID, pRenderColor->TicketLevel);

		if (count < pRenderColor->TicketCount)
		{
			gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), BNumberFormat(pRenderColor->TicketCount), gItemManager.GetItemName(pRenderColor->TicketID));
			return;
		}

		if (pRenderColor->PriceWC > 0 || pRenderColor->PriceWP > 0 || pRenderColor->PriceGP > 0)
		{
			GDSetCoinSend(lpObj->Index, pRenderColor->PriceWC, pRenderColor->PriceWP, pRenderColor->PriceGP, "Nhuom Mau ITem");

		}

		gItemManager.DeleteInventoryItemCount(lpObj, pRenderColor->TicketID, pRenderColor->TicketLevel, pRenderColor->TicketCount);

		lpItem->m_LoadLockItem = 1;
		lpItem->m_RenderColor = lpMsg->render_glow;

		gItemManager.SendStatusItemLock(lpObj,aIndex, lpMsg->slot, 0 );

		gItemManager.LockItemSaveSend(aIndex);
	}
	else
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(1));
	}
}