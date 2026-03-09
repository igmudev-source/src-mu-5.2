#include "stdafx.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Util.h"
#include "Message.h"
#include "User.h"
#include "Path.h"
#include "ServerInfo.h"
#include "MemScript.h"
#include "ItemManager.h"
#include "CustomRanking.h"
#include "Notice.h"
#include "IGMU_BXHInTime.h"
#include "ExperienceTable.h"



CCustomRanking gCustomRanking;

static int gTopResetCount = 0;
static DWORD gTopResetLastUpdate = 0;
// Đặt TTL linh hoạt, có thể điều chỉnh
static const DWORD TOP_RESET_UPDATE_TTL = 3600000; // 1 giờ (3,600,000 ms)
static bool gTopResetUpdated = false; // Trạng thái cập nhật
char gTop10ResetNames[10][11] = { 0 }; // Định nghĩa biến và khởi tạo

void CCustomRanking::LoadXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	this->m_count = 0;
	pugi::xml_node oCustomRanking = file.child("CustomRanking");
	pugi::xml_node TopType = oCustomRanking.child("TopType");
	for (pugi::xml_node Rank = TopType.child("Rank"); Rank; Rank = Rank.next_sibling())
	{
		int index = Rank.attribute("RankIndex").as_int(); //Type Top

		if (index > MAX_RANK) break;

		strcpy_s(this->r_Data[index].Name, Rank.attribute("Name").as_string());

		strcpy_s(this->r_Data[index].Col1, Rank.attribute("Colum1").as_string());

		strcpy_s(this->r_Data[index].Col2, Rank.attribute("Colum2").as_string());

		strcpy_s(this->r_Data[index].Col3, Rank.attribute("Colum3").as_string());


		this->m_count++;
	}
#if(CB_CBXHINTIME)
	gCBBXHInTime.LoadXML(FilePath);
#endif

}

//void CCustomRanking::Load(char* path)
//{
//
//	CMemScript* lpMemScript = new CMemScript;
//
//	if (lpMemScript == 0)
//	{
//		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR, path);
//		return;
//	}
//
//	if (lpMemScript->SetBuffer(path) == 0)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//		delete lpMemScript;
//		return;
//	}
//
//	for (int n = 0; n < MAX_RANK; n++)
//	{
//		this->r_Data[n];
//	}
//
//	this->m_count = 0;
//
//	try
//	{
//		while (true)
//		{
//			if (lpMemScript->GetToken() == TOKEN_END)
//			{
//				break;
//			}
//
//			int section = lpMemScript->GetNumber();
//
//			while (true)
//			{
//				if (section == 0)
//				{
//					if (strcmp("end", lpMemScript->GetAsString()) == 0)
//					{
//						break;
//					}
//
//					int index = lpMemScript->GetNumber();
//
//					strcpy_s(this->r_Data[index].Name, lpMemScript->GetAsString());
//
//					strcpy_s(this->r_Data[index].Col1, lpMemScript->GetAsString());
//
//					strcpy_s(this->r_Data[index].Col2, lpMemScript->GetAsString());
//
//					strcpy_s(this->r_Data[index].Col3, lpMemScript->GetAsString());
//
//					this->m_count++;
//				}
//			}
//		}
//	}
//	catch (...)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//	}
//
//	delete lpMemScript;
//
//}

void CCustomRanking::GCReqRankingCount(int Index, PMSG_CUSTOM_RANKING_COUNT_RECV* lpMsg)
{


	if (gServerInfo.m_CustomRankingSwitch == 0)
	{
		return;
	}

	PMSG_CUSTOM_RANKING_COUNT_SEND pMsg;

	pMsg.header.set(0xF3, 0xE7, sizeof(pMsg));

	pMsg.count = (this->m_count > MAX_RANK) ? MAX_RANK : this->m_count;

	DataSend(Index, (LPBYTE)&pMsg, pMsg.header.size);

	gCustomRanking.SendMain(Index);

}

void CCustomRanking::SendMain(int Index)
{
	PMSG_RANK_INFO pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.h.set((LPBYTE)&pMsg, 0xD7, 0x11, sizeof(pMsg));
	for (int n = 0; n < this->m_count; n++)
	{
		CUSTOM_RANKING* lpInfo = &this->m_RankInfo[n];

		memcpy(pMsg.Info[n].NameRank, this->r_Data[n].Name, 128);
	}

	DataSend(Index, (LPBYTE)&pMsg, sizeof(pMsg));
}



