#pragma once
#define EQUIPMENT_NEW_LENGTH				13	//25
#define MAX_CHARACTER_LENGTH				10
#define ISPREMIUN							2  //1 exc, 2 IGMU, 3 free
#define KYTU_AUTHEN							14

//#define CHAOS_MACHINE_EXTENSION

#define INVENTORY_HOLY_JOH
#define TRADE_SYSTEM_COIN
#define INVENTORY_EXT_BUY
#define INVASION_TIME_MANAGER_KILL
#define EVENT_FIND_PATH_NPC_CLIK
#define CHARACTER_EQUIPEMENT_EXT
#define PET_SYSTEM_GAIN_EXP
#define SHUTDOWN_CORE_WING4
#define PARTY_PASSWORD_JOIN
#define LOCKITEM						1
#define CUSTOM_BRANKINGNEW				1
#define CUSTOM_BCHOTROI					1
#define B_QRBankCode					1
#define JEWELBANKVER2					1
#define SENDJEWELALL					1
#define B_MOCNAP						1
#define FIXBUGCOIN						1
#define PARTYSEARCH						1
#define BOTCONGHUONG					1
#define BITEMOPTIONEX					1
#define CB_VIP_CHAR						1
#define DOIITEMCLASS					1
#define MIXHarmony						1
#define VONGQUAYNEW						1
#define DIEM_DANH						1
#define SENDBUFFINFO					1
#define CB_AddOnMuHelper				1
#define CBFIX_DUPE						1
#define FIXDAME							1
#define CB_CBXHINTIME					1
#define CHECK_THEHE						1
#define MARRIAGE						1
#define THANMA							1
#define GPK								1
#define GuildVsGuild					1
#define CongThanhMini					1
#define BOT_STORE						1
#define REALRATE						1
#define HUYDONGEXC						1
#define Doigioitinh						1
#define CustomTrader_Mix				1
#define HUNTING_LOG						1
#define CHIEN_TRUONG_CO					1
#define CB_SmithItem					1
#define XT_ModelSkin					1
#define CB_ModelWing					1
#define BUOCCHAN						1
#define IGMU_CUSTOMMIXINFO				1
#define DANH_HIEU_NEW					1
#define QUAN_HAM_NEW					1
#define OFFLINE_MODE					1
#define OfflineRestore					1
#define WINDOWSQUEST					1
#define BNhiemVuHanhTau					1
#define SKY_EVENT						0
#define IGMU_CUSTOMMIXV1				0
#define BOTHUMUADORAC					2
#define XT_CustomSetItemOption			1
#define FIX_CUSTOMRANKUSER				1
#define SHOPITEMNEW						1
#define XT_VIP_CHAR						1
#define MOC_RESET						1
#define ANTIHACKGGNEW					1
//======
#define IPBONUS							0
#define XT_EventGuildPvP				1


#define eMessageBox						255
#define eMessageBoss					253
#define	MONSTER_DIE_DOESNT_DROP_FIX	 TRUE

#define INDEX_SET(index, data) \
	index[0] = SET_NUMBERHB(data); \
	index[1] = SET_NUMBERLB(data);

#define INDEX_GET(index) \
	MAKE_NUMBERW(index[0], index[1]);

#define INDEX_DATA(name) \
	BYTE m_prop##name[2]; \
	WORD Get##name() { return INDEX_GET(this->m_prop##name); } \
	void Set##name(WORD value) { INDEX_SET(this->m_prop##name, value); }