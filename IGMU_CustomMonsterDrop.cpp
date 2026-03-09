#include "stdafx.h"
#include "IGMU_CustomMonsterDrop.h"
#include "BonusManager.h"
#include "CrywolfSync.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "ItemOptionRate.h"
#include "MemScript.h"
#include "Monster.h"
#include "RandomManager.h"
#include "Util.h"
#include "MapManager.h"
#include "ItemBagManager.h"
#include "Notice.h"

CXTCustomDrop IGMU_CustomDrop;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CXTCustomDrop::CXTCustomDrop() // OK
{
}

CXTCustomDrop::~CXTCustomDrop() // OK
{

}

void CXTCustomDrop::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}



	this->m_XTCustomDropInfo.clear();

	pugi::xml_node CustomDrop = file.child("KillDrop");
	this->Enable = CustomDrop.attribute("Enable").as_int();
	//= Mess Load
	pugi::xml_node Message = CustomDrop.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MOBKILL_MSG info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, MOBKILL_MSG>(info.Index, info));
	}


	for (pugi::xml_node RuleDrop = CustomDrop.child("KillDropConfig"); RuleDrop; RuleDrop = RuleDrop.next_sibling())
	{
		for (pugi::xml_node Item = RuleDrop.child("Config"); Item; Item = Item.next_sibling())
		{
			MOBKILL_INFO info;


			info.MapNumber = Item.attribute("IDMap").as_int();
			info.MonsterClass = Item.attribute("MonsterIndex").as_int();
			info.MonsterLevelMin = Item.attribute("MonsterMinLevel").as_int();
			info.MonsterLevelMax = Item.attribute("MonsterMaxLevel").as_int();
			info.Count = Item.attribute("Count").as_int();
			info.ItemBagIndex = Item.attribute("IdItemBag").as_int();
			this->m_XTCustomDropInfo.push_back(info);
		}
	}
	if (this->Enable == 1)
	{
		LogAdd(LOG_GREEN, "KillDrop Active Size %d", this->m_XTCustomDropInfo.size());
	}
}


char* CXTCustomDrop::GetMessage(int index) // OK
{
	std::map<int, MOBKILL_MSG>::iterator it = this->m_MessageInfoBP.find(index);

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

void CXTCustomDrop::DropItem(LPOBJ lpObj,LPOBJ lpTarget) // OK
{
	if (this->Enable == 0)
	{
		return;
	}

	CRandomManager RandomManager;

	for(std::vector<MOBKILL_INFO>::iterator it=this->m_XTCustomDropInfo.begin();it != this->m_XTCustomDropInfo.end();it++)
	{
		if(it->MapNumber != -1 && it->MapNumber != lpObj->Map)
		{
			continue;
		}

		if(it->MonsterClass != -1 && it->MonsterClass != lpObj->Class)
		{
			continue;
		}

		if(it->MonsterLevelMin != -1 && it->MonsterLevelMin > lpObj->Level)
		{
			continue;
		}

		if(it->MonsterLevelMax != -1 && it->MonsterLevelMax < lpObj->Level)
		{
			continue;
		}

		lpTarget->KillCountCustom++;
		gNotice.GCNoticeSend(lpTarget->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), lpTarget->KillCountCustom, it->Count);//
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 39");

		if (it->Count == lpTarget->KillCountCustom)
		{
			if (it->ItemBagIndex != -1)
			{
				gItemBagManager.DropItemByIndexItemBag(it->ItemBagIndex, lpTarget); //Gui Item cho NV
				gNotice.GCNoticeSend(lpTarget->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(1), lpTarget->Name);//
			}
			this->ClearKill(lpTarget);
		}
	}
}


void CXTCustomDrop::ClearKill(LPOBJ lpObj) // OK
{

	if (lpObj->Type != OBJECT_USER || lpObj->m_OfflineMode != 0 /*|| lpObj->IsFakeOnline != 0*/ /*|| lpObj->Helper.Offline == 1*/)
	{
		return;
	}
	lpObj->KillCountCustom = 0;
}