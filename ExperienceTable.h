// ExperienceTable.h: interface for the CExperienceTable class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"
#include "protocol.h"

struct EXPERIENCE_TABLE_INFO
{
	int MinLevel;
	int MaxLevel;
	int MinMasterLevel;
	int MaxMasterLevel;
	int MinReset;
	int MaxReset;
	int MinMasterReset;
	int MaxMasterReset;
	int ExperienceRate;
	int ExMTperienceRate;
};

struct PMSG_GD_REQ_TOP_RESET
{
	PBMSG_HEAD2 h; // 0xC1, 0x01
};

class CExperienceTable
{
public:
	CExperienceTable();
	virtual ~CExperienceTable();
	void Load(char* path);
	int GetExperienceRate(LPOBJ lpObj);
	int GetMasterExperienceRate(LPOBJ lpObj);
	void CExperienceTable::GDReqTopReset();
	int CExperienceTable::GetEXPBelowTOP10();
private:
	std::vector<EXPERIENCE_TABLE_INFO> m_ExperienceTableInfo;
};

extern CExperienceTable gExperienceTable;
