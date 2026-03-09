// ExperienceTable.cpp: implementation of the CExperienceTable class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ExperienceTable.h"
#include "MemScript.h"
#include "Util.h"
#include "CustomRanking.h"

CExperienceTable gExperienceTable;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CExperienceTable::CExperienceTable() // OK
{
	this->m_ExperienceTableInfo.clear();
}

CExperienceTable::~CExperienceTable() // OK
{

}

// 🔹 Biến toàn cục để lưu trạng thái bật/tắt và giới hạn Reset
int RateExpBelowTop10 = 5;
int RateExpMasterBelowTop10 = 5;

void CExperienceTable::Load(char* path) // OK
{
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(path);

	if (!result)
	{
		ErrorMessageBox("Error loading XML file: %s\nError description: %s", path, result.description());
		return;
	}

	pugi::xml_node experienceTable = doc.child("ExperienceTable");

	// ✅ Đọc giá trị Enable và MaxResetGlobal từ XML
	RateExpBelowTop10 = experienceTable.attribute("RateExpBelowTop10").as_int(); // Mặc định 999 nếu không có
	RateExpMasterBelowTop10 = experienceTable.attribute("RateExpMasterBelowTop10").as_int(); // Mặc định 999 nếu không có

	this->m_ExperienceTableInfo.clear();

	for (pugi::xml_node expNode = experienceTable.child("Experience"); expNode; expNode = expNode.next_sibling("Experience"))
	{
		EXPERIENCE_TABLE_INFO info;

		info.MinLevel = expNode.attribute("MinLevel").as_int();
		info.MaxLevel = expNode.attribute("MaxLevel").as_int();
		info.MinMasterLevel = expNode.attribute("MinMasterLevel").as_int();
		info.MaxMasterLevel = expNode.attribute("MaxMasterLevel").as_int();
		info.MinReset = expNode.attribute("MinReset").as_int();
		info.MaxReset = expNode.attribute("MaxReset").as_int();
		info.MinMasterReset = expNode.attribute("MinMasterReset").as_int();
		info.MaxMasterReset = expNode.attribute("MaxMasterReset").as_int();
		info.ExperienceRate = expNode.attribute("ExperienceRate").as_int();
		info.ExMTperienceRate = expNode.attribute("ExMTperienceRate").as_int();

		this->m_ExperienceTableInfo.push_back(info);
	}

	LogAdd(LOG_GREEN, "[XML] Load ExperienceTable.xml thành công, RateExpBelowTop10: %d, RateExpMasterBelowTop10: %d, tổng số bảng: %d",
		RateExpBelowTop10, RateExpMasterBelowTop10, this->m_ExperienceTableInfo.size());
}

//void CExperienceTable::Load(char* path) // OK
//{
//	CMemScript* lpMemScript = new CMemScript;
//
//	if(lpMemScript == 0)
//	{
//		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR,path);
//		return;
//	}
//
//	if(lpMemScript->SetBuffer(path) == 0)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//		delete lpMemScript;
//		return;
//	}
//
//	this->m_ExperienceTableInfo.clear();
//
//	try
//	{
//		while(true)
//		{
//			if(lpMemScript->GetToken() == TOKEN_END)
//			{
//				break;
//			}
//
//			if(strcmp("end",lpMemScript->GetString()) == 0)
//			{
//				break;
//			}
//
//			EXPERIENCE_TABLE_INFO info;
//
//			info.MinLevel = lpMemScript->GetNumber();
//
//			info.MaxLevel = lpMemScript->GetAsNumber();
//
//			info.MinMasterLevel = lpMemScript->GetAsNumber();
//
//			info.MaxMasterLevel = lpMemScript->GetAsNumber();
//
//			info.MinReset = lpMemScript->GetAsNumber();
//
//			info.MaxReset = lpMemScript->GetAsNumber();
//
//			info.MinMasterReset = lpMemScript->GetAsNumber();
//
//			info.MaxMasterReset = lpMemScript->GetAsNumber();
//
//			info.ExperienceRate = lpMemScript->GetAsNumber();
//
//			info.ExMTperienceRate = lpMemScript->GetAsNumber();
//
//			this->m_ExperienceTableInfo.push_back(info);
//		}
//	}
//	catch(...)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//	}
//
//	delete lpMemScript;
//}

//int CExperienceTable::GetExperienceRate(LPOBJ lpObj) // OK
//{
//	for(std::vector<EXPERIENCE_TABLE_INFO>::iterator it=this->m_ExperienceTableInfo.begin();it != this->m_ExperienceTableInfo.end();it++)
//	{
//		if(it->MinLevel != -1 && it->MinLevel > lpObj->Level)
//		{
//			continue;
//		}
//
//		if(it->MaxLevel != -1 && it->MaxLevel < lpObj->Level)
//		{
//			continue;
//		}
//
//		if(it->MinReset != -1 && it->MinReset > lpObj->Reset)
//		{
//			continue;
//		}
//
//		if(it->MaxReset != -1 && it->MaxReset < lpObj->Reset)
//		{
//			continue;
//		}
//
//		if(it->MinMasterReset != -1 && it->MinMasterReset > lpObj->MasterReset)
//		{
//			continue;
//		}
//
//		if(it->MaxMasterReset != -1 && it->MaxMasterReset < lpObj->MasterReset)
//		{
//			continue;
//		}
//
//		return it->ExperienceRate;
//	}
//
//	return 100;
//}

