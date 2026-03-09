#include "stdafx.h"
#include "User.h"
#include "IGMU_ViewItem.h"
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

cViewCharItems ViewCharItems;

cViewCharItems::cViewCharItems()
{
}

cViewCharItems::~cViewCharItems()
{
}

void cViewCharItems::NhanThongTinViewChar(REQUESTINFO_VIEWCHAR* lpMsg, int aIndex)
{
	if (lpMsg == NULL)
	{
		return;
	}
	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (GetTickCount() < gObj[aIndex].ClickClientSend + 1000)
	{
		return;
	}
	gObj[aIndex].ClickClientSend = GetTickCount();

	
	char sszName[11];
	memset(sszName, 0, sizeof(sszName));

	memcpy(sszName, lpMsg->NameChar, sizeof(sszName) - 1);

	LPOBJ lpTarget = gObjFind(sszName);

	if (lpTarget == 0)
	{
		return;
	}
	LPOBJ lpObj = &gObj[aIndex];

	BYTE send[4096];

	DATA_VIEWCHAR pMsg;

	pMsg.header.set(0xD7, 0x04, 0);

	int size = sizeof(pMsg);

	for (int i = 0; i < MAX_EQUIPMENT_INDEX; i++)
	{
		memset(&pMsg.Item[i], 0, sizeof(&pMsg.Item[i]));
	}
	
	memcpy(pMsg.NameChar, lpMsg->NameChar, sizeof(pMsg.NameChar));


#ifdef CHARACTER_EQUIPEMENT_EXT
	for (int i = 0; i < MAX_EQUIPMENT_INDEX; i++)
	{
		int inventoryIndex = i;

		if (i >= 12)
		{
			inventoryIndex = i + 224;
		}
		pMsg.Lock[i] = lpTarget->Inventory[inventoryIndex].m_IsLockItem;
		gItemManager.ItemByteConvert(pMsg.Item[i], lpTarget->Inventory[inventoryIndex]);
	}

#else

	for (int i = 0; i < INVENTORY_ITEMS; i++)
	{
		gItemManager.ItemByteConvert(pMsg.Item[i], lpTarget->Inventory[i]);
	}


#endif // CHARACTER_EQUIPEMENT_EXT
	
	pMsg.Class = gCharacterManager.GetCharacterClass(lpTarget->DBClass);
	pMsg.Point[0] =  lpTarget->Strength;
	pMsg.Point[1] =  lpTarget->Dexterity;
	pMsg.Point[2] =  lpTarget->Vitality;
	pMsg.Point[3] = lpTarget->Energy;
	pMsg.Point[4] =  lpTarget->Leadership;
	pMsg.ShowStats = this->ShowStats;
	if (lpTarget->GuildNumber)
	{
		memcpy(pMsg.GuildName, lpTarget->Guild->Name, sizeof(pMsg.GuildName));
		memcpy(pMsg.GuildMark, lpTarget->Guild->Mark, sizeof(pMsg.GuildMark));
	}
	else
	{
		ZeroMemory(pMsg.GuildName, sizeof(pMsg.GuildName));
		ZeroMemory(pMsg.GuildMark, sizeof(pMsg.GuildMark));
	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}


