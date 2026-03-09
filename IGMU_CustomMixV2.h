// ---
#include "stdafx.h"
#include "RandomManager.h"
// ---
#define MAX_MIX 5000
// ---
#if (IGMU_CUSTOMMIXINFO)
struct CUSTOM_IGMUMIX
{
	int  m_Index;
	int  m_MixMoney;
	int  m_MixRate_AL0;
	int  m_MixRate_AL1;
	int  m_MixRate_AL2;
	int  m_MixRate_AL3;
	int  m_CountGroup;
	int  m_CountItem;
	int m_OpcionExeRand;
//Index		MixMoney	MixRate_AL0		MixRate_AL1		MixRate_AL2		MixRate_AL3		CountGroup	CountItem
};

struct CUSTOMIGMU_BAG_MIX
{
	int index;
	int  m_Index;
	int  m_ItemMix;
	int  m_ItemLevel;
	int  m_Count;
//Index	ItemBag	level	Count
};

struct CUSTOMIGMU_ITEM_MIX
{
	int index;
	int  m_Index;
	int  m_Group;
	int  m_Count;
	int  m_ItemIndexMin;
	int  m_ItemIndexMax;
	int  m_ItemLevel;
	int  m_Skill;
	int  m_Luck;
	int  m_Opcion;
	int  m_Excelent;
	int  m_SetACC;
//Index		Group		Count	ItemIndex	ItemIndex	MinItemLevel	Skill	Luck	MinAdicional	Exe		ItemSetOption
};
// ---
struct CUSTOMIGMU_ITEM_MIX_RESULT
{
	int index;
	int  m_Index;
	int  m_Group;
	int  m_ItemIndexMin;
	int  m_ItemIndexMax;
	int  m_ItemLevel;
	int  m_Skill;
	int  m_Luck;
	int  m_Opcion;
	int  m_Excelent;
	int  m_SetACC;
	int  Socket1;
	int  Socket2;
	int  Socket3;
	int  Socket4;
	int  Socket5;
//Index		Group	ItemIndexMin	ItemIndexMax	ItemLevel	Skill	Luck	MinAdicional	Exe		ItemSetOption	ItemClass
};

struct DataResultIGMU
{
	int MixNum;
	std::map<int, CUSTOMIGMU_ITEM_MIX_RESULT> m_DataResult;
};
//===Custom
struct BCUSTOM_IGMUMIX
{
	int  Index;
	int  MixMoney;
	int  MixRate[4];
	int  CheckItemOption;
	int  CheckItemNewOption;
	int  CheckItemKeep;
	//0
	//Index	MixMoney	MixRate_AL0	MixRate_AL1	MixRate_AL2	MixRate_AL3	CheckItemOption	CheckItemNewOption
};


struct BCUSTOM_IGMUMIX_INFO
{
	int  Index;
	int  Name1;
	int  Name2;
	int  Name3;
	int  Des1;
	int  Des2;
	int  Des3;
	int  Advice1;
	int  Advice2;
	int  Advice3;
	//1
	//Index	Name1	Name2	Name3	Des1	Des2	Des3	Advice1	Advice2	Advice3
};
struct BCUSTOM_IGMUMIX_NGUYENLIEU
{
	int  Index;
	int  ItemIndexMin;
	int  ItemIndexMax;
	int  LevelMin;
	int  LevelMax;
	int  Durability;
	int  Skill;
	int  Luck;
	int  Op;
	int  Exl;
	bool Item380;
	int  Set;
	int  Harmory;
	int  Socket;
	int  Count;
	int  FailDelItem;

	int  GetEXL;
	int  GetLevel;
	int  GetOp;
	int  GetSkill;
	int  GetLuck;
	int  GetHarmory;
	int  GetSet;
	BYTE    GetOpSocket;   // 1 = copy socket từ item chính, 0 = lấy từ config, -1 = mặc định

	BYTE  GetOpEXL;
	int  GetOpLevel;
	BYTE  GetOption;
	BYTE  GetOpSkill;
	BYTE  GetOpLuck;
	BYTE  GetOpHarmory;
	int  GetOpItem380;
	BYTE  GetOpSet;
	bool  GetOpLock;
	bool IsMainItem; 
};
struct BCUSTOM_IGMUMIX_ITEMKETQUA
{
	int  Index;
	int  ItemIndex;
	int  Level;
	int  Skill;
	int  Luck;
	int  Op;
	int  Exl;
	int  Set;
	int  Socket[5];
	int SuccessRate; // ← thêm dòng này
	int LevelMax; // <-- dòng mới thêm
	int  RandomEXL;
	//3
	//Index	ItemIndex	Level   Skill   Luck	Op	Exl	Set	Socket1	Socket2	Socket3	Socket4	Socket5
};

