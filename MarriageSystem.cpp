#include "stdafx.h"
#if MARRIAGE
#include "MarriageSystem.h"
#include "CommandManager.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "ItemManager.h"
#include "Log.h"
#include "Map.h"
#include "Message.h"
#include "Notice.h"
#include "ServerInfo.h"
#include "Util.h"
#include "UserPanel.h"

CMarriageSystem gMarriageSystem;

CMarriageSystem::CMarriageSystem() // OK
{

}

CMarriageSystem::~CMarriageSystem(){

}

void CMarriageSystem::Load(char * path){
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);
	if (res.status != pugi::status_ok){
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}
	this->m_MarriageWeedingGift.clear();
	pugi::xml_node MarriageSystem = file.child("MarriageSystem");
	this->m_AllowHomosexualMarriage = MarriageSystem.attribute("AllowHomosexualMarriage").as_int();
	pugi::xml_node Location = MarriageSystem.child("Location");
	this->m_MapNumber = Location.attribute("MapNumber").as_int();
	this->m_MapStartX = Location.attribute("StartX").as_int();
	this->m_MapStartY = Location.attribute("StartY").as_int();
	this->m_MapEndX = Location.attribute("EndX").as_int();
	this->m_MapEndY = Location.attribute("EndY").as_int();
	this->m_NPCMarriageID = Location.attribute("NpcShopID").as_int();
	pugi::xml_node Wedding = MarriageSystem.child("Wedding");
	this->m_WeddingEnable = Wedding.attribute("RequireItem").as_int();
	this->m_WeddingItemIndex = SafeGetItem(GET_ITEM(Wedding.attribute("ItemCat").as_int(), Wedding.attribute("ItemIndex").as_int()));
	this->m_WeddingItemLevel = Wedding.attribute("ItemLevel").as_int();
	this->m_WeddingItemCount = Wedding.attribute("ItemCount").as_int();
	
	pugi::xml_node Divorce = MarriageSystem.child("Divorce");
	this->m_DivorseEnable = Divorce.attribute("RequireItem").as_int();
	this->m_DivorseItemIndex = SafeGetItem(GET_ITEM(Divorce.attribute("ItemCat").as_int(), Divorce.attribute("ItemIndex").as_int()));
	this->m_DivorseItemLevel = Divorce.attribute("ItemLevel").as_int();
	this->m_DivorseItemCount = Divorce.attribute("ItemCount").as_int();
	//
	pugi::xml_node Buff = MarriageSystem.child("WeddingBuff");
	this->BuffMarry = Buff.attribute("Enable").as_int();
	this->BuffID = Buff.attribute("BuffID").as_int();
	this->Buff1 = Buff.attribute("Buff1").as_int();
	this->Buff2 = Buff.attribute("Buff2").as_int();
	this->Buff3 = Buff.attribute("Buff3").as_int();
	this->Buff4 = Buff.attribute("Buff4").as_int();

	pugi::xml_node WeddingGift = MarriageSystem.child("WeddingGift");
	for (pugi::xml_node Item = WeddingGift.child("Item"); Item; Item = Item.next_sibling()){
		if (WeddingGift.attribute("Enable").as_int() == 0){
			return;
		}
		MARRIAGE_WEDDING_GIFT_INFO info;
		info.Index = SafeGetItem(GET_ITEM(Item.attribute("Cat").as_int(), Item.attribute("Index").as_int()));
		info.Level = Item.attribute("Level").as_int();
		info.Durability = Item.attribute("Durability").as_int();
		info.Skill = Item.attribute("Skill").as_int();
		info.Luck = Item.attribute("Luck").as_int();
		info.Option = Item.attribute("Option").as_int();
		info.Exc = Item.attribute("Exc").as_int();
		info.Set = Item.attribute("Set").as_int();
		info.Socket = Item.attribute("SocketCount").as_int();
		info.Duration = Item.attribute("Duration").as_int();
		this->m_MarriageWeedingGift.push_back(info);
	}
}

