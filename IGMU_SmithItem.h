#include "stdafx.h"
#include "Protocol.h"
#if(CB_SmithItem)
#define	MAX_TYPE_ITEMS	12
#define	MAX_SUBTYPE_ITEMS	512
#include "DefaultClassInfo.h"




class CBSmithItem
{
	struct MESSAGE_INFO
	{
		int Index;
		char Message[256];
	};
	struct SDHP_SENDSVSHOP
	{
		BYTE MaxLevel;
		BYTE MaxSkill;
		BYTE MaxLuck;
		BYTE MaxOpt;
		BYTE MaxExc;
		int pLevel;
		int pSkill;
		int pLuck;
		int pOpt;
		int pExc;
		int	pExc1;
		int	pExc2;
		int	pExc3;
		int	pExc4;
		int	pExc5;
		int TotalPrice;
	};

	struct ITEM_DATA_SHOP
	{
		
		int ItemIndex;
		int Price1Days;
		int Price7Days;
		int Price30Days;
		int PriceForever;
		int X;
		int Y;
		float SizeBmd;
		int Class[MAX_CLASS];
		
	};
	struct DATA_SHOP
	{
		int Enabled;
		char  CatName[90];
		std::vector< ITEM_DATA_SHOP> m_ItemDataShop;
	};

	struct REQUEST_INFO
	{
		PSWMSG_HEAD header;
		BYTE TypeRequest;
		BYTE NumberCat;
		int Count;
	};
	struct DATA_BUTTON_SEND
	{
		char  CatName[90];
		int CountItem;
	};
	enum eTypeGSSend
	{
		eSetInfoConfig,
		eSetButtonData,
		eSetDataItemCat,
	};
	enum eTypeGSRecv
	{
		eClientOpenWindow,
		eClientBuyItem,
	};
	struct CLIEN_GS_BUY
	{
		int NumberSlot;
		int ItemIndex;
		BYTE mLevel;
		BYTE mSkill;
		BYTE mLuck;
		BYTE mOpt;
		BYTE mExc;
		BYTE ExcOption;
		BYTE ExcOption1;
		BYTE ExcOption2;
		BYTE ExcOption3;
		BYTE ExcOption4;
		BYTE ExcOption5;
		BYTE Days;
	};
public:
	void LoadXML(char * FilePath);
	void SendInfo(int aIndex);
	void CBSmithItem::SendInfoButton(int aIndex);
	void CBSmithItem::SendInfoDataItemCat(int aIndex, int CatNum =0);
	void CBSmithItem::RecvProtocol(BYTE* aRecv, int aIndex);
//Vars:

	BOOL Enabled;
	std::vector<CBSmithItem::DATA_SHOP> m_DataShop;

private:
	void Read(char * FilePath);
//Vars:
	BYTE MaxLevel;
	BYTE MaxSkill;
	BYTE MaxLuck;
	BYTE MaxOpt;
	BYTE MaxExc;

	int pLevel;
	int pSkill;
	int pLuck;
	int pOpt;
	int pExc;
	int	pExc1;
	int	pExc2;
	int	pExc3;
	int	pExc4;
	int	pExc5;
	int TotalPrice;

	std::map<int, MESSAGE_INFO> m_MessageInfoBP;
	char* GetMessage(int index);
};

extern CBSmithItem gCBSmithItem;
#endif
