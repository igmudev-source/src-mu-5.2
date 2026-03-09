#pragma once

#include "User.h"

struct CHANGE_RESTINFO
{
	
	int Reset;
	int ReqFreePoint;
	int RewardWC;
	int RewardWP;
	int RewardGP;
	int RewradBag;
	char Command[32];
};

struct RESET_MSG
{
	int Index;
	char Message[256];
};

class CXTChangeReset
{
public:
	CXTChangeReset();
	virtual ~CXTChangeReset();
	void Load(char* path);
	void DropItem(LPOBJ lpObj,LPOBJ lpTarget);
	void CXTChangeReset::ClearKill(LPOBJ lpObj);
	void CXTChangeReset::CommandChangeReset(LPOBJ lpObj, char* arg);
	int Enable;
private:
	std::vector<CHANGE_RESTINFO> m_XTResetChangeInfo;
	std::map<int, RESET_MSG> m_MessageInfoBP;
	char* GetMessage(int index);
};

extern CXTChangeReset gIGMUChangeReset;
