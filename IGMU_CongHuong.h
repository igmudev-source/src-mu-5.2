#pragma once
#include "Protocol.h"
#include "ItemManager.h"

struct PMSG_GSSendInfoClient
{
	PSBMSG_HEAD header;
	int mCH_TyLeThanhCong;
	int mCH_ResetMix;
	int mCH_TypeMix;
	int mCH_CheckLvItem;
	int mCH_CoinMix[4];
	int mCH_IndexItem[4];
	BYTE mCH_InfoItem[4][12];
#if (XTRarityExl)
	// Thêm phần RarityExl
	RARITY_ITEM_SEND_CLIENT mRecv[4];
#endif
};
struct MESSAGE_CH
{
	int Index;
	char Message[256];
};

struct TYPEMIX_CH
{
	int ResetMin;   
	int LvMin;
	int LvMax;
	int ExcMin;
	int ExcMax;
	int CHLevelMax;
	int CH_WC;
	int CH_WCP;
	int CH_GBP;
	int CHRate;
	int CH_Zen;
	int MessageIndex;
};
class IGMUCongHuong
{
public:
	IGMUCongHuong();
	virtual ~IGMUCongHuong();
	//=========
	int CH_TyLeThanhCong;
	int CH_ResetMix;
	int CH_TypeMix;
	int CH_CoinMix[4];
	int CH_MaxExcCount;
	int CH_CurrentMessage;   // <<< THÊM DÒNG NÀY
	//==========
	void CH_LoadConfigXML(char* FilePath);
	void CH_ClientSetItemGS(int aIndex, PMSG_MOVEITEM* lpMsg);
	void CH_ClearDB(int aIndex, int TypeClear, bool RollBackItem = 1);
	void CH_ClearConfig();
	void CH_GSSendInfoClient(int aIndex);
	void CH_MixItemGS(int aIndex, XULY_CGPACKET1* lpMsg);
	int getNumberOfExcOptions(int checksum);
	void SetNPC();
	//==============
	int mCH_Enabled;
	int mCH_NPCClass;
	int mCH_NPCMap;
	int mCH_NPCX;
	int mCH_NPCY;
	int mCH_NPCDir;

	int CHLuck;
	int CHSkill;
	int CHLevel;
	int CHOptLife;
	int CHLevelPlus;
	int CHCheckPhoiType;
	int CHKeepItem;
	int CHAllowAnc;

	bool TalkNPC(int aIndex, int aNpcIndex);
	//BOOL CHCheckItemCH(CItem ItemCheck);
	BOOL CHCheckItemCH(int aIndex, CItem ItemCheck, CItem ItemPhu);
	std::vector<TYPEMIX_CH> m_TypeMixCH;
	//===Mess
	char* GetMessage(int index);
	std::map<int, MESSAGE_CH> m_MessageInfo;
};

extern IGMUCongHuong gIGMUCongHuong;