void CCustomRanking::GCReqRanking(int Index, PMSG_CUSTOM_RANKING_RECV* lpMsg)
{


	if (gServerInfo.m_CustomRankingSwitch == 0)
	{
		return;
	}

	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	if (this->m_count <= 0)
	{
		return;
	}

	if (lpMsg->type < 0 || lpMsg->type >= this->m_count)
	{
		return;
	}

	if (this->m_count == 0)
	{
		return;
	}

	SDHP_CUSTOM_RANKING_SEND pMsg;

	pMsg.header.set(0xF4, sizeof(pMsg));
	pMsg.index = Index;
	pMsg.type = lpMsg->type;
	pMsg.thehe = gServerInfo.m_TheHe;

	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);

}

void CCustomRanking::GDCustomRankingRecv(SDHP_CUSTOM_RANKING_RECV* lpMsg)
{

	if (lpMsg == NULL)
	{
		return;
	}

	// Cập nhật giá trị Top Reset từ BXH
	UpdateTopReset(lpMsg);

	BYTE send[4096];

	PMSG_CUSTOM_RANKING_SEND pMsg;

	pMsg.header.set(0xF3, 0xE6, 0);

	int size = sizeof(pMsg);

	memcpy(pMsg.rankname, this->r_Data[lpMsg->type].Name, sizeof(pMsg.rankname));
	memcpy(pMsg.col1, this->r_Data[lpMsg->type].Col1, sizeof(pMsg.col1));
	memcpy(pMsg.col2, this->r_Data[lpMsg->type].Col2, sizeof(pMsg.col2));
	memcpy(pMsg.col3, this->r_Data[lpMsg->type].Col3, sizeof(pMsg.col3));

	pMsg.count = 0;

	CUSTOM_RANKING_DATA info;

	for (int n = 0; n < lpMsg->count; n++)
	{
		CUSTOM_RANKING_DATA* lpInfo = (CUSTOM_RANKING_DATA*)(((BYTE*)lpMsg) + sizeof(SDHP_CUSTOM_RANKING_RECV) + (sizeof(CUSTOM_RANKING_DATA) * n));
		memcpy(info.szName, lpInfo->szName, sizeof(info.szName));
		//memcpy(info.value2, lpInfo->value2, sizeof(info.value2));
		info.value2 = lpInfo->value2;
#if(CUSTOM_BRANKINGNEW)
		info.CheckOnline = lpInfo->CheckOnline;
#endif
		memcpy(info.value3, lpInfo->value3, sizeof(info.value3));
		pMsg.count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(lpMsg->index, send, size);
#if(CB_CBXHINTIME)
	gCBBXHInTime.CheckTypeDuaTopInTime(lpMsg->type, lpMsg->index);
#endif
}

#if(CUSTOM_BRANKINGNEW)
void CCustomRanking::CGetInfoCharTop(REQUESTINFO_CHARTOP* lpMsg, int aIndex)
{
	if (lpMsg == NULL)
	{
		return;
	}
	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (GetTickCount() < gObj[aIndex].ClickClientSend + 1000)
	{
		return;
	}
	gObj[aIndex].ClickClientSend = GetTickCount();
	REQUESTINFO_CHARTOP pMsg;
	pMsg.header.set(0xD3, 0x40, sizeof(pMsg));
	pMsg.aIndex = aIndex;
	memcpy(pMsg.NameChar, lpMsg->NameChar, sizeof(pMsg.NameChar));
	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);
}

