#pragma once
#include "StdAfx.h"
#include "DSProtocol.h"
#include "User.h"
#include "IGMU_CustomChoTroi.h"



struct CUSTOM_SKIN_CONFIG
{
	int     Enable;
	int		Firework;
	int			Notice;
	char		Msg[90];

};
struct DATA_UPLEVEL_SKIN
{
	int Level;
	int Coin[3];
	int ValueOp[4];
};
struct SKIN_MODEL_DATA
{
	int Index;
	int SkinIndex;
	int TypeOp[4];
	char NameSkin[90];
	std::map<int, DATA_UPLEVEL_SKIN> m_DataLevelSkinUp;
	int MaxLevel;
};
//==Struct Send Info Skin về Client
struct SKIN_MODEL_DATA_SEND
{
	int Index;
	int SkinIndex;
	int TypeOp[4];
	char NameSkin[90];
	int MaxLevel;
	DATA_UPLEVEL_SKIN DataLv;
	DATA_UPLEVEL_SKIN DataLvNext;
	
};
struct CUSTOM_SKIN_MESSAGE
{
	int Index;
	char Message[256];
};

//===Send List Cho Client
struct BPMSG_CUSTOM_SKIN_SEND
{
	PSWMSG_HEAD header;
	int count;
};
struct BCUSTOM_SKINMODEL_DATA
{
	int SkinIndex;
	int SkinLevel;
	int StatusBuy;
};
struct GSSENDDS_GETLISTISBUYSKIN
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int aIndex;
};
struct GSSENDDS_SAVESKINBUY
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int SkinIndex;
	int SkinLevel;
};
struct XULY_CGPACKET_SKIN
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD Type;
	DWORD ThaoTac;

};


class BCustomSkinModel
{
public:
	enum TYPE_SKINMODEL_SEND
	{
		eGetListModel,
		eGetInfoSkin,
		eChangeSkin,
		eUpLevelSkin,
	};


	void Load(char* FilePath);
	CUSTOM_SKIN_CONFIG* m_Config;
	std::vector<SKIN_MODEL_DATA> m_SkinModelData;
	SKIN_MODEL_DATA* GetInfoSkinModel(int SkinIndex);
	bool UpdateListSkinBuy(int aIndex, int SkinIndex, int SkinLevel);

	void GDGetListBuy(int Index);
	void CGListSkinModelSend(int Index);
	void CGGetInfoSelectSkin(int Index, int SkinIndex);
	bool CheckSkinIsBuy(int Index, int SkinIndex);
	void RecvGDGetListBuy(CBCUSTOM_LOAD_COUNT* lpMsg);
	void GDSaveSkinBuy(int aIndex, int SkinIndex, int SkinLevel =1);
	void RecvActionSkin(int aIndex, int SkinIndexAction);
	void ActiveBonusSkin(LPOBJ lpObj, bool flag);
	int  GetCBSkinChange(int aIndex);
	int BCustomSkinModel::GetLevelIsSkin(int aIndex, int SkinIndex);
	int BCustomSkinModel::UpdateLevelIsSkin(int aIndex, int SkinIndex, int SkinLevel);
	int BonusPlus;

	void BCustomSkinModel::RecvProtocol(int aIndex, BYTE* aRecv);
	int BCustomSkinModel::GetVauleOpIsSkin(int aIndex, int SkinIndex, int VauleOp);

	DATA_UPLEVEL_SKIN* BCustomSkinModel::GetDataSkinInLevel(int SkinLevel, SKIN_MODEL_DATA* Data);
	void BCustomSkinModel::UpLevelSkin(int aIndex, int SkinIndexAction);
private:
	//===Mess
	std::map<int, CUSTOM_SKIN_MESSAGE> m_MessageInfoBP;
	char* GetMessage(int index);

};

extern BCustomSkinModel gBCustomSkinModel;


