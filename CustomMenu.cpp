// CustomMenu.cpp: implementation of the CCustomMenu class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "CustomMenu.h"
#include "MemScript.h"
#include "Util.h"
#include "Protect.h"
#include "UserPanel.h"

CCustomMenu gCustomMenu;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CCustomMenu::CCustomMenu()
{
	this->Init();
}


CCustomMenu::~CCustomMenu()
{
}

void CCustomMenu::Init()
{
	this->m_CustomMenuInfo.clear();
}

bool CompareMenuOrder(const CUSTOM_MENU_INFO& a, const CUSTOM_MENU_INFO& b)
{
	return a.Order < b.Order;
}


void CCustomMenu::LoadFileXML(char* FilePath)
{
	this->Init();
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) 
	{
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	int index = 0;
	//--
	//pugi::xml_node oCustomPlugin = file.child("PluginPanelSettings");
	////pugi::xml_node ListPlugin = oCustomPlugin.child("ListPlugin");
	//for (pugi::xml_node Plugin = oCustomPlugin.child("Plugin"); Plugin; Plugin = Plugin.next_sibling())
	//{
	//	CUSTOM_PLUGIN_INFO info = { 0 };
	//	info.Active = Plugin.attribute("Active").as_int();
	//	strncpy_s(info.MenuName, Plugin.attribute("PluginName").as_string(), sizeof(info.MenuName));
	//	info.i = index;
	//	index++;
	//	this->m_CustomPluginInfo.push_back(info);
	//}
	//LogAdd(LOG_BLUE, "[PluginName] Data (%d)", this->m_CustomPluginInfo.size());
	//--
	pugi::xml_node oCustomMenu = file.child("MenuPanelSettings");
	//pugi::xml_node ListMenu = oCustomMenu.child("ListMenu");
	for (pugi::xml_node MobID = oCustomMenu.child("Button"); MobID; MobID = MobID.next_sibling())
	{
		CUSTOM_MENU_INFO info = { 0 };
		info.Active = MobID.attribute("Active").as_int();
		//strncpy_s(info.MenuName, MobID.attribute("Name").as_string(), sizeof(info.MenuName));
		strncpy_s(info.MenuName, sizeof(info.MenuName), MobID.attribute("Name").as_string(), _TRUNCATE);

		//info.i = index;
		//index++;
		info.i = MobID.attribute("Param").as_int();       // ID chức năng
		info.Order = MobID.attribute("Order").as_int(0);

		this->m_CustomMenuInfo.push_back(info);
	}

	std::sort(this->m_CustomMenuInfo.begin(), this->m_CustomMenuInfo.end(), CompareMenuOrder);


	LogAdd(LOG_BLUE, "[MenuPanelSettings] Data (%d)", this->m_CustomMenuInfo.size());
	//--
	//pugi::xml_node oCustomConfig = file.child("IGMUSettings");
	////pugi::xml_node ListConfig = oCustomConfig.child("ListSettings");
	//for (pugi::xml_node Config = oCustomConfig.child("Config"); Config; Config = Config.next_sibling())
	//{
	//	CUSTOM_CONFIG_INFO info = { 0 };
	//	info.Active = Config.attribute("Config").as_int();
	//	strncpy_s(info.MenuName, Config.attribute("Name").as_string(), sizeof(info.MenuName));
	//	info.i = index;
	//	index++;
	//	this->m_CustomConfigInfo.push_back(info);
	//}

	//LogAdd(LOG_BLUE, "[IGMUSettings] Data (%d)",  this->m_CustomConfigInfo.size());
}


void CCustomMenu::SendMenu(int Index)
{
	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	if (!this->m_CustomMenuInfo.size())
	{
		return;
	}
	LPOBJ lpObj = &gObj[Index];
	BYTE send[4096];

	VCSEV_COUNTLIST pMsg;
	pMsg.header.set(0xD7, 0x91, sizeof(pMsg));

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	for (int i = 0; i < this->m_CustomMenuInfo.size(); i++)
	{
		if (this->m_CustomMenuInfo[i].Active == 0)
		{
			continue;
		}
		if (size + sizeof(this->m_CustomMenuInfo[i]) > 4096)
		{
			return;
		}
		memcpy(&send[size], &this->m_CustomMenuInfo[i], sizeof(this->m_CustomMenuInfo[i]));
		size += sizeof(this->m_CustomMenuInfo[i]);

		pMsg.Count++;
	}


	pMsg.header.size[0] = SET_NUMBERHB(size);

	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(Index, send, size);
}