bool CMarriageSystem::CommandPropuse(LPOBJ lpObj, char* arg)
{
	char name[11] = { 0 };

	gCommandManager.GetString(arg, name, sizeof(name), 0);
	LPOBJ lpTarget = gObjFind(name);

	if (lpTarget == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2916));
		return 0;
	}
	if (lpObj->Index == lpTarget->Index)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2915));
		return 0;
	}
	if (lpObj->Interface.use != 0 || lpTarget->Interface.use != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2899));
		return 0;
	}
	if (lpObj->Married != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2914), lpObj->MarryName);
		return 0;
	}
	if (lpTarget->Married != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2913), lpTarget->Name);
		return 0;
	}
	if (this->CheckSex(lpObj) == this->CheckSex(lpTarget) && this->m_AllowHomosexualMarriage == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2912));
		return 0;
	}

	if (this->CheckPosition(lpObj, lpTarget) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2901));
		return 0;
	}
	if (this->CheckWeddingRequerimentItem(lpObj) == 0 || this->CheckWeddingRequerimentItem(lpTarget) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2902), this->m_WeddingItemCount, gItemManager.GetItemName(this->m_WeddingItemIndex), this->m_WeddingItemLevel);
		return 0;
	}
	GCServerCommandSend(lpObj->Index, 58, SET_NUMBERHB(lpObj->Index), SET_NUMBERLB(lpObj->Index));
	GCServerCommandSend(lpTarget->Index, 58, SET_NUMBERHB(lpTarget->Index), SET_NUMBERLB(lpTarget->Index));
	lpTarget->MarryRequested = 1;
	lpTarget->MarryRequestIndex = lpObj->Index;
	lpTarget->MarryRequestTime = GetTickCount();
	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2910));
	gNotice.GCNoticeSend(lpTarget->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2911), lpObj->Name);
	gLog.Output(LOG_COMMAND, "[CommandMarry][%s][%s] Request of marry to [%s][%s]", lpObj->Account, lpObj->Name, lpTarget->Account, lpTarget->Name);
	return 1;
}

bool CMarriageSystem::CommandAccept(LPOBJ lpObj)
{
	if (lpObj->MarryRequested != 1)
	{
		return 0;
	}
	if (GetTickCount() - lpObj->MarryRequestTime > 60000)
	{
		lpObj->MarryRequested = 0;
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(3898));
		return 0;
	}
	if (lpObj->Interface.use != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(3899));
		return 0;
	}
	LPOBJ lpTarget = &gObj[lpObj->MarryRequestIndex];
	if (lpTarget == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2900));
		return 0;
	}
	if (this->CheckPosition(lpObj, lpTarget) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2901));
		return 0;
	}
	if (this->CheckWeddingRequerimentItem(lpObj) == 0 || this->CheckWeddingRequerimentItem(lpTarget) == 0){
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2902), this->m_WeddingItemCount, gItemManager.GetItemName(this->m_WeddingItemIndex), this->m_WeddingItemLevel);
		return 0;
	}
	lpObj->Married = 1;
	lpObj->MarryRequestIndex = 0;
	lpObj->MarryRequestTime = 0;
	strcpy_s(lpObj->MarryName, lpTarget->Name);
	GDCharacterInfoSaveSend(lpObj->Index);
	this->DeleteWeddingRequerimentItem(lpObj);
	this->GiveWeddingGift(lpObj);
	lpTarget->Married = 1;
	lpTarget->MarryRequestIndex = 0;
	lpTarget->MarryRequestTime = 0;
	strcpy_s(lpTarget->MarryName, lpObj->Name);
	GDCharacterInfoSaveSend(lpTarget->Index);
	this->DeleteWeddingRequerimentItem(lpTarget);
	this->GiveWeddingGift(lpTarget);
	for (int n = 0; n < 20; n++){
		GCServerCommandSend(lpObj->Index, 0, (lpObj->X + (((GetLargeRand() % 5) * 2) - 4)), (lpObj->Y + (((GetLargeRand() % 5) * 2) - 4)));
	}

	//LogAdd(LOG_RED, "Marry %d %s - %d %s", lpObj->Married, lpObj->Name, lpTarget->Married, lpTarget->Name);

	gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2903), lpTarget->Name);
	gNotice.GCNoticeSend(lpTarget->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2903), lpObj->Name);
	gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2904), lpObj->Name, lpTarget->Name);
	gLog.Output(LOG_COMMAND, "[CommandMarry][%s][%s] New marriage with [%s][%s]", lpObj->Account, lpObj->Name, lpTarget->Account, lpTarget->Name);
	return 1;
}

