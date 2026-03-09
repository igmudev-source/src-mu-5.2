// ResetTableVIP.cpp: implementation of the CAutoRelifeInfo class.
//
//////////////////////////////////////////////////////////////////////
#include "stdafx.h"
#include "ResetTableVIP.h"
#include "IGMU_Relifes.h"
#if(CB_AUTORESETINFO)
#include "ResetTable.h"
#include "MemScript.h"
#include "ServerInfo.h"
#include "Util.h"
#include "ItemManager.h"
#include "Notice.h"
#include "Message.h"
#include "User.h"
#include "DSProtocol.h"
#include "IGMU_CustomItemBank.h"
#include "CustomGHRS.h"
#include "ItemBagManager.h"

CAutoRelifeInfo gRelifes;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CAutoRelifeInfo::CAutoRelifeInfo() // OK
{
	this->m_AutoRelifeInfo.clear();
}

CAutoRelifeInfo::~CAutoRelifeInfo() // OK
{

}

void CAutoRelifeInfo::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);
	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}
	//=== Load MSG
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = file.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO_RSVIP info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());//

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO_RSVIP>(info.Index, info));
	}
	//==AutoResetLoad
	this->m_AutoRelifeInfo.clear();
	this->AutoRelifeEnable = 0;
	pugi::xml_node pAutoResetTableVIP = file.child("RelifeTable");
	this->AutoRelifeEnable = pAutoResetTableVIP.attribute("Enable").as_int();

	for (pugi::xml_node oReset = pAutoResetTableVIP.child("Relife"); oReset; oReset = oReset.next_sibling())
	{
		AutoRelifeInfo infoReset;
		infoReset.MinReset = oReset.attribute("MinRelife").as_int();
		infoReset.MaxReset = oReset.attribute("MaxRelife").as_int();
		//==
		pugi::xml_node oResetRelifes = oReset.child("NeedReset");
		infoReset.ResetRelifes[0] = oResetRelifes.attribute("Reset_AL0").as_int();
		infoReset.ResetRelifes[1] = oResetRelifes.attribute("Reset_AL1").as_int();
		infoReset.ResetRelifes[2] = oResetRelifes.attribute("Reset_AL2").as_int();
		infoReset.ResetRelifes[3] = oResetRelifes.attribute("Reset_AL3").as_int();
		//==
		pugi::xml_node oPointRelifes = oReset.child("PointRelife");
		infoReset.PointRelifes[0] = oPointRelifes.attribute("Point_AL0").as_int();
		infoReset.PointRelifes[1] = oPointRelifes.attribute("Point_AL1").as_int();
		infoReset.PointRelifes[2] = oPointRelifes.attribute("Point_AL2").as_int();
		infoReset.PointRelifes[3] = oPointRelifes.attribute("Point_AL3").as_int();
		//==
		//==
		pugi::xml_node oPointRelifesDL = oReset.child("PointDLRelife");
		infoReset.PointRelifesDL[0] = oPointRelifesDL.attribute("PointDL_AL0").as_int();
		infoReset.PointRelifesDL[1] = oPointRelifesDL.attribute("PointDL_AL1").as_int();
		infoReset.PointRelifesDL[2] = oPointRelifesDL.attribute("PointDL_AL2").as_int();
		infoReset.PointRelifesDL[3] = oPointRelifesDL.attribute("PointDL_AL3").as_int();
		//==

		// ====== THÊM MỚI: node Reward (tùy chọn) ======
		pugi::xml_node oReward = oReset.child("Reward");
		infoReset.BonusZen = oReward.attribute("BonusZen").as_int();
		infoReset.BonusWC = oReward.attribute("BonusWC").as_int();
		infoReset.BonusWP = oReward.attribute("BonusWP").as_int();
		infoReset.BonusGP = oReward.attribute("BonusGP").as_int();
		infoReset.BonusBag = oReward.attribute("BonusBagItem").as_int();
		//==
		pugi::xml_node oNguyenLieu = oReset.child("NguyenLieu");
		infoReset.Zen = oNguyenLieu.attribute("Zen").as_int();
		infoReset.WC = oNguyenLieu.attribute("WC").as_int();
		infoReset.WP = oNguyenLieu.attribute("WP").as_int();
		infoReset.GP = oNguyenLieu.attribute("GP").as_int();
		infoReset.CheckCode = oNguyenLieu.attribute("CheckCode").as_int();
		infoReset.m_ItemCheck.clear();
		for (pugi::xml_node oItemCheck = oNguyenLieu.child("Item"); oItemCheck; oItemCheck = oItemCheck.next_sibling())
		{
			VNGUYENLIEUITEM_DATA infoItemCheck;
			infoItemCheck.SL = oItemCheck.attribute("SL").as_int();
			infoItemCheck.Type = oItemCheck.attribute("Type").as_int();
			infoItemCheck.IndexItem = oItemCheck.attribute("IndexItem").as_int();
			infoItemCheck.Level = oItemCheck.attribute("Level").as_int();
			infoItemCheck.Skill = oItemCheck.attribute("Skill").as_int();
			infoItemCheck.Luck = oItemCheck.attribute("Luck").as_int();
			infoItemCheck.Option = oItemCheck.attribute("Option").as_int();
			infoItemCheck.ExlOp = oItemCheck.attribute("ExlOp").as_int();
			infoReset.m_ItemCheck.push_back(infoItemCheck);
		}
		this->m_AutoRelifeInfo.push_back(infoReset);
	}


	LogAdd(LOG_BLUE, "[Relifes] Enable (%d) Load Config  %d", this->AutoRelifeEnable, this->m_AutoRelifeInfo.size());
}


