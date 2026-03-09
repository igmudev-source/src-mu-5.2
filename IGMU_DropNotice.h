#pragma once

#include "User.h"

struct ITEMNOTICE_INFO
{
	int ItemIndex;
	int LevelMin;
	int LevelMax;
	int Skill;
	int Luck;
	int Option;
	int Exc;
	int Anc;
	int Socket;
	int NoticeType;
};

struct NOTICE_DROP
{
	int Index;
	char Message[256];
};

class CXTDropNotice
{
public:
	CXTDropNotice();
	virtual ~CXTDropNotice();
	void Load(char* path);
	void CXTDropNotice::PickUpNotice(LPOBJ lpObj, CItem* lpItem);
	bool Enable;
private:
	std::vector<ITEMNOTICE_INFO> m_XTDropNoticeInfo;
	std::map<int, NOTICE_DROP> m_MessageInfoBP;
	char* GetMessage(int index);
};

extern CXTDropNotice IGMU_DropNotice;