struct PMSG_BCUSTOM_IGMUMIX_INFO
{
	PSWMSG_HEAD header; // C2:F3:E2
	BYTE count;
	int  Index;
	int  MixMoney;
	int  MixRate;
	int  Name1;
	int  Name2;
	int  Name3;
	int  Des1;
	int  Des2;
	int  Des3;
	int  Advice1;
	int  Advice2;
	int  Advice3;
};

struct CUSTOM_MIX_OPTION_STORE {
	int  GetOpLevel;
	int  GetOption;
	int  GetOpEXL;
	int  GetOpLuck;
	int  GetOpSkill;
	int  GetOpSet;
	int  GetOpHarmory;
	int  GetOpLock;
	CUSTOM_MIX_OPTION_STORE() {
		GetOpLevel = GetOption = GetOpEXL = GetOpLuck = GetOpSkill = GetOpSet = GetOpHarmory = GetOpLock = -1;
	}
};
//typedef struct
//{
//	int GetOpEXL;
//	int GetOpLevel;
//	int GetOpSkill;
//	int GetOpLuck;
//	int GetOption;
//	int GetOpSet;
//	int GetOpHarmory;
//	bool GetOpLock;
//} CUSTOM_MIX_OPTION_STORE;

struct CustomMixBonusRateItem
{
	int HeadCode; // thêm vào
	int ItemIndex;
	int AddRate;
	int LevelMin;
	int LevelMax;
	int OptionMin; // Op
	int ExlOptionCount; // số lượng option Exl yêu cầu (nếu muốn)
};


class CIGMUCustomMix
{
public:
	int m_count1;
	int m_count2;
	int m_count3;
	int m_count4;

	//void Load(char* path);
	void CIGMUCustomMix::Load(const char* path);
	int GetCountItemMix(int IndexMix,int counGroup);
	CRandomManager RandomManager(int IndexMix,int counGroup);
	CUSTOM_IGMUMIX* GetCustomMix(int IndexMix);
	CUSTOMIGMU_ITEM_MIX_RESULT* GetItemResult(int IndexMix,int group,int ItemIndex);
	int GetCountItemBagMix(int IndexMix);
	bool istItemMix(int IndexMix, int group, CItem boxItem);
	bool istItemBagMix(int IndexMix, CItem boxItem);

	std::map<int, CUSTOM_IGMUMIX> m_Data_Mix;
	std::map<int, CUSTOMIGMU_BAG_MIX> m_Data_Bag;
	std::map<int, CUSTOMIGMU_ITEM_MIX> m_Data_Item;
	std::vector<CustomMixBonusRateItem> m_CustomBonusItems;

	DataResultIGMU DataResult[254];

	//====
	std::map<int, BCUSTOM_IGMUMIX> m_BData_Mix;
	std::map<int, BCUSTOM_IGMUMIX_INFO> m_BData_Mix_Info;
	std::vector<BCUSTOM_IGMUMIX_NGUYENLIEU> m_BDataMixNguyenLieu;
	std::vector<BCUSTOM_IGMUMIX_ITEMKETQUA> m_BDataMixItemKetQua;
	std::map<int, CUSTOM_MIX_OPTION_STORE> m_MixOptionStore;

	int CIGMUCustomMix::CheckItemMixForIndex(LPOBJ lpObj, int IndexMix);
	void CIGMUCustomMix::GetSendInfoMix(LPOBJ lpObj);
	void CIGMUCustomMix::SendInfoCustomMix(int aIndex, int IndexMix);
	int CIGMUCustomMix::GetChaoMixItemCount(LPOBJ lpObj, int IndexMin, int IndexMax, int MinLevel, int MaxLevel, int MinOpt, int NeedLuck, int NeedSkill, int NeedExl,int Need380, int NeedAnc, int NeedHarmory, int NeedSocket, int Durability);
	int CIGMUCustomMix::GetSizeNguyenLieu(int IndexMix);
	BCUSTOM_IGMUMIX* CIGMUCustomMix::BGetCustomMix(int IndexMix);
	CRandomManager CIGMUCustomMix::BRandomManager(int IndexMix);
	int CIGMUCustomMix::GetFailDelItem(int ItemIndex, int IndexMix);
	int	getNumberOfExcOptions(int checksum);
	int GetTotalTalismanRate(LPOBJ lpObj);
	bool IsCustomBonusRateItem(int ItemIndex);
	int GetTotalCustomBonusRate(LPOBJ lpObj, int HeadCode);
};

extern CIGMUCustomMix gIGMUCustomMix;
// ---
#endif