char* CAutoRelifeInfo::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO_RSVIP>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
	{
		char Error[256];
		wsprintf(Error, "Could not find message %d!", index);
		return Error;
	}
	else
	{
		return it->second.Message;
	}
}
int CAutoRelifeInfo::GetStatusCheckCode(LPOBJ lpObj) // OK
{
	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			return it->CheckCode;
		}
	}

	return 0;
}

int CAutoRelifeInfo::GetResetLevel(LPOBJ lpObj) // OK
{

	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			if (it->ResetRelifes[lpObj->AccountLevel] == -1)
			{
				return gServerInfo.m_CommandMasterResetLevel[lpObj->AccountLevel];
			}
			else
			{
				return it->ResetRelifes[lpObj->AccountLevel];
			}
		}
	}

	return gServerInfo.m_CommandMasterResetLevel[lpObj->AccountLevel];
}

int CAutoRelifeInfo::GetResetMoney(LPOBJ lpObj) // OK
{
	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			if (it->Zen == -1)
			{
				return gServerInfo.m_CommandMasterResetMoney[lpObj->AccountLevel];
			}
			else
			{
				return it->Zen;
			}
		}
	}

	return 0;
}

int CAutoRelifeInfo::GetRelifePointAdd(LPOBJ lpObj) // OK
{
	int point = 0;

	for (int n = 1; n <= lpObj->MasterReset + 1; n++)
	{
		int AddPoint = gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];

		for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
		{
			if (n >= it->MinReset && n <= it->MaxReset)
			{
				if (it->PointRelifes[lpObj->AccountLevel] == -1)
				{
					AddPoint = gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];
					break;
				}
				else
				{
					AddPoint = it->PointRelifes[lpObj->AccountLevel];
					break;
				}
			}
		}

		point += AddPoint;
	}

	return point;
}

int CAutoRelifeInfo::GetResetPoint(LPOBJ lpObj) // OK
{
	int point = 0;

	for (int n = 1; n <= lpObj->MasterReset; n++)
	{
		int AddPoint = gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];

		for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
		{
			if (n >= it->MinReset && n <= it->MaxReset)
			{
				if (it->PointRelifes[lpObj->AccountLevel] == -1)
				{
					AddPoint = gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];
					break;
				}
				else
				{
					AddPoint = it->PointRelifes[lpObj->AccountLevel];
					break;
				}
			}
		}

		point += AddPoint;
	}

	return point;
}
int CAutoRelifeInfo::GetResetPointKeep(LPOBJ lpObj) // OK
{

	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			if (it->PointRelifes[lpObj->AccountLevel] == -1)
			{
				return gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];
			}
			else
			{
				return it->PointRelifes[lpObj->AccountLevel];
			}

		}
	}

	return 0;
}


