// MarriageSystem.h: interface for the CMarriageSystem class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"
#include "Protocol.h"
#if MARRIAGE
//**********************************************//
//********** GameServer -> DataServer **********//
//**********************************************//

struct SDHP_COMMAND_DIVORCE_SEND
{
	PSBMSG_HEAD header; // C1:0F:02
	int index;
	char name[11];
};

//**********************************************//
//**********************************************//
//**********************************************//

struct MARRIAGE_WEDDING_GIFT_INFO
{
	int Index;
	int Level;
	int Durability;
	int Skill;
	int Luck;
	int Option;
	int Exc;
	int Set;
	int Socket;
	int Duration;
};

class CMarriageSystem
{
public:
	CMarriageSystem();
	virtual ~CMarriageSystem();
	void Load(char* path);
	bool CheckSex(LPOBJ lpObj);
	bool CheckPosition(LPOBJ lpObj,LPOBJ lpTarget);
	bool CheckWeddingRequerimentItem(LPOBJ lpObj);
	void DeleteWeddingRequerimentItem(LPOBJ lpObj);
	bool CheckDivorceRequerimentItem(LPOBJ lpObj);
	void DeleteDivorceRequerimentItem(LPOBJ lpObj);
	void GiveWeddingGift(LPOBJ lpObj);
	bool CommandPropuse(LPOBJ lpObj,char* arg);
	bool CommandAccept(LPOBJ lpObj);
	bool CommandDivorce(LPOBJ lpObj);
	bool CommandTrackMarry(LPOBJ lpObj);
	int m_NPCMarriageID;
	void AddBuffMarry(LPOBJ lpObj);
	int BuffMarry;
	int BuffID;
	int Buff1;
	int Buff2;
	int Buff3;
	int Buff4;
private:
	int m_MapNumber;
	int m_MapStartX;
	int m_MapStartY;
	int m_MapEndX;
	int m_MapEndY;
	int m_WeddingEnable;
	int m_WeddingItemIndex;
	int m_WeddingItemLevel;
	int m_WeddingItemCount;
	int m_DivorseEnable;
	int m_DivorseItemIndex;
	int m_DivorseItemLevel;
	int m_DivorseItemCount;
	int m_AllowHomosexualMarriage;
	

	std::vector<MARRIAGE_WEDDING_GIFT_INFO> m_MarriageWeedingGift;
};

extern CMarriageSystem gMarriageSystem;
#endif