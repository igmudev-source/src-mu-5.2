#include "stdafx.h"
#include "CommandManager.h"
#include "IGMU_autohp.h"
#include "GensSystem.h"
#include "Log.h"
#include "Map.h"
#include "MapManager.h"
#include "MemScript.h"
#include "Message.h"
#include "Notice.h"
#include "ServerInfo.h"
#include "Util.h"
#include "Viewport.h"

CAUTOHP gAUTOHP;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CAUTOHP::CAUTOHP() // OK
{
}

CAUTOHP::~CAUTOHP() // OK
{

}

void CAUTOHP::AutoHp(LPOBJ lpObj) // OK
{
	if (!lpObj->AUTOHP)
	{
		return;
	}

	// ===== TICK GUARD (QUAN TRỌNG) =====
	DWORD now = GetTickCount();

	if (lpObj->AutoHPTick > now)
	{
		return;
	}

	// set tick tiếp theo
	lpObj->AutoHPTick = now + gServerInfo.AutoRecoveryPotionDelay;

	// ===== AUTO HP / MP =====
	if (gServerInfo.AutoRecoveryPotionPercent == 0)
	{
		return;
	}

	bool inTown = gServerInfo.InSafeZone(lpObj->Index);

	if (inTown)
	{
		return;
	}

	int HPValue = (int)(((lpObj->MaxLife + lpObj->AddLife) *
		gServerInfo.AutoRecoveryPotionPercent) / 100);

	// ===== AUTO HP =====
	if (gServerInfo.AutoRecoveryPotionPercent && lpObj->Life > 0 /*&& lpObj->Life < HPValue*/)
	{
		PMSG_ITEM_USE_RECV pMsg;
		pMsg.header.set(0x26, sizeof(pMsg));
		pMsg.SourceSlot = 0xFF;

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 3), -1) : pMsg.SourceSlot);

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 2), -1) : pMsg.SourceSlot);

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 1), -1) : pMsg.SourceSlot);

		pMsg.TargetSlot = 0xFF;
		pMsg.type = 0;

		if (INVENTORY_FULL_RANGE(pMsg.SourceSlot))
		{
			gItemManager.CGItemUseRecv(&pMsg, lpObj->Index);
			return; // dùng xong thì chờ tick tiếp
		}
	}

	int MNValue = (int)(((lpObj->MaxMana + lpObj->AddMana) *
		gServerInfo.AutoRecoveryPotionPercent) / 100);

	// ===== AUTO MP =====
	if (gServerInfo.AutoRecoveryPotionMana && lpObj->Mana > 0 && lpObj->Mana < MNValue)
	{
		PMSG_ITEM_USE_RECV pMsg;
		pMsg.header.set(0x26, sizeof(pMsg));
		pMsg.SourceSlot = 0xFF;

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 6), -1) : pMsg.SourceSlot);

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 5), -1) : pMsg.SourceSlot);

		pMsg.SourceSlot = ((pMsg.SourceSlot == 0xFF) ?
			gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 4), -1) : pMsg.SourceSlot);

		pMsg.TargetSlot = 0xFF;
		pMsg.type = 0;

		if (INVENTORY_FULL_RANGE(pMsg.SourceSlot))
		{
			gItemManager.CGItemUseRecv(&pMsg, lpObj->Index);
			return;
		}
	}
}

void CAUTOHP::MainProc() // OK
{
	for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
	{
		if (gObjIsConnectedGP(n) != 0)
		{
			gAUTOHP.AutoHp(&gObj[n]);
		}
	}
}

bool CAUTOHP::CommandHp(LPOBJ lpObj)
{
	if (lpObj->Interface.use != 0 || lpObj->Teleport != 0 || lpObj->DieRegen != 0 || lpObj->PShopOpen != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(659));
		return 0;
	}

	if (lpObj->AUTOHP == 1)
	{
		lpObj->AUTOHP = 0;
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "AUTO Potion OFF");
		return 0;
	}
	else
	{
		lpObj->AUTOHP = 1;
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "AUTO Potion ON");
		return 1;
	}
}