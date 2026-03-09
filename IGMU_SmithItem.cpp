#include "stdafx.h"
#include "User.h"
#include "Log.h"
#include "..\..\Util\readscript.h"
#include "IGMU_SmithItem.h"
#include "CashShop.h"
#include "Notice.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "Util.h"
#include "Message.h"
#include "ItemLevel.h"
#if(CB_SmithItem)
CBSmithItem gCBSmithItem;

void CBSmithItem::LoadXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	pugi::xml_node oShopTuChon = file.child("ShopTuChon");
	this->Enabled = oShopTuChon.attribute("Enable").as_int();

	this->pLevel = oShopTuChon.child("ItemLevel").text().as_int(0);
	this->pOpt = oShopTuChon.child("ItemOption").text().as_int(0);
	this->pLuck = oShopTuChon.child("ItemLuck").text().as_int(0);
	this->pSkill = oShopTuChon.child("ItemSkill").text().as_int(0);
	this->pExc =    oShopTuChon.child("ItemExcOption").text().as_int(0);
	this->pExc1 =  oShopTuChon.child("ItemExcOption1").text().as_int(0);
	this->pExc2 =  oShopTuChon.child("ItemExcOption2").text().as_int(0);
	this->pExc3 =  oShopTuChon.child("ItemExcOption3").text().as_int(0);
	this->pExc4 =  oShopTuChon.child("ItemExcOption4").text().as_int(0);
	this->pExc5 =  oShopTuChon.child("ItemExcOption5").text().as_int(0);

	pugi::xml_node LimitBuy = oShopTuChon.child("LimitBuy");
	this->MaxLevel = LimitBuy.attribute("ItemMaxLevel").as_int();
	this->MaxOpt =LimitBuy.attribute("ItemMaxOption").as_int();
	this->MaxExc =LimitBuy.attribute("ItemMaxExcOption").as_int();
	this->MaxLuck = LimitBuy.attribute("ItemMaxLuck").as_int();
	this->MaxSkill = LimitBuy.attribute("ItemMaxSkill").as_int();

	//= Mess Load
	this->m_MessageInfoBP.clear();
	pugi::xml_node Message = oShopTuChon.child("Message");
	for (pugi::xml_node msg = Message.child("Msg"); msg; msg = msg.next_sibling())
	{
		MESSAGE_INFO info;

		info.Index = msg.attribute("Index").as_int();

		strcpy_s(info.Message, msg.attribute("Text").as_string());

		this->m_MessageInfoBP.insert(std::pair<int, MESSAGE_INFO>(info.Index, info));
	}
	//===

	//==Data Shop
	this->m_DataShop.clear();
	pugi::xml_node DataShop = oShopTuChon.child("DataShop");
	int CountButton = 0;
	for (pugi::xml_node mButton = DataShop.child("Button"); mButton; mButton = mButton.next_sibling())
	{
		DATA_SHOP infoData;
		infoData.Enabled = mButton.attribute("Enable").as_int();
		if (infoData.Enabled == 0) continue;
		
		//strcpy_s(infoData.CatName, mButton.attribute("CatName").as_string());
		strncpy_s(infoData.CatName, sizeof(infoData.CatName), mButton.attribute("CatName").as_string(), sizeof(infoData.CatName) - 1);
		infoData.CatName[sizeof(infoData.CatName) - 1] = '\0'; // đảm bảo kết thúc chuỗi

		infoData.m_ItemDataShop.clear();
		for (pugi::xml_node mItem = mButton.child("Item"); mItem; mItem = mItem.next_sibling())
		{
			ITEM_DATA_SHOP infoItem;
			int mItemIndex = mItem.attribute("ItemIndex").as_int();
			int mItemType  = mItem.attribute("ItemType").as_int();
			infoItem.ItemIndex = GET_ITEM(mItemIndex, mItemType);
			infoItem.Price1Days = mItem.attribute("Price1Days").as_int(0);
			infoItem.Price7Days = mItem.attribute("Price7Days").as_int(0);
			infoItem.Price30Days = mItem.attribute("Price30Days").as_int(0);
			infoItem.PriceForever = mItem.attribute("PriceForever").as_int(0);
			infoItem.X = mItem.attribute("PosX").as_int(0);
			infoItem.Y = mItem.attribute("PosY").as_int(0);
			infoItem.SizeBmd = mItem.attribute("SizeBMD").as_float(0);
			//LogAdd(LOG_RED, "infoItem.X %d infoItem.Y %d", infoItem.X, infoItem.Y);
			infoData.m_ItemDataShop.push_back(infoItem);
		}
		CountButton++;
		if (CountButton >= 14) break;
		this->m_DataShop.push_back(infoData);
	}
	LogAdd(LOG_GREEN, "[ShopTuChon] %d DataShop Size %d",this->Enabled, this->m_DataShop.size());
	/*if (this->Enabled)
	{
		for (int n = OBJECT_START_USER; n < MAX_OBJECT; n++)
		{
			if (gObj[n].Type == OBJECT_USER && gObj[n].Connected == OBJECT_ONLINE)
			{
				gCBSmithItem.SendInfo(n);
				gCBSmithItem.SendInfoDataItemCat(n);
			}
		}
	}*/

}
char* CBSmithItem::GetMessage(int index) // OK
{
	std::map<int, MESSAGE_INFO>::iterator it = this->m_MessageInfoBP.find(index);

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

void CBSmithItem::SendInfo(int aIndex)
{
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}
	if(!this->Enabled)
	{
		return;
	}

	BYTE send[4096];
	REQUEST_INFO pMsg;
	pMsg.header.set(0xD3, 0x15, 0);
	int size = sizeof(pMsg);

	pMsg.TypeRequest = eSetInfoConfig;
	pMsg.NumberCat = 0;
	pMsg.Count = 0;

	SDHP_SENDSVSHOP pInfo;
	pInfo.MaxLevel = this->MaxLevel;
	pInfo.MaxOpt = this->MaxOpt;
	pInfo.MaxExc = this->MaxExc;
	pInfo.MaxSkill = this->MaxSkill;
	pInfo.MaxLuck = this->MaxLuck;
	pInfo.pLevel = this->pLevel;
	pInfo.pOpt = this->pOpt;
	pInfo.pSkill = this->pSkill;
	pInfo.pLuck = this->pLuck;
	pInfo.pExc = this->pExc;
	pInfo.pExc1 = this->pExc1;
	pInfo.pExc2 = this->pExc2;
	pInfo.pExc3 = this->pExc3;
	pInfo.pExc4 = this->pExc4;
	pInfo.pExc5 = this->pExc5;
	pInfo.TotalPrice = this->TotalPrice;

	memcpy(&send[size], &pInfo, sizeof(pInfo));
	size += sizeof(pInfo);
	pMsg.Count++;

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex,send, size);
	//====
	SendInfoButton(aIndex);
}
void CBSmithItem::SendInfoButton(int aIndex)
{
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}
	if (!this->Enabled)
	{
		return;
	}

	BYTE send[4096];
	REQUEST_INFO pMsg;
	pMsg.header.set(0xD3, 0x15, 0);
	int size = sizeof(pMsg);

	pMsg.TypeRequest = eSetButtonData;
	pMsg.NumberCat = 0;
	pMsg.Count = 0;


	for (std::vector<DATA_SHOP>::iterator it = this->m_DataShop.begin(); it != this->m_DataShop.end(); it++)
	{
		if (!it->Enabled) continue;
		DATA_BUTTON_SEND pInfo;
		memcpy(pInfo.CatName, it->CatName, sizeof(pInfo.CatName));
		pInfo.CountItem = it->m_ItemDataShop.size();
		if ((size + sizeof(pInfo)) >= 4096) break;
		memcpy(&send[size], &pInfo, sizeof(pInfo));
		size += sizeof(pInfo);
		pMsg.Count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}
