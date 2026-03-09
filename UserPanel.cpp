#include "stdafx.h"
#include "UserPanel.h"
#include "Util.h"
#include "ServerInfo.h"
#include "ObjectManager.h"


#if (UserPanel)
CUserPanel gUserPanel;

void CUserPanel::Init()
{
	for (int i=0;i<BUTTONS_COUNT;i++)
	{
		this->buttons_active_[i] = 0;
		this->plugin_active_[i]  = 0;
		this->Config_active_[i]  = 0;
	}

}

void CUserPanel::Load(char* path)
{
	pugi::xml_document file;
	const pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}

	//this->Init();

	const pugi::xml_node plugin_panel = file.child("PanelSettings");

	int counter = 0;
	
	for (auto plugin = plugin_panel.child("Feature"); plugin; plugin = plugin.next_sibling())
	{
		if (counter >= BUTTONS_COUNT)
		{
			break;
		}

		strcpy_s(this->plugin_text_[counter], plugin.attribute("Name").as_string());

		this->plugin_active_[counter] = plugin.attribute("Active").as_int();

		counter++;
	}
	///
	const pugi::xml_node user_panel = file.child("MenuPanelSettings");

	int counter1 = 0;

	for (auto button = user_panel.child("Button"); button; button = button.next_sibling())
	{
		if (counter1 >= BUTTONS_COUNT)
		{
			break;
		}

		strcpy_s(this->buttons_text_[counter1], button.attribute("Name").as_string());

		this->buttons_active_[counter1] = button.attribute("Active").as_int();

		counter1++;
	}
	///
	const pugi::xml_node config_panel = file.child("IGMUSettings");

	int counter2 = 0;

	for (auto config = config_panel.child("Config"); config; config = config.next_sibling())
	{
		if (counter2 >= BUTTONS_COUNT)
		{
			break;
		}
		strcpy_s(this->Config_text_[counter2], config.attribute("Name").as_string());

		this->Config_active_[counter2] = config.attribute("Config").as_int();

		counter2++;
	}
}

void CUserPanel::GCUserPanelSettingsSend(int aIndex)
{
	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	PMSG_USER_PANEL_SETTINGS_SEND pMsg;

	pMsg.header.set(0xD7,0x24,sizeof(pMsg));

	for(int i = 0;i < BUTTONS_COUNT; i++)
	{
		pMsg.plugin_active_[i]  = this->plugin_active_[i];
		pMsg.buttons_active_[i] = this->buttons_active_[i];
		pMsg.Config_active_[i]  = this->Config_active_[i];
	}
	
	//update power bonus

	/*pMsg.ItemOption_Exl				= PowerRank.ItemOption_Exl;
	pMsg.ItemOption_Life			= PowerRank.ItemOption_Life;
	pMsg.ItemOption_Level			= PowerRank.ItemOption_Level;
	pMsg.ItemOption_Luck			= PowerRank.ItemOption_Luck;
	pMsg.ANC1						= PowerRank.ANC1;
	pMsg.ANC2						= PowerRank.ANC2;
	pMsg.ItemOption_SOCKET			= PowerRank.ItemOption_SOCKET;
	pMsg.Item380					= PowerRank.Item380;
	pMsg.HarmonyVK_1				= PowerRank.HarmonyVK_1;
	pMsg.HarmonyVK_2				= PowerRank.HarmonyVK_2;
	pMsg.HarmonyGay_1				= PowerRank.HarmonyGay_1;
	pMsg.HarmonyGay_2				= PowerRank.HarmonyGay_2;
	pMsg.HarmonyGay_3				= PowerRank.HarmonyGay_3;
	pMsg.HarmonyAoQuan_1			= PowerRank.HarmonyAoQuan_1;
	pMsg.HarmonyAoQuan_2			= PowerRank.HarmonyAoQuan_2;
	pMsg.HarmonyAoQuan_3			= PowerRank.HarmonyAoQuan_3;
	pMsg.PET_A						= PowerRank.PET_A;
	pMsg.PET_S						= PowerRank.PET_S;
	pMsg.PET_R						= PowerRank.PET_R;

	pMsg.GH_BC						= lpObj->GH_BC;
	pMsg.GH_DV						= lpObj->GH_DV;
	pMsg.GH_CC						= lpObj->GH_CC;
	pMsg.GH_CC						= lpObj->GH_CC;

	pMsg.GHM_BC						= gServerInfo.MAX_LUOT_BC;
	pMsg.GHM_DV						= gServerInfo.MAX_LUOT_DV;
	pMsg.GHM_CC						= gServerInfo.MAX_LUOT_CC;

	pMsg.BuffCoVu					= lpObj->BuffCoVu;
	pMsg.m_VIP12					= lpObj->rVIP12;
	pMsg.BUFF_COVU_WC				= gServerInfo.PRICE_BUFF_COVU_MUG;
	pMsg.BUFF_COVU_ZEN				= gServerInfo.PRICE_BUFF_COVU_ZEN;
	pMsg.DGT_GIAMLV					= gChangeClass.m_GiamLv;
	pMsg.KillCTC					= gChienTruongCo.SLQuaiYeuCau;
#if (EVENT_END_LESS)
	pMsg.Phi_LeoThap				= gBEventEndLess.ThuPhiLuot;
#endif
	pMsg.MAX_LEVEL					= gServerInfo.Max_Level;
	pMsg.MAX_GHLV					= gCustomGHLV.maxLevels;*/

	DataSend(aIndex,(BYTE*)&pMsg,sizeof(pMsg));
}
#endif