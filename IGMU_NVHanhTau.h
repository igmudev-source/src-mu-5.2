#pragma once
#if(BNhiemVuHanhTau)
#include "User.h"
#include "Protocol.h"
class CBNVHanhTau
{
	struct MESSAGE_INFO
	{
		int Index;
		char Message[256];
	};
	struct DataNVHanhTau
	{
		int Type;
		int Col[8];
		int Reward;
	};
	struct DataReward
	{
		int Index;
		int Type;
		int Rate;
		int Col[8];
	};

	struct NPCONFIG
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
	enum MyEnum
	{
		eNoData,
		eOpenNPC,
		eInfoQuest,
		eInfoMini,
	};


	struct PMSG_INFO_HANHTAU
	{
		PSWMSG_HEAD header;
		int Count;
		int NVHanhTau;
		int NVHanhTauCount;
		int NVHanhTauDaLam;
		BYTE TypeSend;
	};

	struct SendInfoQuestClient
	{
		int Type;
		int Col[8];
		//==Reward
		int Reward;
		int Reward_Type;
		int Reward_Col[8];
	};
	enum TypeMission
	{
		Hunting = 1,
		Droping = 2,
		Searching = 3,
		TimNPC = 4,
		HoanThanhSuKien = 5,
	};
	struct XULY_CGPACKET
	{
		PSBMSG_HEAD header; // C3:F3:03
		DWORD ThaoTac;

	};
	struct DATA_REWARD_BONUS
	{
		int NhiemVu;
		int Zen;
		int WC;
		int WP;
		int GP;
		int ItemBag;
	};
private:
	//===Mess
	std::map<int, MESSAGE_INFO> m_MessageInfoBP;
	char* GetMessage(int index);
	int Enable;
	NPCONFIG* m_DataNPC;
	int CBNVHanhTau::GetItemCountInInventory(int aIndex, int ItemID, int ItemLevel, int ExlOpt, int Skill, int Luck, int Option, int DeleteCount = 0);
public:
	CBNVHanhTau();
	virtual ~CBNVHanhTau();

	void LoadXML(char* FilePath);
	void CBNVHanhTau::ResetDay();

	std::vector<DataNVHanhTau> m_DataNVHanhTau;
	std::map<int, DataReward> m_DataReward;

	void SetNPC();
	bool Dialog(LPOBJ lpObj, LPOBJ lpNpc);
	DataReward* GetRewardIndex(int Index);
	int GetRandomReward();
	void CBNVHanhTau::SendInfoNV(int aIndex, int Type);

	void CBNVHanhTau::RecvInfoClient(int aIndex, BYTE* Recv);
	bool CBNVHanhTau::NhanThuongNV(int aIndex);
	void CBNVHanhTau::OnCharacterLogin(int aIndex);
	bool CBNVHanhTau::MonsterKiller(int aIndexMonster, int aIndexUser);
	int CBNVHanhTau::PickUpItem(int aIndex, int ItemType);
	void CBNVHanhTau::NVTimNPC(int aIndex, int aNpcIndex);
	void CBNVHanhTau::NVHoanThanhSuKien(int aIndex, int IDSuKien);
	std::map<int, CBNVHanhTau::DATA_REWARD_BONUS> m_DataRewardBonus;
};

extern CBNVHanhTau gCBNVHanhTau;
#endif