bool CMarriageSystem::CommandDivorce(LPOBJ lpObj){
	if (lpObj->Married == 0)
	{
		return 0;
	}
	if (lpObj->Interface.use != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2905));
		return 0;
	}
	if (this->CheckDivorceRequerimentItem(lpObj) == 0){
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2906), this->m_DivorseItemCount, gItemManager.GetItemName(this->m_DivorseItemIndex), this->m_DivorseItemLevel);
		return 0;
	}
	LPOBJ lpTarget = gObjFind(lpObj->MarryName);
	if (lpTarget == 0)
	{
		SDHP_COMMAND_DIVORCE_SEND pMsg;
		pMsg.header.set(0x0F, 0x02, sizeof(pMsg));
		pMsg.index = lpObj->Index;
		memcpy(pMsg.name, lpObj->MarryName, sizeof(pMsg.name));
		gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);
	}else{
		lpTarget->Married = 0;
		memset(lpTarget->MarryName, 0, sizeof(lpTarget->MarryName));
		GDCharacterInfoSaveSend(lpTarget->Index);
		gNotice.GCNoticeSend(lpTarget->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2907));
	}
	gLog.Output(LOG_COMMAND, "[CommandDivorce][%s][%s] He divorces to [%s]", lpObj->Account, lpObj->Name, lpObj->MarryName);
	lpObj->Married = 0;
	memset(lpObj->MarryName, 0, sizeof(lpObj->MarryName));
	GDCharacterInfoSaveSend(lpObj->Index);
	gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, gMessage.GlobalText(2907));
	this->DeleteDivorceRequerimentItem(lpObj);
	return 1;
}

bool CMarriageSystem::CommandTrackMarry(LPOBJ lpObj)
{
	if (lpObj->Married == 0)
	{
		return 0;
	}
	LPOBJ lpTarget = gObjFind(lpObj->MarryName);

	if (lpTarget == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2908));
		return 0;
	}
	if (lpObj->Interface.use != 0 || KALIMA_MAP_RANGE(lpTarget->Map) != 0 || CA_MAP_RANGE(lpTarget->Map) != 0 || DS_MAP_RANGE(lpTarget->Map) != 0 || BC_MAP_RANGE(lpTarget->Map) != 0 || CC_MAP_RANGE(lpTarget->Map) != 0 || IT_MAP_RANGE(lpTarget->Map) != 0 || DA_MAP_RANGE(lpTarget->Map) != 0 || DG_MAP_RANGE(lpTarget->Map) != 0 || IG_MAP_RANGE(lpTarget->Map) != 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2909));
		return 0;
	}
	gObjTeleport(lpObj->Index, lpTarget->Map, lpTarget->X, lpTarget->Y);
	gLog.Output(LOG_COMMAND, "[CommandMarryTrack][%s][%s] - Follow couple", lpObj->Account, lpObj->Name);
	return 1;
}

bool CMarriageSystem::CheckSex(LPOBJ lpObj){
	return (lpObj->Class == CLASS_FE || lpObj->Class == CLASS_SU) ? 1 : 0;
}

bool CMarriageSystem::CheckPosition(LPOBJ lpObj, LPOBJ lpTarget){
	int aX = lpObj->X, aY = lpObj->Y, aM = lpObj->Map, uX = lpTarget->X, uY = lpTarget->Y, uM = lpTarget->Map;
	if ((aX >= this->m_MapStartX && aX <= this->m_MapEndX) && (aY >= this->m_MapStartY && aY <= this->m_MapEndY) && (uX >= this->m_MapStartX && uX <= this->m_MapEndX) && (uY >= this->m_MapStartY && uY <= this->m_MapEndY)){
		return 1;
	}
	return 0;
}