int CAutoRelifeInfo::GetResetPointDL(LPOBJ lpObj) // OK
{
	int totalPoint = 0;

	// Lấy cấu hình ResetPoint mặc định
	int defaultPoint = gServerInfo.m_CommandMasterResetPoint[lpObj->AccountLevel];

	// Duyệt qua từng lần Reset từ 1 đến Reset + 1
	for (int n = 1; n <= lpObj->MasterReset + 1; n++)
	{
		int addPoint = defaultPoint;

		// Duyệt qua danh sách AutoResetThuongInfo
		for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); ++it)
		{
			// Kiểm tra nếu Reset nằm trong khoảng cấu hình
			if (n >= it->MinReset && n <= it->MaxReset)
			{
				// Nếu PointRelifes là -1, bỏ qua tính điểm
				if (it->PointRelifes[lpObj->AccountLevel] == -1)
				{
					addPoint = defaultPoint;
					break;
				}

				// Gán giá trị điểm cho Dark Lord (DL)
				addPoint = it->PointRelifesDL[lpObj->AccountLevel];
				break; // Không cần kiểm tra thêm
			}
		}

		// Cộng điểm cho lần Reset này
		totalPoint += addPoint;
	}

	return totalPoint;
}

//int CAutoRelifeInfo::GetResetPointDL(LPOBJ lpObj) // OK
//{
//	int point = 0;
//
//	for (int n = 1; n <= lpObj->Reset + 1; n++)
//	{
//		int AddPoint = 0;
//
//		for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
//		{
//			if (n >= it->MinReset && n <= it->MaxReset)
//			{
//				if (it->PointRelifes[lpObj->AccountLevel] == -1)
//				{
//					AddPoint = 0;
//					break;
//				}
//				else
//				{
//					AddPoint = it->PointRelifesDL[lpObj->AccountLevel];
//					break;
//				}
//			}
//		}
//
//		point += AddPoint;
//	}
//
//	return point;
//}

int CAutoRelifeInfo::GetResetPointKeepDL(LPOBJ lpObj) // OK
{

	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			if (it->PointRelifesDL[lpObj->AccountLevel] == -1)
			{
				return 0;
			}
			else
			{
				return it->PointRelifesDL[lpObj->AccountLevel];
			}

		}
	}

	return 0;
}
AutoRelifeInfo* CAutoRelifeInfo::GetInfoAutoReset(LPOBJ lpObj)
{
	if (OBJECT_RANGE(lpObj->Index) == 0)
	{
		return 0;
	}
	if (lpObj->Type != OBJECT_USER)
	{
		return 0;
	}
	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			return &(*it);
		}
	}
	return 0;

}


bool CAutoRelifeInfo::CheckItemNguyenLieu(LPOBJ lpObj, std::vector<VNGUYENLIEUITEM_DATA> DataNhomNguyenLieu, bool ClearItem)
{
	bool KQCheck = true;

	for (std::vector<VNGUYENLIEUITEM_DATA>::iterator it = DataNhomNguyenLieu.begin(); it != DataNhomNguyenLieu.end(); it++)
	{
		if (it->SL > 0)
		{
	
			//-- Check Bank
			if (it->Type == 1)
			{
				if (it->SL > gBCustomItemBank.CheckCountItemBank(lpObj->Index, it->IndexItem, it->Level))
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->SL, gItemManager.GetItemName(it->IndexItem));
					KQCheck = false;
					return KQCheck;
				}
			}

			else
			{
				if (it->SL > gItemManager.GetItemCountInInventory(lpObj->Index, it->IndexItem, it->Level, it->ExlOp, it->Skill, it->Luck, it->Option))
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->SL, gItemManager.GetItemName(it->IndexItem));
					KQCheck = false;
					return KQCheck;
				}
			}
		}

	}
	if (ClearItem)
	{
		//==Xoa Item
		if (KQCheck)
		{
			for (std::vector<VNGUYENLIEUITEM_DATA>::iterator it = DataNhomNguyenLieu.begin(); it != DataNhomNguyenLieu.end(); it++)
			{
				if (it->SL > 0)
				{
					//-- Check Bank
					if (it->Type == 1)
					{
						gBCustomItemBank.CongTruBank(lpObj->Index, it->IndexItem, it->Level, -(it->SL));
					}
					else
					{
						gItemManager.DeleteItemsCount(lpObj->Index, it->IndexItem, it->Level, it->SL, it->ExlOp, it->Skill, it->Luck, it->Option);
					}
				}
			}
		}
	}
	return KQCheck;
}