void CCustomRanking::RecvInfoCharTop(DATA_VIEWTOPRANKING* lpMsg)
{
	if (lpMsg == NULL)
	{
		return;
	}
	int aIndex = lpMsg->aIndex;

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	BYTE send[4096];

	DATA_VIEWTOPRANKING pMsg;

	pMsg.header.set(0xD7, 0x40, 0);

	int size = sizeof(pMsg);



	memcpy(pMsg.NameChar, lpMsg->NameChar, sizeof(pMsg.NameChar));
	pMsg.TongPoint = lpMsg->TongPoint;
	pMsg.Reset = lpMsg->Reset;
	pMsg.Level = lpMsg->Level;
	pMsg.LucChien = lpMsg->LucChien;
	pMsg.aIndex = lpMsg->aIndex;
	pMsg.MasterLevel = lpMsg->MasterLevel;
	pMsg.Class = gCharacterManager.GetCharacterClass(lpMsg->Class);
	pMsg.aIndex = lpMsg->aIndex;
	
	CItem lpItemTest[19];
	for (int n = 0; n < 19; n++)
	{

		lpItemTest[n].Clear();
		gItemManager.ConvertItemByte(&lpItemTest[n], lpMsg->Item[n]);
		if (lpItemTest[n].IsItem())
		{
			gItemManager.ItemByteConvert(pMsg.Item[n], lpItemTest[n]);
			//LogAdd(LOG_RED, "%d n ~~ %d IndexItem", n, lpItemTest[n].m_Index);
		}
		else
		{
			memset(&pMsg.Item[n], 0xFF, sizeof(pMsg.Item[n]));
		}
	}

	memcpy(pMsg.GuildName, lpMsg->GuildName, sizeof(pMsg.GuildName));
	memcpy(pMsg.GuildMark, lpMsg->GuildMark, sizeof(pMsg.GuildMark));
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}
#endif
// Hàm cập nhật Top Reset từ BXH
void CCustomRanking::UpdateTopReset(SDHP_CUSTOM_RANKING_RECV* lpMsg)
{
	if (lpMsg == NULL || lpMsg->count <= 0) return;

	// Chỉ update nếu vượt qua TTL
	if (gExperienceTable.GetEXPBelowTOP10() && GetTickCount() - gTopResetLastUpdate > TOP_RESET_UPDATE_TTL)
	{
		// Reset mảng lưu tên top 10
		memset(gTop10ResetNames, 0, sizeof(gTop10ResetNames));

		// Lấy top 10 nhân vật
		for (int n = 0; n < lpMsg->count && n < 10; n++)
		{
			CUSTOM_RANKING_DATA* lpInfo = (CUSTOM_RANKING_DATA*)(((BYTE*)lpMsg) + sizeof(SDHP_CUSTOM_RANKING_RECV) + (sizeof(CUSTOM_RANKING_DATA) * n));

			if (lpMsg->type == 0)
			{
				memcpy(gTop10ResetNames[n], lpInfo->szName, sizeof(lpInfo->szName));
				gTop10ResetNames[n][sizeof(lpInfo->szName) - 1] = '\0'; // Đảm bảo chuỗi kết thúc bằng null
			}

		}
		// Ghi log danh sách top 10
		for (int i = 0; i < 10 && gTop10ResetNames[i][0] != '\0'; i++)
		{
			LogAdd(LOG_GREEN, "[CustomRanking] Top %d: %s", i + 1, gTop10ResetNames[i]);
		}

		CUSTOM_RANKING_DATA* lastInfo = (CUSTOM_RANKING_DATA*)(((BYTE*)lpMsg) + sizeof(SDHP_CUSTOM_RANKING_RECV) + (sizeof(CUSTOM_RANKING_DATA) * 9));

		if (lpMsg->type == 0 && lpMsg->count >= 10) // Đảm bảo có đủ 10 phần tử
		{

			int newTopResetCount = lastInfo->value2;

			if (gTopResetCount != newTopResetCount)
			{
				gTopResetCount = newTopResetCount;
				gTopResetUpdated = true; // Đánh dấu đã cập nhật
				LogAdd(LOG_GREEN, "[CustomRanking] Top 10 Reset cập nhật: %d", gTopResetCount);
			}
		}

		// Cập nhật thời gian lần cuối update
		gTopResetLastUpdate = GetTickCount();
	}
}


int CCustomRanking::GetTopResetCount()
{
	if (!gTopResetUpdated) // Nếu chưa cập nhật, trả về giá trị mặc định
	{
		//LogAdd(LOG_RED, "[CustomRanking] Warning: Top 10 Reset chưa được cập nhật.");
		return 0;
	}

	return gTopResetCount; // Trả về giá trị đã cập nhật
}

bool CCustomRanking::IsInTop10(const char* name)
{
	for (int i = 0; i < 10; i++)
	{
		if (strcmp(gTop10ResetNames[i], name) == 0)
		{
			return true;
		}
	}
	return false;
}
