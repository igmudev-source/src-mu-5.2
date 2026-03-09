// IGMUExChangeCoin.cpp: implementation of the CIGMUExChangeCoin class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "IGMU_ExchangeCoin.h"
#include "EffectManager.h"
#include "Util.h"
#include "Notice.h"
#include "CashShop.h"
#include "DSProtocol.h"

CIGMUExChangeCoin gIGMUExChangeCoin;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CIGMUExChangeCoin::CIGMUExChangeCoin() // OK
{
	
}

CIGMUExChangeCoin::~CIGMUExChangeCoin() // OK
{

}

void CIGMUExChangeCoin::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}
	this->Active = 0;
	this->m_IGMUExChangeCoinInfo.clear();

	pugi::xml_node IGMUExChangeCoinList = file.child("ExchangeCoin");
	this->Active = IGMUExChangeCoinList.attribute("Enable").as_int();
	static int index = 0;
	for (pugi::xml_node IGMUExChangeCoin = IGMUExChangeCoinList.child("Coin"); IGMUExChangeCoin; IGMUExChangeCoin = IGMUExChangeCoin.next_sibling())
	{
		COIN_INFO info = { 0 };

		info.Index = index++;
	
		info.Type = IGMUExChangeCoin.attribute("Type").as_int();

		strcpy_s(info.Form, IGMUExChangeCoin.attribute("Form").as_string());

		strcpy_s(info.To, IGMUExChangeCoin.attribute("To").as_string());

		info.Rate = IGMUExChangeCoin.attribute("Rate").as_int();

		info.Active = IGMUExChangeCoin.attribute("Active").as_int();

		this->m_IGMUExChangeCoinInfo.push_back(info);

	}
	LogAdd(LOG_GREEN, "[ExChangeCoin] %d Active , Size %d", this->Active, this->m_IGMUExChangeCoinInfo.size());
}

void CIGMUExChangeCoin::SendExchangeInfo(int Index)
{
	if (gObjIsConnected(Index) == false)
	{
		return;
	}

	if (!this->Active)
	{
		return;
	}

	if (!this->m_IGMUExChangeCoinInfo.size())
	{
		return;
	}

	LPOBJ lpObj = &gObj[Index];

#if(CB_EventArenaPvP)
	if (lpObj->ArenaEventStatus)
	{
		return;
	}
#endif

	BYTE send[4096];

	VCSEV_COUNTLIST pMsg;
	pMsg.header.set(0xD7, 0x55, sizeof(pMsg));

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	for (int i = 0; i < this->m_IGMUExChangeCoinInfo.size(); i++)
	{
		if (this->m_IGMUExChangeCoinInfo[i].Active == 0)
		{
			continue;
		}
		if (size + sizeof(this->m_IGMUExChangeCoinInfo[i]) > 4096)
		{
			return;
		}
		memcpy(&send[size], &this->m_IGMUExChangeCoinInfo[i], sizeof(this->m_IGMUExChangeCoinInfo[i]));
		size += sizeof(this->m_IGMUExChangeCoinInfo[i]);

		pMsg.Count++;
	}


	pMsg.header.size[0] = SET_NUMBERHB(size);

	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(Index, send, size);
}

//
//void CIGMUExChangeCoin::XuLyDoiCoin(XULY_CGPACKET_COIN* lpMsg, int aIndex)
//{
//	LPOBJ lpObj = &gObj[aIndex];
//
//	
//	if (gObjIsConnected(aIndex) == false)
//	{
//		return;
//	}
//
//	if (!this->Active)
//	{
//		return;
//	}
//
//	if (!this->m_IGMUExChangeCoinInfo.size())
//	{
//		return;
//	}
//
//#if(CB_EventArenaPvP)
//	if (lpObj->ArenaEventStatus)
//	{
//		return;
//	}
//#endif
//
//	int mGiaTriNap = lpMsg->ThaoTac;
//	if (mGiaTriNap > 0)
//	{
//		int GiaTriWC = static_cast<int>(mGiaTriNap * static_cast<double>(this->m_IGMUExChangeCoinInfo[lpMsg->Type].Rate) / 100);
//
//		switch (lpMsg->Type)
//		{
//		case 0:	// wc -> wp
//		{
//			if (lpObj->Coin1 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index, -mGiaTriNap, 0, 0, 0,"Tru WC Doi SANG WP");
//
//				GDSetCoinSend(lpObj->Index, 0, GiaTriWC, 0, 0, "Cong WP TU WC");
//
//				//gCashShop.CGCashShopPointRecv(lpObj->Index);
//
//				gCashShop.GCSendCoin(lpObj, lpObj->Coin1, lpObj->Coin2, lpObj->Coin3, lpObj->Ruud);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//			
//		}
//		break;
//		case 1: // wc -> GP
//		{
//			if (lpObj->Coin1 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index, -mGiaTriNap, 0, 0, 0, "Tru WC Doi SANG GP");
//
//				GDSetCoinSend(lpObj->Index, 0, 0, GiaTriWC, 0, "Cong GP TU WC");
//
//				gCashShop.CGCashShopPointRecv(lpObj->Index);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//		}
//		break;
//		case 2:  // wp -> WC
//		{
//			if (lpObj->Coin2 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index,0, -mGiaTriNap, 0, 0, "Tru WP Doi SANG WC");
//
//				GDSetCoinSend(lpObj->Index, GiaTriWC, 0, 0, 0, "Cong WC TU WP");
//
//				gCashShop.CGCashShopPointRecv(lpObj->Index);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//		}
//		break;
//		case 3: // wp sang gp
//		{
//			if (lpObj->Coin2 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index, 0, -mGiaTriNap, 0, 0, "Tru WP Doi SANG GP");
//
//				GDSetCoinSend(lpObj->Index, 0, 0, GiaTriWC, 0, "Cong GP TU WP");
//				gCashShop.CGCashShopPointRecv(lpObj->Index);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//		}
//		break;
//
//		case 4: // gp sang wc
//		{
//			if (lpObj->Coin3 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index, 0,  0, -mGiaTriNap, 0, "Tru GP Doi SANG WC");
//
//				GDSetCoinSend(lpObj->Index, GiaTriWC, 0, 0, 0, "Cong WC TU GP");
//				gCashShop.CGCashShopPointRecv(lpObj->Index);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//		}
//		break;
//
//
//
//		case 5: //gp sang wp
//		{
//			if (lpObj->Coin3 > mGiaTriNap)
//			{
//				GDSetCoinSend(lpObj->Index, 0,  0, -mGiaTriNap, 0, "Tru GP Doi SANG WP");
//
//				GDSetCoinSend(lpObj->Index, 0, GiaTriWC, 0, 0, "Cong WP TU GP");
//				gCashShop.CGCashShopPointRecv(lpObj->Index);
//			}
//			else
//			{
//				gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Ban Lam Gi Co Du WC");
//				return;
//			}
//		}
//		break;
//
//		default:
//			break;
//		}
//		
//	}
//
//
//}