void CBSmithItem::SendInfoDataItemCat(int aIndex,int CatNum)
{
	if (gObjIsConnected(aIndex) == 0)
	{
		return;
	}
	if (!this->Enabled)
	{
		return;
	}

	BYTE send[4096];
	REQUEST_INFO pMsg;
	pMsg.header.set(0xD3, 0x15, 0);
	int size = sizeof(pMsg);

	pMsg.TypeRequest = eSetDataItemCat;
	pMsg.NumberCat = CatNum;
	pMsg.Count = 0;

	/*if (!this->m_DataShop[CatNum].Enabled || CatNum > this->m_DataShop.size())
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4), 1);
		return;
	}*/
	/*LogAdd(LOG_RED, "[DEBUG] CatNum=%d / DataShopSize=%d", CatNum, this->m_DataShop.size());*/

	if (CatNum < 0 || CatNum >= this->m_DataShop.size() || !this->m_DataShop[CatNum].Enabled)
	{
		gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4), 1);
		return;
	}


	for (std::vector<ITEM_DATA_SHOP>::iterator it = this->m_DataShop[CatNum].m_ItemDataShop.begin(); it != this->m_DataShop[CatNum].m_ItemDataShop.end(); it++)
	{
		for (int n = 0; n < MAX_CLASS; n++)
		{
			it->Class[n] = gItemManager.CheckItemRequireClassUnick2(n, it->ItemIndex);
			/*LogAdd(LOG_RED, "SendINfo List Item %d", it->Class[n]);*/
		}

		if ((size + sizeof(ITEM_DATA_SHOP)) >= 4096) break;

		memcpy(&send[size], &*it, sizeof(ITEM_DATA_SHOP));
		size += sizeof(ITEM_DATA_SHOP);
		pMsg.Count++;
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}
//0xD3 -> 0x15
void CBSmithItem::RecvProtocol(BYTE* aRecv, int aIndex)
{
	if (!aRecv) return;

	if (!OBJECT_USER_RANGE(aIndex))
	{
		return;
	}

	if (!this->Enabled)
	{
		return;
	}

	REQUEST_INFO* lpMsg = (REQUEST_INFO*)aRecv;

	LPOBJ lpObj = &gObj[aIndex];

	if (gObj[aIndex].IsBot >= 1 || gObj[aIndex].m_OfflineMode != 0 /*|| gObj[aIndex].IsFakeOnline != 0*/)
	{
		return;
	}


	if (lpObj->Interface.type != INTERFACE_NONE || lpObj->Interface.use != 0 || lpObj->Transaction == 1)
	{
		return;
	}

	// Ngăn chặn `dupe item` bằng cách khóa giao dịch
	if (lpObj->Transaction == 1)
	{
		LogAdd(LOG_RED, "[SmithItem] Warning: Player %s đang giao dịch, không thể mua đồ!", lpObj->Name);
		return;
	}

	switch (lpMsg->TypeRequest)
	{
	case CBSmithItem::eClientOpenWindow:
		{
			this->SendInfoDataItemCat(aIndex, lpMsg->NumberCat);
		}
		break;
	case CBSmithItem::eClientBuyItem:
		{
			int CatNum = lpMsg->NumberCat;
			for (int n = 0; n < lpMsg->Count; n++)
			{
				CLIEN_GS_BUY lpInfo = *(CLIEN_GS_BUY*)(((BYTE*)lpMsg) + sizeof(REQUEST_INFO) + (sizeof(CLIEN_GS_BUY) * n));

				//LogAdd(LOG_RED, "[DEBUG] CatNum=%d / DataShopSize=%d", CatNum, this->m_DataShop.size());


				if (CatNum < 0 || CatNum >= this->m_DataShop.size() || !this->m_DataShop[CatNum].Enabled)
				{
					gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4),2);
					return;
				}
				if (lpInfo.NumberSlot > this->m_DataShop[CatNum].m_ItemDataShop.size())
				{
					gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4), 3);
					return;
				}
				int NumberSlotItem = lpInfo.NumberSlot;

				if (this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].ItemIndex != lpInfo.ItemIndex)
				{
					LogAdd(LOG_GREEN, "Buy Cat %d ,Num %d Item %d <> %d", CatNum, NumberSlotItem, this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].ItemIndex, lpInfo.ItemIndex);
					gNotice.GCNoticeSend(aIndex, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(4), 4);
					return;
				}
				if (lpInfo.mLevel > this->MaxLevel)
				{
					//Hack attempt
					gLog.Output(LOG_SMITHITEM, "[SmithItem] Attempted Character-Buy item with Hack in LEVEL [%s][%s]", gObj[aIndex].Account, gObj[aIndex].Name);
					return;
				}
				if (lpInfo.mOpt > this->MaxOpt)
				{
					//Hack attempt
					gLog.Output(LOG_SMITHITEM, "[SmithItem] Attempted Character-Buy item with Hack in OPT [%s][%s]", gObj[aIndex].Account, gObj[aIndex].Name);
					return;
				}
				if (lpInfo.mLuck > this->MaxLuck)
				{
					gLog.Output(LOG_SMITHITEM, "[SmithItem] Attempted Character-Buy item with Hack in LUCK [%s][%s]", gObj[aIndex].Account, gObj[aIndex].Name);
					return;
				}
				if (lpInfo.mSkill > this->MaxSkill)
				{
					//Hack attempt
					gLog.Output(LOG_SMITHITEM, "[SmithItem] Attempted Character-Buy item with Hack in SKILL [%s][%s]", gObj[aIndex].Account, gObj[aIndex].Name);
					return;
				}
				if (lpInfo.mExc > this->MaxExc)
				{
					//Hack attempt
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "Your can chose only %d Excellent Option", this->MaxExc);
					gLog.Output(LOG_SMITHITEM, "[SmithItem] Attempted Character-Buy item with Hack in EXCOPT [%s][%s]", gObj[aIndex].Account, gObj[aIndex].Name);
					return;
				}
				if (gItemManager.CheckItemInventorySpace(lpObj, lpInfo.ItemIndex) == 0)
				{
					gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessageA(1));
					return;
				}
				//==Gia Goc Item
				int Val = 0;
				switch (lpInfo.Days)
				{
				case 0:
				{
					Val = this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].Price1Days;
				}break;
				case 1:
				{
					Val = this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].Price7Days;
				}break;
				case 2:
				{
					Val = this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].Price30Days;
				}break;
				case 3:
				{
					Val = this->m_DataShop[CatNum].m_ItemDataShop[NumberSlotItem].PriceForever;
				}break;
				}
				int Total = Val;

				if (Val == 0)
				{
					//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "You cant buy items with that number of days!");
					return;
				}
				BYTE EXCARC = 0;
				if (lpInfo.ExcOption == 1)
				{
					EXCARC += 32;
					Total += this->pExc;
				}
				if (lpInfo.ExcOption1 == 1)
				{
					EXCARC += 16;
					Total += this->pExc1;
				}
				if (lpInfo.ExcOption2 == 1)
				{
					EXCARC += 8;
					Total += this->pExc2;
				}
				if (lpInfo.ExcOption3 == 1)
				{
					EXCARC += 4;
					Total += this->pExc3;
				}
				if (lpInfo.ExcOption4 == 1)
				{
					EXCARC += 2;
					Total += this->pExc4;
				}
				if (lpInfo.ExcOption5 == 1)
				{
					EXCARC += 1;
					Total += this->pExc5;
				}
				Total += (lpInfo.mLevel * this->pLevel);
				Total += (lpInfo.mLuck * this->pLuck);
				Total += (lpInfo.mOpt * this->pOpt);
				Total += (lpInfo.mSkill * this->pSkill);

				if (lpObj->Coin1 < Total)
				{
					gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), Total);
					return;
				}

				// Khóa giao dịch (ngăn chặn `dupe item`)
				lpObj->Transaction = 1;

				if (lpObj->Coin1 >= Total)
				{
					int Days = 0;
					switch (lpInfo.Days)
					{
					case 0:
					{
						Days = 1;
					}break;
					case 1:
					{
						Days = 7;
					}break;
					case 2:
					{
						Days = 30;
					}break;
					}
					time_t t = time(NULL);
					localtime(&t);
					DWORD iTime = (Days>0)?(DWORD)t + Days * 86400: Days;
					GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, lpInfo.ItemIndex, lpInfo.mLevel, 0, lpInfo.mSkill, lpInfo.mLuck, lpInfo.mOpt, -1, EXCARC, 0, 0, 0, 0, 0xFF, iTime);
					GDSetCoinSend(lpObj->Index, -(Total),0, 0, "TruCoinSmithItem");
					//gCashShop.GDCashShopSubPointSaveSend(lpObj->Index, 0, Total, 0, 0, 0);
					gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(3),gItemLevel.GetItemName(lpInfo.ItemIndex, lpInfo.mLevel), Total);

					// Mở khóa giao dịch sau khi hoàn tất
					lpObj->Transaction = 0;

					gLog.Output(LOG_BUY_SHOP, "[SmithItem](%s)(%s) Buy Item:%d Price:%d Total:%d [Level:%d Option:%d Luck:%d Skill:%d ExcCount:%d ExcOpt: %d]",
						gObj[aIndex].Account, gObj[aIndex].Name, lpInfo.ItemIndex, Val, Total, lpInfo.mLevel, lpInfo.mOpt, lpInfo.mLuck, lpInfo.mSkill, lpInfo.mExc, EXCARC);
				}
				else
				{
					gNotice.GCNoticeSend(lpObj->Index, eMessageBox, 0, 0, 0, 0, 0, this->GetMessageA(2), Total);
				}
			}
		}
		break;
	default:
		break;
	}
}

#endif
