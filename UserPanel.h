#pragma once
#if (UserPanel)
#define BUTTONS_COUNT 50
#include "Protocol.h"

struct PMSG_USER_PANEL_SETTINGS_SEND
{
	PSWMSG_HEAD header;
	int		buttons_active_[BUTTONS_COUNT];
	char	buttons_text[BUTTONS_COUNT][90];
	int		plugin_active_[BUTTONS_COUNT];
	int		Config_active_[BUTTONS_COUNT];

	/*int		ItemOption_Exl;
	int		ItemOption_Life;
	int		ItemOption_Level;
	int		ItemOption_Luck;
	int		ANC1;
	int		ANC2;
	int		ItemOption_SOCKET;
	int		Item380;
	int		HarmonyVK_1;
	int		HarmonyVK_2;
	int		HarmonyGay_1;
	int		HarmonyGay_2;
	int		HarmonyGay_3;
	int		HarmonyAoQuan_1;
	int		HarmonyAoQuan_2;
	int		HarmonyAoQuan_3;
	int		PET_A;
	int		PET_S;
	int		PET_R;

	int		GH_BC;
	int		GH_DV;
	int		GH_CC;
	int		GHM_BC;
	int		GHM_DV;
	int		GHM_CC;

	int		BuffCoVu;
	int		m_VIP12;
	int		BUFF_COVU_WC;
	int		BUFF_COVU_ZEN;
	int		DGT_GIAMLV;
	int		KillCTC;
	int		Phi_LeoThap;
	int		MAX_LEVEL;
	int		MAX_GHLV;*/
};

class CUserPanel
{
public:
	void Init();
	void Load(char* path);
	void GCUserPanelSettingsSend(int aIndex);
	int  plugin_active_[BUTTONS_COUNT];
	char plugin_text_[BUTTONS_COUNT][32];
	int  buttons_active_[BUTTONS_COUNT];
	char buttons_text_[BUTTONS_COUNT][32];
	int  Config_active_[BUTTONS_COUNT];
	char Config_text_[BUTTONS_COUNT][32];
private:
	
}; extern CUserPanel gUserPanel;
#endif