void CIGMUExChangeCoin::XuLyDoiCoin(XULY_CGPACKET_COIN* lpMsg, int aIndex)
{
    LPOBJ lpObj = &gObj[aIndex];

    if (!gObjIsConnected(aIndex) || !this->Active || this->m_IGMUExChangeCoinInfo.empty())
    {
        return;
    }

#if (CB_EventArenaPvP)
    if (lpObj->ArenaEventStatus)
    {
        return;
    }
#endif

    // Kiểm tra nếu giao dịch đang diễn ra
    if (lpObj->Transaction)
    {
        gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Giao dịch đang xử lý, vui lòng chờ.");
        return;
    }

    lpObj->Transaction = 1; // Khóa giao dịch

    int mGiaTriNap = lpMsg->ThaoTac;

    if (mGiaTriNap <= 0)
    {
        gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Số lượng không hợp lệ.");
        lpObj->Transaction = 0;
        return;
    }

    // Kiểm tra loại coin hợp lệ
    if (lpMsg->Type < 0 || lpMsg->Type >= this->m_IGMUExChangeCoinInfo.size())
    {
        gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Loại coin không hợp lệ.");
        lpObj->Transaction = 0;
        return;
    }

    int Rate = this->m_IGMUExChangeCoinInfo[lpMsg->Type].Rate;

    if (Rate <= 0)
    {
        gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, "Tỉ lệ chuyển đổi không hợp lệ.");
        lpObj->Transaction = 0;
        return;
    }

    int GiaTriWC = static_cast<int>(mGiaTriNap * static_cast<double>(Rate) / 100);

    switch (lpMsg->Type)
    {
    case 0: // WC -> WP
        if (lpObj->Coin1 >= mGiaTriNap)
        {
            lpObj->Coin1 -= mGiaTriNap;
            lpObj->Coin2 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, -mGiaTriNap, GiaTriWC, 0,  "Doi WC sang WP");
        }
        break;
    case 1: // WC -> GP
        if (lpObj->Coin1 >= mGiaTriNap)
        {
            lpObj->Coin1 -= mGiaTriNap;
            lpObj->Coin3 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, -mGiaTriNap, 0, GiaTriWC,  "Doi WC sang GP");
        }
        break;
    case 2: // WP -> WC
        if (lpObj->Coin2 >= mGiaTriNap)
        {
            lpObj->Coin2 -= mGiaTriNap;
            lpObj->Coin1 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, GiaTriWC, -mGiaTriNap, 0,  "Doi WP sang WC");
        }
        break;
    case 3: // WP -> GP
        if (lpObj->Coin2 >= mGiaTriNap)
        {
            lpObj->Coin2 -= mGiaTriNap;
            lpObj->Coin3 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, 0, -mGiaTriNap, GiaTriWC, "Doi WP sang GP");
        }
        break;
    case 4: // GP -> WC
        if (lpObj->Coin3 >= mGiaTriNap)
        {
            lpObj->Coin3 -= mGiaTriNap;
            lpObj->Coin1 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, GiaTriWC, 0, -mGiaTriNap,  "Doi GP sang WC");
        }
        break;
    case 5: // GP -> WP
        if (lpObj->Coin3 >= mGiaTriNap)
        {
            lpObj->Coin3 -= mGiaTriNap;
            lpObj->Coin2 += GiaTriWC;
            GDSetCoinSend(lpObj->Index, 0, GiaTriWC, -mGiaTriNap,  "Doi GP sang WP");
        }
        break;
    default:
        break;
    }

    gCashShop.GCSendCoin(lpObj, lpObj->Coin1, lpObj->Coin2, lpObj->Coin3);

    lpObj->Transaction = 0; // Mở khóa giao dịch
}