#pragma once

#include "User.h"

struct MOBKILL_INFO
{
	
	int MapNumber;
	int MonsterClass;
	int MonsterLevelMin;
	int MonsterLevelMax;
	int Count;
	int ItemBagIndex;
};

struct MOBKILL_MSG
{
	int Index;
	char Message[256];
};

class CXTCustomDrop
{
public:
	CXTCustomDrop();
	virtual ~CXTCustomDrop();
	void Load(char* path);
	void DropItem(LPOBJ lpObj,LPOBJ lpTarget);
	void CXTCustomDrop::ClearKill(LPOBJ lpObj);
	int Enable;
private:
	std::vector<MOBKILL_INFO> m_XTCustomDropInfo;
	std::map<int, MOBKILL_MSG> m_MessageInfoBP;
	char* GetMessage(int index);
};

extern CXTCustomDrop IGMU_CustomDrop;