bool CMarriageSystem::CheckWeddingRequerimentItem(LPOBJ lpObj){
	return (this->m_WeddingEnable == 0) ? 1 : (gItemManager.GetInventoryItemCount(lpObj, this->m_WeddingItemIndex, this->m_WeddingItemLevel)<this->m_WeddingItemCount) ? 0 : 1;
}

void CMarriageSystem::DeleteWeddingRequerimentItem(LPOBJ lpObj){
	if (this->m_WeddingEnable == 0){
		return;
	}
	int Count = 0;
	for (int i = INVENTORY_WEAR_SIZE; i<INVENTORY_MAIN_SIZE; i++){
		if (lpObj->Inventory[i].IsItem() == TRUE){
			if (Count == this->m_WeddingItemCount){
				break;
			}
			if (lpObj->Inventory[i].m_Index == this->m_WeddingItemIndex && lpObj->Inventory[i].m_Level == this->m_WeddingItemLevel){
				gItemManager.InventoryDelItem(lpObj->Index, i);
				gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
				Count++;
			}
		}
	}
}

bool CMarriageSystem::CheckDivorceRequerimentItem(LPOBJ lpObj){
	return (this->m_DivorseEnable == 0) ? 1 : (gItemManager.GetInventoryItemCount(lpObj, this->m_DivorseItemIndex, this->m_DivorseItemLevel)<this->m_DivorseItemCount) ? 0 : 1;
}

void CMarriageSystem::DeleteDivorceRequerimentItem(LPOBJ lpObj){
	if (this->m_DivorseEnable == 0){
		return;
	}
	int Count = 0;
	for (int i = INVENTORY_WEAR_SIZE; i<INVENTORY_MAIN_SIZE; i++){
		if (lpObj->Inventory[i].IsItem() == TRUE){
			if (Count == this->m_DivorseItemCount){
				break;
			}
			if (lpObj->Inventory[i].m_Index == this->m_DivorseItemIndex && lpObj->Inventory[i].m_Level == this->m_DivorseItemLevel){
				gItemManager.InventoryDelItem(lpObj->Index, i);
				gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);
				Count++;
			}
		}
	}
}

void CMarriageSystem::GiveWeddingGift(LPOBJ lpObj){
	for (std::vector<MARRIAGE_WEDDING_GIFT_INFO>::iterator It = this->m_MarriageWeedingGift.begin(); It != this->m_MarriageWeedingGift.end(); It++){
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };
		for (int u = 0; u < It->Socket && It->Socket <= MAX_SOCKET_OPTION; u++){
			ItemSocketOption[u] = 0xFE;
		}
		GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, It->Index, It->Level, It->Durability, It->Skill, It->Luck, It->Option, -1, It->Exc, It->Set, 0, 0, ItemSocketOption, 0xFF, (((It->Duration * 60)>0) ? ((DWORD)time(0) + (It->Duration * 60)) : 0));
	}
}

void CMarriageSystem::AddBuffMarry(LPOBJ lpObj)
{
	
	if (this->BuffMarry == 0) 
	{
		return;
	}
	
	if (OBJECT_RANGE(lpObj->Index) == 0)
	{
		
		return;
	}

	if (lpObj->Type != OBJECT_USER)
	{
		//LogAdd(LOG_RED, "AddEffectForTop 3");
		return;
	}

	//if (gEffectManager.CheckEffect(lpObj, EFFECT_BUFF_MARRIAGE))
	//{
		gEffectManager.DelEffect(lpObj, EFFECT_BUFF_MARRIAGE);
		//LogAdd(LOG_GREEN, "[%s] Del EFFECT_BUFF_MARRIAGE", lpObj->Name);

	//}


	// ✅ Kiểm tra chắc chắn người chơi đã kết hôn và có tên vợ/chồng
	if (lpObj->Married != 0 && strlen(lpObj->MarryName) > 0)
	{
		gEffectManager.AddEffect(lpObj, 1, EFFECT_BUFF_MARRIAGE, 0, this->Buff1, this->Buff2, this->Buff3, this->Buff4);

		LogAdd(LOG_GREEN, "[%s] Add Buff Marry: Buff1 : %d / Buff2: %d / Buff3: %d / Buff4: %d", lpObj->Name, this->Buff1, this->Buff2, this->Buff3, this->Buff4);
	}

}
#endif