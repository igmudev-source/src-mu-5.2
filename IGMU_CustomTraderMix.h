#pragma once
#if(CustomTrader_Mix)
#include "Protocol.h"


struct MESSAGE_TRADERMIX
{
	int Index;
	char Message[256];
};
struct NPC_DATA2
{
	int NPCClass;
	int NPCMap;
	int NPCX;
	int NPCY;
	int NPCDir;
	void Clear()
	{
		NPCClass = -1;
		NPCMap = 0;
		NPCX = 0;
		NPCY = 0;
		NPCDir = 0;
	}
};
struct REQITEMMIX_DATA_TRADEMIX
{
	int SubMix;
	int IndexItem;
	int Count;
	char Name[128];
	int MinLevel;
	int MaxLevel;
	int Dur;
	int MinOpt;
	int NeedLuck;
	int NeedSkill;
	int NeedExl;
	int NeedAnc;
	//==
	int		ItemSlot;
	BYTE	getExcOpt;
	BYTE	getSkillOpt;
	BYTE	getLuckOpt;
	BYTE	getLifeOpt;
	BYTE	getAncOpt;
	BYTE	getLevel;
	BYTE	getSocket;
	BYTE	getHarmony;
	BYTE	CheckItemExl;
	BYTE	CheckItemAnc;
};

struct SUCCESSMIX_DATA_TRADEMIX
{
	int SubMix;
	int IndexItem;
	int Dur;
	int Time;
	int RateLevel;
	int RateSkill;
	int RateLuck;
	int RateOpt;
	int RateExc;
	int RateSet;
	int RateSocket;
	int SuccessRate;
	int Level;
	int Exc;
};
struct MIXGROUP_DATA_TRADEMIX
{
	int Index;
	int MixIndex;
	char Name[128];
	WORD Rate;
	int ZenMix;
	int WCMix;
	int WPMix;
	int GPMix;
	//==
	int ItemDown;
	int ItemSlot;
	int	 m_Slot;
	BYTE GetOpExc;
	BYTE GetOpSkill;
	BYTE GetOpLuck;
	BYTE GetOpLife;
	BYTE GetOpAnc;
	BYTE GetLevelItem;
	BYTE GetSocketItem;
	BYTE mSocketItem[5];
	BYTE GetOpHamorny;
	std::vector<REQITEMMIX_DATA_TRADEMIX> mReqItemMix;
	std::vector<SUCCESSMIX_DATA_TRADEMIX> mSuccessItemMix;
};
struct MIXGROUP_DATA_TRADEMIX_SEND
{
	int MixIndex;
	char Name[128];
	WORD Rate;
	int ZenMix;
	int WCMix;
	int WPMix;
	int GPMix;
};
struct ITEMINFO_DATA_CHECKMIX
{
	BYTE Item[16];
	int Count;
	char Name[128];
	int Status;
};

typedef struct CSEV_COUNTLIST3
{
	PSWMSG_HEAD header;
	int Count;
	bool Clear;
};

class CBCustomTraderMix
{
public:
	CBCustomTraderMix();
	virtual ~CBCustomTraderMix();
	void CBCustomTraderMix::LoadFileXML(char* FilePath);
	std::map<int, MIXGROUP_DATA_TRADEMIX> mMixGroupData;
	int Enable;
	int SaveLog;
	NPC_DATA2* mNPCData;
	bool CBCustomTraderMix::Dialog(LPOBJ lpObj, LPOBJ lpNpc);
	BOOL CBCustomTraderMix::IsInTrade(int aIndex);
	void CBCustomTraderMix::TradeOk(int aIndex);
	void CBCustomTraderMix::TradeCancel(int aIndex);
	void CBCustomTraderMix::CheckItemIsTrade(int aIndex);
	void CBCustomTraderMix::SendListGroupMix(int aIndex);
	void CBCustomTraderMix::OpenTraderMix(LPOBJ lpObj, int MixIndex);
	bool CBCustomTraderMix::GetSubMixTrader(int aIndex);
	int CBCustomTraderMix::GetSizeSubMix(int aIndex, int MixIndex);
	void CBCustomTraderMix::GetOptionItemSlot(LPOBJ lpObj, int Group, int Req);
	void CBCustomTraderMix::ClearCacheOptionSlot(int Group);
	void SetNPC();
	bool CBCustomTraderMix::IsItemAlreadyTraded(LPOBJ lpObj, int itemIndex, int serial);
	bool CBCustomTraderMix::ValidateMixRate(int rate);
private:
	void CBCustomTraderMix::SaveLogTraderMix(int aIndex);
	//===Mess
	std::map<int, MESSAGE_TRADERMIX> m_MessageInfoBP;
	char* GetMessage(int index);
	int aIndexBotTrader;
	bool CBCustomTraderMix::ProcessMix(int aIndex, int MixIndex, int Group);
	int CBCustomTraderMix::GetTraderItemCount(LPOBJ lpObj, int index, int MinLevel, int MaxLevel, int Dur, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl, int NeedAnc);
};

extern CBCustomTraderMix gCustomTraderMix;
#endif