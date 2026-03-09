#include "stdafx.h"
#include "IGMU_DropNotice.h"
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
#include "MapServerManager.h"
#include "MapManager.h"
#include "Notice.h"
#include "ServerInfo.h"
#include "ItemLevel.h"

CXTDropNotice IGMU_DropNotice;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CXTDropNotice::CXTDropNotice() // OK
{
}

CXTDropNotice::~CXTDropNotice() // OK
{

}

void CXTDropNotice::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}



	this->m_XTDropNoticeInfo.clear();

	pugi::xml_node DropNotice = file.child("NoticePickUp");
	this->Enable = DropNotice.attribute("Enabled").as_bool();
	//= Mess Load
	pugi::xml_node Message = DropNotice.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		NOTICE_DROP info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, NOTICE_DROP>(info.Index, info));
	}


	for (pugi::xml_node RuleDrop = DropNotice.child("ItemPickConfig"); RuleDrop; RuleDrop = RuleDrop.next_sibling())
	{
		for (pugi::xml_node Item = RuleDrop.child("Config"); Item; Item = Item.next_sibling())
		{
			ITEMNOTICE_INFO info;

			info.ItemIndex = SafeGetItem(GET_ITEM(Item.attribute("Type").as_int(), Item.attribute("Index").as_int()));
			info.LevelMin = Item.attribute("LevelMin").as_int();
			info.LevelMax = Item.attribute("LevelMax").as_int();
			info.Skill = Item.attribute("Skill").as_int();
			info.Luck = Item.attribute("Luck").as_int();
			info.Option = Item.attribute("Option").as_int();
			info.Exc = Item.attribute("Exc").as_int();
			info.Anc = Item.attribute("Anc").as_int();
			info.Socket = Item.attribute("Socket").as_int();
			info.NoticeType = Item.attribute("NoticeType").as_int();

			this->m_XTDropNoticeInfo.push_back(info);
			
		}
	}
	LogAdd(LOG_GREEN, "NoticePickUp %d size this->Enable %d", this->m_XTDropNoticeInfo.size(), this->Enable);
}


char* CXTDropNotice::GetMessage(int index) // OK
{
	std::map<int, NOTICE_DROP>::iterator it = this->m_MessageInfoBP.find(index);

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

void CXTDropNotice::PickUpNotice(LPOBJ lpObj, CItem* lpItem) // OK
{
	
	if (!this->Enable)
	{
		return;
	}

	for(std::vector<ITEMNOTICE_INFO>::iterator it=this->m_XTDropNoticeInfo.begin();it != this->m_XTDropNoticeInfo.end();it++)
	{
		if(it->ItemIndex != -1 && it->ItemIndex != lpItem->m_Index)
		{
			continue;
		}

		if (it->Skill != -1 && it->Skill != lpItem->m_Option1)
		{
			continue;
		}
		
		if (it->Option != -1 && it->Option > lpItem->m_Option3)
		{
			continue;
		}
		
		if (it->Luck != -1 && it->Luck != lpItem->m_Option2)
		{
			continue;
		}
		
		if (it->Exc != -1 && !lpItem->IsExcItem())
		{
			continue;
		}
		
		if (it->Anc != -1 && !lpItem->IsSetItem())
		{
			continue;
		}
		
		if (it->Socket != -1 && !lpItem->IsSocketItem())
		{
			continue;
		}
		if (it->LevelMin != -1 && it->LevelMax != -1)
		{
			if ((lpItem->m_Level < it->LevelMin) || (lpItem->m_Level > it->LevelMax))
			{
				continue;
			}
		}

		char tmp[255];
		char tmp2[255];
		wsprintf(tmp, this->GetMessage(0), lpObj->Name, gItemLevel.GetItemName(lpItem->m_Index, lpItem->m_Level),gMapManager.GetMapName(lpObj->Map));
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 43");
		switch (it->NoticeType)
		{
			case 0:
			{
				gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, tmp);
			}
			break;
			case 1:
			{
				GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp);
			}
			break;
			case 2:
			{
				wsprintf(tmp2, "%s %s", gServerInfo.m_ServerName, tmp);
				GDGlobalNoticeSend(gMapServerManager.GetMapServerGroup(), 0, 0, 0, 0, 0, 0, tmp2);
			}
			break;
			case 3:
			{
				PostMessage4("Pick", "%s", tmp);
			}
			break;
		
			default:
				break;
		}
	}
}
