#pragma once
#if(SHOPITEMNEW)
#include "DefaultClassInfo.h"
#include "User.h"
#include "Protocol.h"
#include "SkillManager.h"
#include "IGMU_CustomChoTroi.h"


struct GSSENDDS_GETLIMIT
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int aIndex;
};

struct GSSENDDS_COUNT_SHOP
{
	PSWMSG_HEAD header;
	char AccountID[11];
	int aIndex;
	int Count;
};


struct MESSAGE_INFO_SAUSHOP
{
	int Index;
	char Message[256];
};

//===List THuowng
struct PMSG_LISTITEMSHOP_SEND
{
	PSWMSG_HEAD header; // C2:F3:E2
	BYTE count;
};

struct DATA_ITEMSAUSHOP
{
	char TimeStart[11];
	char TimeEnd[11];
	int MaxBuyDay;
	int MaxBuyWeek;
	int MaxBuyMonth;
	int Sales;
	float SalesRate;
	float SizeBMD;
	float PosX;
	float PosY;
	int PriceType;
	int Price;
	int IndexItem;
	int LvItem;
	int Dur;
	int Skill;
	int Luck;
	int Opt;
	int Exc;
	int Anc;
	int lock;
	int SK[MAX_SOCKET_OPTION];
	int SKBonus;
	int HSD;
	int Class[MAX_CLASS];
};
struct DATA_SAUSHOP
{
	int IndexShop;
	char NameDanhMuc[90];
	int CheckLevel;
	std::vector<DATA_ITEMSAUSHOP> ListItemBan;
};
//===List Moc Nap
struct PMSG_SAUSHOP_SEND
{
	PSWMSG_HEAD header; // C2:F3:E2
	BYTE count;
};

struct ListShopSend
{
	int IndexShop;
	char Name[90];
};


struct XULY_CGPACKET_SSHOP
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD Shop;
	DWORD ViTri;
};

struct LISTITEMSAUSHOP_SENDINFO
{
	int MaxBuyDay;
	int MaxBuyWeek;
	int MaxBuyMonth;
	int Sales;
	float SalesRate;
	float SizeBMD;
	float PosX;
	float PosY;
	int PriceType;
	int Price;
	int Class[MAX_CLASS];
	short Index;
	BYTE Dur;
	BYTE Item[12];
	int  PeriodTime;
};
class SauCustomShop
{
public:
	SauCustomShop();
	virtual ~SauCustomShop();
	void LoadFileXML(char* FilePath);
	void SauCustomShop::UserSendClientInfo(int aIndex);
	void SauCustomShop::SendListShop(int aIndex, int Shop);
	void SauCustomShop::MuaItem(int aIndex, int Shop , int ViTri);
	void SauCustomShop::LayThongTinListItem(int aIndex);
	void SauCustomShop::NhanThongTinList(CBCUSTOM_LOAD_COUNT* lpMsg);
	//bool SauCustomShop::UpdateListItemBuy(int aIndex, int ItemIndex,int Level, int count, char* Day);
	void SauCustomShop::SendThongTinSaveCustomShop(int aIndex);
	bool SauCustomShop::UpdateListItemBuy(int aIndex, int ItemIndex, int Level, int count, const char* Day);
	void SauCustomShop::GuiThongTinClient(int aIndex);
	//void SauCustomShop::ResetShopLimits(int type);
	void SauCustomShop::ResetShopLimits(LPOBJ lpObj, int type);
	//void SauCustomShop::CheckAndResetShopLimits();
	void SauCustomShop::CheckAndResetShopLimits(LPOBJ lpObj);
	//void SauCustomShop::AnnounceShopReset(int type);
	//void SauCustomShop::CapNhatGiaoDienShop(int aIndex);
private:
	//===Mess
	int Enable;
	int Firework;
	int Notice;
	std::map<int, MESSAGE_INFO_SAUSHOP> m_MessageInfoBP;
	std::map<int, DATA_SAUSHOP> m_DataSauShop;
	char* GetMessage(int index);
};

extern SauCustomShop gSauCustomShop;
#endif