void CAutoRelifeInfo::SendInfoReset(LPOBJ lpObj)
{
	if (gObjIsConnected(lpObj->Index) == 0)
	{
		return;
	}
	AutoRelifeInfo* GetInfoReset = this->GetInfoAutoReset(lpObj);
	if (GetInfoReset)
	{
		//LogAdd(LOG_RED, "SendInfoRELIFE  [%s]", lpObj->Name);

		BYTE send[8192];

		DKRS_COUNTLIST pMsg;

		pMsg.header.set(0xD3, 0x36, 0);

		int size = sizeof(pMsg);

		pMsg.Count = 0;
		//==
		pMsg.ResetView = lpObj->MasterReset;
		pMsg.MaxGHRS = gCustomGHRS.GHRS_Relife;
		//pMsg.MaxGHRS = 0;
		//==
		pMsg.Level = GetInfoReset->ResetRelifes[lpObj->AccountLevel];
		pMsg.LoaiReset = gServerInfo.m_CommandMasterResetType;
		pMsg.Point = (gServerInfo.m_CommandMasterResetType == 1 ? this->GetRelifePointAdd(lpObj) : this->GetResetPointKeep(lpObj));
		pMsg.Zen = GetInfoReset->Zen;
		pMsg.WC = GetInfoReset->WC;
		pMsg.WP = GetInfoReset->WP;
		pMsg.GP = GetInfoReset->GP;
		pMsg.TypeReset = 4; //RS Thường == 1, RsVIP == 2 , Relife == 4
		pMsg.CodeReset = GetInfoReset->CheckCode;
		pMsg.OnResetType = 0;
		if (gRelifes.AutoRelifeEnable)
			pMsg.OnResetType |= RELIFE_FLAG;
		if (gResetTable.AutoResetThuongEnable)
			pMsg.OnResetType |= RESET_THUONG_FLAG;
		if (gResetTableVip.AutoResetVIPEnable)
			pMsg.OnResetType |= RESET_VIP_FLAG;
		
		//LogAdd(LOG_RED, "SendInfoRELIFE  [%s] - TYPE %d - Reset %d", lpObj->Name, pMsg.OnResetType, pMsg.Level);
		//==Get point def
		for (int i = 0; i < 5; i++)
		{
			pMsg.DefStat[i] = gCharacterManager.GetCharacterDefaultStat(lpObj->Class, i);
		}
		for (int nItem = 0; nItem < (GetInfoReset->m_ItemCheck.size() > 5 ? 5 : GetInfoReset->m_ItemCheck.size()); nItem++)
		{
			if (GetInfoReset->m_ItemCheck[nItem].IndexItem < 0) continue;
			CItem m_ItemCache;
			m_ItemCache.m_Level = GetInfoReset->m_ItemCheck[nItem].Level;
			m_ItemCache.m_Durability = (float)(gItemManager.GetItemDurability(GetInfoReset->m_ItemCheck[nItem].IndexItem, GetInfoReset->m_ItemCheck[nItem].Level, GetInfoReset->m_ItemCheck[nItem].ExlOp, 0));
			m_ItemCache.Convert(GetInfoReset->m_ItemCheck[nItem].IndexItem, (BYTE)GetInfoReset->m_ItemCheck[nItem].Skill, (BYTE)GetInfoReset->m_ItemCheck[nItem].Luck, (BYTE)GetInfoReset->m_ItemCheck[nItem].Option, (BYTE)GetInfoReset->m_ItemCheck[nItem].ExlOp, 0, 0, 0, 0, 0xFF);

			DKRS_ITEMINFO info = { 0 };
			info.SL = GetInfoReset->m_ItemCheck[nItem].SL;
			int CountCheck = gItemManager.GetItemCountInInventory(lpObj->Index, m_ItemCache.m_Index, m_ItemCache.m_Level, m_ItemCache.m_NewOption, m_ItemCache.m_Option1, m_ItemCache.m_Option2, m_ItemCache.m_Option3);

			gItemManager.ItemByteConvert(info.Item, m_ItemCache); // Set Info Item
			if (CountCheck >= info.SL)
			{

				info.Status = true;

			}
			else
			{

				info.Status = false;
			}
			if (size + sizeof(info) > 8192) break;

			pMsg.Count++;
			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
		}

		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		// ---
		memcpy(send, &pMsg, sizeof(pMsg));

		DataSend(lpObj->Index, send, size);
	}

}
bool CAutoRelifeInfo::KiemTraDieuKienReset(LPOBJ lpObj, bool ClearNguyenLieu) // OK
{
	for (std::vector<AutoRelifeInfo>::iterator it = this->m_AutoRelifeInfo.begin(); it != this->m_AutoRelifeInfo.end(); it++)
	{
		if ((lpObj->MasterReset + 1) >= it->MinReset && (lpObj->MasterReset + 1) <= it->MaxReset)
		{
			int TruCoin1 = 0;
			int TruCoin2 = 0;
			int TruCoin3 = 0;
			TruCoin1 = it->WC;
			TruCoin2 = it->WP;
			TruCoin3 = it->GP;
			//==Check Coin

			if (lpObj->Reset < (DWORD)gRelifes.GetResetLevel(lpObj))
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(3), (DWORD)gRelifes.GetResetLevel(lpObj));
				//LogAdd(LOG_RED, "[RS] Check 6");
				return false;
			}

			if (lpObj->Money < it->Zen)
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), it->Zen, "Zen");
				////LogAdd(LOG_RED, "[CHECK ERRRO] Check 28");
				//LogAdd(LOG_RED, "[RS] Check 6");
				return false;
			}
			if (it->WC > 0 && it->WC > lpObj->Coin1) //WC
			{

				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), it->WC, "WC");
				////LogAdd(LOG_RED, "[CHECK ERRRO] Check 31");
				return false;
			}
			if (it->WP > 0 && it->WP > lpObj->Coin2) //WC
			{

				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), it->WP, "WP");
				////LogAdd(LOG_RED, "[CHECK ERRRO] Check 30");
				return false;
			}
			if (it->GP > 0 && it->GP > lpObj->Coin3) //WC
			{

				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), it->GP, "GP");
				////LogAdd(LOG_RED, "[CHECK ERRRO] Check 32");
				return false;
			}
			//=============================
			//==Check Item Custom
			if (this->CheckItemNguyenLieu(lpObj, it->m_ItemCheck, ClearNguyenLieu)==0) // ItemCustom
			{
				return false;
			}
			if (ClearNguyenLieu)
			{
				if (lpObj->Money > it->Zen)
				{
					lpObj->Money -= it->Zen;

					GCMoneySend(lpObj->Index, lpObj->Money);
				}
				else
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0), it->Zen, "Zen");
					return false;
				}

				GCMoneySend(lpObj->Index, lpObj->Money);

				// Kiểm tra đủ Coin trước khi trừ
				if (lpObj->Coin1 >= TruCoin1 && TruCoin1 > 0)
				{
					GDSetCoinSend(lpObj->Index, -TruCoin1, 0, 0, "TruCoin1Relife");
				}
				if (lpObj->Coin2 >= TruCoin2 && TruCoin2 > 0)
				{
					GDSetCoinSend(lpObj->Index, 0, -TruCoin2, 0, "TruCoin2Relife");
				}
				if (lpObj->Coin3 >= TruCoin3 && TruCoin3 > 0)
				{
					GDSetCoinSend(lpObj->Index, 0, 0, -TruCoin3, "TruCoin3Relife");
				}

				// ====== THÊM MỚI: Thưởng mốc reset ======
				// Điều kiện mốc: cấu hình có MinReset == MaxReset, và lần reset này đúng bằng mốc đó

				bool haveBonus = false;

				// Zen thưởng
				if (it->BonusZen > 0)
				{

					if (gObjCheckMaxMoney(lpObj->Index, it->BonusZen) == 0)
					{
						lpObj->Money = MAX_MONEY;
					}
					else
					{
						lpObj->Money += it->BonusZen;
					}
					GCMoneySend(lpObj->Index, lpObj->Money);
					haveBonus = true;
				}

				// WC (Coin1)
				if (it->BonusWC > 0)
				{
					GDSetCoinSend(lpObj->Index, it->BonusWC, 0, 0, "BonusWCRelife");
					haveBonus = true;
				}

				// WP (Coin2)
				if (it->BonusWP > 0)
				{
					GDSetCoinSend(lpObj->Index, 0, it->BonusWP, 0, "BonusWPRelife");
					haveBonus = true;
				}

				// GP (Coin3)
				if (it->BonusGP > 0)
				{
					GDSetCoinSend(lpObj->Index, 0, 0, it->BonusGP, "BonusGPRelife");
					haveBonus = true;
				}

				if (it->BonusBag != -1)
				{
					gItemBagManager.DropItemByIndexItemBag(it->BonusBag, lpObj); //Gui Item cho NV
					haveBonus = true;
				}

				if (haveBonus)
				{
					// Thông báo
					gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0,
						this->GetMessage(5),
						lpObj->MasterReset + 1, it->BonusZen, it->BonusWC, it->BonusWP, it->BonusGP);
				}
				// ====== HẾT KHỐI THÊM ======
			}
			return true;
		}

	}
	return false;
}
#endif