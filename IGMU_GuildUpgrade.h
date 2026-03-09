#pragma once

#if(CUSTOM_GUILD_UPGRADE == 1)

#include "Protocol.h"

struct PMSG_GUILD_UPGRADE_REQUEST_RECV
{
	PSBMSG_HEAD h;
	BYTE type;
	int  value;
};


struct GUMyGuildMember
{
	char name[11];
	BYTE status;
	int  devote;
};

struct PMSG_GUILD_UPGRADE_MY_GUILD_SEND
{
	PWMSG_HEAD header;
	BYTE count;
	int TotalDevote;
	int NextDevote;
	short Level;
};

struct GUGuildInfo
{
	char	Name[11];
	char	Master[10];
	int		Devote;
	short	Level;
};

struct PMSG_GUILD_UPGRADE_GUILD_RANKING_SEND
{
	PWMSG_HEAD header;
	BYTE count;
};

struct PSWMSG_GUILD_UPGRADE_ME_SEND {
	PSWMSG_HEAD header;
	int			GuildLevel;
	int			Devote;
};

struct PSWMSG_GUILD_UPGRADE_COUNT_SEND {
	PSWMSG_HEAD header;
	int			count;
};

struct PSWMSG_GUILD_UPGRADE_MY_GUILD_SEND {
	PSWMSG_HEAD header;
	int			count;
	int			TotalDevote;
	int			NextDevote;
	short		Level;
};

struct SDHP_GUILD_UPGRADE_DEVOTE_UPDATE
{
	PBMSG_HEAD h; // C1:37 [RECV/SEND]
	char Member[11];
	int  Devote;
	int  GuildLevel;
	int  GuildDevote;
};

struct GUILD_MONSTER
{
	DWORD	MonsterID;
	int		MapNumber;
	int		AddCoinC;
	int		AddCoinP;
	int		AddCoinG;
	int		AddCredits;
	int		AddGuildScore;
	int		AddPointG;
	int		AddPointMem;
	int     PointMin;
	int     PointMax;
	// ----
	GUILD_MONSTER()
	{
		ZeroMemory(this, sizeof(*this));
	}
};

//================================================================
struct GG_GUILD_LEVEL
{
	int		Level;
	int		Devote;
	int		Damage;
	int		Defense;
	int		Exp;
	int		Drop;
	int		GuildMem;

};
struct GG_DEVOTE_ITEM
{
	int		Item;
	int		Level;
	int		Devote;
};
struct GG_SHOP_ITEM
{
	int		Item;
	int		Level;
	int		GuildLevel;
	int		Devote;
	int		Zen;
	int		MUG;
};


struct XULY_CGPACKET_CH
{
	PSBMSG_HEAD header; // C3:F3:03
	int aIndex;
	char Name[11];
	char GuildName[11];
};

struct XULY_CGPACKET_NHANCH
{
	PSBMSG_HEAD header; // C3:F3:03
	int aIndex;
	int Devote;
};


//================================================================
class cGuildUpgrade
{
public:
	cGuildUpgrade();
	~cGuildUpgrade();
	void RecvRequest(PMSG_GUILD_UPGRADE_REQUEST_RECV* lpMsg, int aIndex);
	void SendGuildRanking(int aIndex);
	void SendMyGuildInfo(int aIndex);
	void SendDevoteItemInfo(int aIndex);
	void SendShopItemInfo(int aIndex);
	void SendMeInfo(int aIndex);
	int  GetNextDevote(int Level);
	int  GetLevelDevote(int Devote);
	int	 GetMonsterSlot(int Class, int Map);
	int	 GetMonsterSlot1(int Class);
	void AddMonsterBonus(LPOBJ lpObj, LPOBJ lpTarget);
	void DevoteItem(int aIndex, int slot);
	void SendDevoteResult(int aIndex, int result);
	void AddDevote(int aIndex, int Devote, int GuildDevote);
	void BuyShopItem(int aIndex, int Slot);
	void RemoveDevoteEff(LPOBJ lpObj);
	void AddDevoteEff(LPOBJ lpObj);
	void cGuildUpgrade::GuiYCCongHien(LPOBJ lpObj);
	void cGuildUpgrade::NhanUpdateCH(BYTE*recv);
	void Load(char* File);
	bool cGuildUpgrade::IsValidUser(int aIndex);
	bool cGuildUpgrade::DeductCurrency(LPOBJ lpObj, int zen, int wc);
private:
	std::map<int, GG_GUILD_LEVEL> d_GuildLevel;
	std::vector<GG_DEVOTE_ITEM> d_DevoteItem;
	std::vector<GG_SHOP_ITEM> d_ShopItem;
	std::vector<GUILD_MONSTER> m_MobsData;
};

extern cGuildUpgrade GuildUpgrade;

#endif