int CExperienceTable::GetExperienceRate(LPOBJ lpObj) // OK
{
	int topReset = gCustomRanking.GetTopResetCount();
	int bestExperienceRate = 100; // Giá trị mặc định nếu không tìm thấy bảng phù hợp


	//LogAdd(LOG_RED, "[EXP] Top 1 Reset hiện tại: %d", topReset);
	//LogAdd(LOG_RED, "[EXP] Người chơi %s có Reset: %d", lpObj->Name, lpObj->Reset);

	// ✅ Bước 2: Duyệt danh sách EXP table để tìm mức phù hợp
	for (std::vector<EXPERIENCE_TABLE_INFO>::iterator it = this->m_ExperienceTableInfo.begin(); it != this->m_ExperienceTableInfo.end(); it++)
	{
		//LogAdd(LOG_RED, "[EXP TABLE] Kiểm tra MinLevel: %d, MaxLevel: %d, MinReset: %d, MaxReset: %d, ExpRate: %d",
		//	it->MinLevel, it->MaxLevel, it->MinReset, it->MaxReset, it->ExperienceRate);

		if (it->MinLevel != -1 && it->MinLevel > lpObj->Level)
		{
			continue;
		}

		if (it->MaxLevel != -1 && it->MaxLevel < lpObj->Level)
		{
			continue;
		}

		if (it->MinReset != -1 && it->MinReset > lpObj->Reset)
		{
			continue;
		}

		if (it->MaxReset != -1 && it->MaxReset < lpObj->Reset)
		{
			continue;
		}

		if (it->ExperienceRate > bestExperienceRate)
		{
			//LogAdd(LOG_RED, "[EXP] Cập nhật bestExperienceRate từ %d thành %d", bestExperienceRate, it->ExperienceRate);
			bestExperienceRate = it->ExperienceRate;
		}
	}

	// ✅ Bước 3: Nếu không phải top 1 Reset, nhân X5 EXP (chỉ nhân 1 lần)
	if (RateExpBelowTop10 != 0 && lpObj->Reset < topReset && bestExperienceRate != 0)
	{
		//LogAdd(LOG_RED, "[EXP RATE] Trước khi nhân x5: %d", bestExperienceRate);
		bestExperienceRate *= RateExpBelowTop10;
		//LogAdd(LOG_RED, "[EXP RATE] Sau khi nhân x5: %d", bestExperienceRate);
	}

	//LogAdd(LOG_RED, "[EXP] Kết quả cuối cùng: %d", bestExperienceRate);
	return bestExperienceRate;
}



//int CExperienceTable::GetMasterExperienceRate(LPOBJ lpObj) // OK
//{
//	int topReset = gCustomRanking.GetTopResetCount();
//	int bestExperienceMTRate = 10; // Giá trị mặc định nếu không tìm thấy bảng phù hợp
//
//	for (std::vector<EXPERIENCE_TABLE_INFO>::iterator it = this->m_ExperienceTableInfo.begin(); it != this->m_ExperienceTableInfo.end(); it++)
//	{
//		if (it->MinMasterLevel != -1 && it->MinMasterLevel > lpObj->MasterLevel)
//		{
//			continue;
//		}
//
//		if (it->MaxMasterLevel != -1 && it->MaxMasterLevel < lpObj->MasterLevel)
//		{
//			continue;
//		}
//
//		if (it->ExperienceRate > bestExperienceMTRate)
//		{
//			//LogAdd(LOG_RED, "[EXP] Cập nhật bestExperienceRate từ %d thành %d", bestExperienceRate, it->ExperienceRate);
//			bestExperienceMTRate = it->ExperienceRate;
//		}
//	}
//
//	// ✅ Bước 3: Nếu không phải top 1 Reset, nhân X5 EXP (chỉ nhân 1 lần)
//	if (RateExpMasterBelowTop10 != 0 && lpObj->Reset < topReset && bestExperienceMTRate != 0)
//	{
//		//LogAdd(LOG_RED, "[EXP RATE] Trước khi nhân x5: %d", bestExperienceRate);
//		bestExperienceMTRate *= RateExpMasterBelowTop10;
//		//LogAdd(LOG_RED, "[EXP RATE] Sau khi nhân x5: %d", bestExperienceRate);
//	}
//
//	//LogAdd(LOG_RED, "[EXP] Kết quả cuối cùng: %d", bestExperienceMTRate);
//	return bestExperienceMTRate;
//}

int CExperienceTable::GetMasterExperienceRate(LPOBJ lpObj) // OK
{
	for (std::vector<EXPERIENCE_TABLE_INFO>::iterator it = this->m_ExperienceTableInfo.begin(); it != this->m_ExperienceTableInfo.end(); it++)
	{
		if (it->MinMasterLevel != -1 && it->MinMasterLevel > lpObj->MasterLevel)
		{
			continue;
		}

		if (it->MaxMasterLevel != -1 && it->MaxMasterLevel < lpObj->MasterLevel)
		{
			continue;
		}

		/*if (it->MinReset != -1 && it->MinReset > lpObj->Reset)
		{
			continue;
		}

		if (it->MaxReset != -1 && it->MaxReset < lpObj->Reset)
		{
			continue;
		}

		if (it->MinMasterReset != -1 && it->MinMasterReset > lpObj->MasterReset)
		{
			continue;
		}

		if (it->MaxMasterReset != -1 && it->MaxMasterReset < lpObj->MasterReset)
		{
			continue;
		}*/

		return it->ExMTperienceRate;
	}

	return 100;
}

int CExperienceTable::GetEXPBelowTOP10()
{

	return RateExpBelowTop10; // Trả về giá trị đã cập nhật
}