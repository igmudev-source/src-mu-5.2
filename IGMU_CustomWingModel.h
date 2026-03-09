#pragma once
#include "StdAfx.h"
#include "DSProtocol.h"
#include "User.h"
#include "IGMU_CustomChoTroi.h"

#if(CB_ModelWing)

struct CUSTOM_Wing_CONFIG
{
	int     Enable;
	int		Firework;
	int			Notice;
	char		Msg[90];

};
struct DATA_UPLEVEL_Wing
{
	int Level;
	int Coin[3];
	int ValueOp[4];
};
struct Wing_MODEL_DATA
{
	int Index;
	int WingIndex;
	int TypeOp[4];
	char NameWing[90];
	std::map<int, DATA_UPLEVEL_Wing> m_DataLevelWingUp;
	int MaxLevel;
};
//==Struct Send Info Wing về Client
struct Wing_MODEL_DATA_SEND
{
	int Index;
	int WingIndex;
	int TypeOp[4];
	char NameWing[90];
	int MaxLevel;
	DATA_UPLEVEL_Wing DataLv;
	DATA_UPLEVEL_Wing DataLvNext;
	
};
struct CUSTOM_Wing_MESSAGE
{
	int Index;
	char Message[256];
};

//===Send List Cho Client
struct BPMSG_CUSTOM_Wing_SEND
{
	PSWMSG_HEAD header;
	int count;
};
struct BCUSTOM_WingMODEL_DATA
{
	int WingIndex;
	int WingLevel;
	int StatusBuy;
};
struct GSSENDDS_GETLISTISBUYWing
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int aIndex;
};
struct GSSENDDS_SAVEWingBUY
{
	PSBMSG_HEAD header;
	char AccountID[11];
	int WingIndex;
	int WingLevel;
};
struct XULY_CGPACKET_Wing
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD Type;
	DWORD ThaoTac;

};


class BCustomWingModel
{
public:
	enum TYPE_WingMODEL_SEND
	{
		eGetListModel,
		eGetInfoWing,
		eChangeWing,
		eUpLevelWing,
	};


	void Load(char* FilePath);
	CUSTOM_Wing_CONFIG* m_Config;
	std::vector<Wing_MODEL_DATA> m_WingModelData;
	Wing_MODEL_DATA* GetInfoWingModel(int WingIndex);
	bool UpdateListWingBuy(int aIndex, int WingIndex, int WingLevel);

	void GDGetListBuy(int Index);
	void CGListWingModelSend(int Index);
	void CGGetInfoSelectWing(int Index, int WingIndex);
	bool CheckWingIsBuy(int Index, int WingIndex);
	void RecvGDGetListBuy(CBCUSTOM_LOAD_COUNT* lpMsg);
	void GDSaveWingBuy(int aIndex, int WingIndex, int WingLevel =1);
	void RecvActionWing(int aIndex, int WingIndexAction);
	void ActiveBonusWing(LPOBJ lpObj, bool flag);
	int  GetCBWingChange(int aIndex);
	int BCustomWingModel::GetLevelIsWing(int aIndex, int WingIndex);
	int BCustomWingModel::UpdateLevelIsWing(int aIndex, int WingIndex, int WingLevel);
	int BonusPlus;

	void BCustomWingModel::RecvProtocol(int aIndex, BYTE* aRecv);
	int BCustomWingModel::GetVauleOpIsWing(int aIndex, int WingIndex, int VauleOp);

	DATA_UPLEVEL_Wing* BCustomWingModel::GetDataWingInLevel(int WingLevel, Wing_MODEL_DATA* Data);
	void BCustomWingModel::UpLevelWing(int aIndex, int WingIndexAction);
private:
	//===Mess
	std::map<int, CUSTOM_Wing_MESSAGE> m_MessageInfoBP;
	char* GetMessage(int index);

};

extern BCustomWingModel gBCustomWingModel;


#endif