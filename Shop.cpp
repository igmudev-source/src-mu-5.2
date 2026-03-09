// Shop.cpp: implementation of the CShop class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
//#include "ItemValue.h"
#include "Shop.h"
#include "SocketItemOption.h"
#include "SocketItemType.h"
#include "MemScript.h"
#include "User.h"
#include "Util.h"

CShop gShop;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CShop::CShop() // OK
{
	this->Init();
}

CShop::~CShop() // OK
{

}

void CShop::Init() // OK
{
	for(int n=0;n < SHOP_SIZE;n++)
	{
		this->m_Item[n].Clear();
		this->m_InventoryMap[n] = -1;
	}
}

void CShop::Load(char* path) // OK
{
	CMemScript* lpMemScript = new CMemScript;

	if(lpMemScript == 0)
	{
		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR,path);
		return;
	}

	if(lpMemScript->SetBuffer(path) == 0)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
		delete lpMemScript;
		return;
	}

	this->Init();

	try
	{
		while(true)
		{
			if(lpMemScript->GetToken() == TOKEN_END)
			{
				break;
			}

			if(strcmp("end",lpMemScript->GetString()) == 0)
			{
				break;
			}

			int ItemIndex = SafeGetItem(GET_ITEM(lpMemScript->GetNumber(),lpMemScript->GetAsNumber()));

			int ItemLevel = lpMemScript->GetAsNumber();

			int ItemDurability = lpMemScript->GetAsNumber();

			int ItemOption1 = lpMemScript->GetAsNumber();

			int ItemOption2 = lpMemScript->GetAsNumber();

			int ItemOption3 = lpMemScript->GetAsNumber();

			int ItemNewOption = lpMemScript->GetAsNumber();

			int AncOption = lpMemScript->GetAsNumber();

			int JOH	= lpMemScript->GetAsNumber();

			int OpEx = lpMemScript->GetAsNumber();

			int Socket1 = lpMemScript->GetAsNumber();

			int Socket2 = lpMemScript->GetAsNumber();

			int Socket3 = lpMemScript->GetAsNumber();

			int Socket4 = lpMemScript->GetAsNumber();

			int Socket5 = lpMemScript->GetAsNumber();

			this->InsertItemNew(ItemIndex,ItemLevel,ItemDurability,ItemOption1,ItemOption2,ItemOption3,ItemNewOption,AncOption,JOH,OpEx,Socket1,Socket2,Socket3,Socket4,Socket5,0);
		}
	}
	catch(...)
	{
		ErrorMessageBox(lpMemScript->GetLastError());
	}

	delete lpMemScript;
}

void CShop::ShopItemSet(int slot,BYTE type) // OK
{
	if(SHOP_INVENTORY_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if(gItemManager.GetInfo(this->m_Item[slot].m_Index,&ItemInfo) == 0)
	{
		return;
	}

	int x = slot%8;
	int y = slot/8;

	if((x+ItemInfo.Width) > 8 || (y+ItemInfo.Height) > 15)
	{
		return;
	}

	for(int sy=0;sy < ItemInfo.Height;sy++)
	{
		for(int sx=0;sx < ItemInfo.Width;sx++)
		{
			this->m_InventoryMap[(((sy+y)*8)+(sx+x))] = type;
		}
	}
}

BYTE CShop::ShopRectCheck(int x,int y,int width,int height) // OK
{
	if((x+width) > 8 || (y+height) > 15)
	{
		return 0xFF;
	}

	for(int sy=0;sy < height;sy++)
	{
		for(int sx=0;sx < width;sx++)
		{
			if(this->m_InventoryMap[(((sy+y)*8)+(sx+x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return ((y*8)+x);
}

void CShop::InsertItem(int ItemIndex,int ItemLevel,int ItemDurability,int ItemOption1,int ItemOption2,int ItemOption3,int ItemNewOption,int ItemValue) // OK
{
	ITEM_INFO ItemInfo;

	if(gItemManager.GetInfo(ItemIndex,&ItemInfo) == 0)
	{
		return;
	}

	for(int y=0;y < 15;y++)
	{
		for(int x=0;x < 8;x++)
		{
			if(this->m_InventoryMap[((y*8)+x)] == 0xFF)
			{
				BYTE slot = this->ShopRectCheck(x,y,ItemInfo.Width,ItemInfo.Height);

				if(slot != 0xFF)
				{
					this->m_Item[slot].m_Level = ItemLevel;
					this->m_Item[slot].m_Durability = (float)((ItemDurability==0)?gItemManager.GetItemDurability(ItemIndex,ItemLevel,ItemNewOption,0):ItemDurability);
					this->m_Item[slot].Convert(ItemIndex,ItemOption1,ItemOption2,ItemOption3,ItemNewOption,0,0,0,0,0xFF);
					this->m_Item[slot].m_PcPointValue = ItemValue;
					this->ShopItemSet(slot,1);
					return;
				}
			}
		}
	}
}

void CShop::InsertItemNew(int ItemIndex,int ItemLevel,int ItemDurability,int ItemOption1,int ItemOption2,int ItemOption3,int ItemNewOption,int Anc, int JOH, int OpEx, int Socket1, int Socket2, int Socket3, int Socket4, int Socket5, int ItemValue) // OK
{
	ITEM_INFO ItemInfo;

	if(gItemManager.GetInfo(ItemIndex,&ItemInfo) == 0)
	{
		return;
	}

	for(int y=0;y < 15;y++)
	{
		for(int x=0;x < 8;x++)
		{
			if(this->m_InventoryMap[((y*8)+x)] == 0xFF)
			{
				BYTE slot = this->ShopRectCheck(x,y,ItemInfo.Width,ItemInfo.Height);

				if(slot != 0xFF)
				{
					this->m_Item[slot].m_Level = ItemLevel;
					this->m_Item[slot].m_Durability = (float)((ItemDurability==0)?gItemManager.GetItemDurability(ItemIndex,ItemLevel,ItemNewOption,0):ItemDurability);


					BYTE ItemSocketOption[MAX_SOCKET_OPTION] = {0xFF,0xFF,0xFF,0xFF,0xFF};

					int qtd;

					if (gSocketItemType.CheckSocketItemType(ItemIndex) == 1)
					{
						qtd = gSocketItemType.GetSocketItemMaxSocket(ItemIndex);

						ItemSocketOption[0] = (BYTE)((qtd > 0)?((Socket1 != 255)?Socket1:255):255);
						ItemSocketOption[1] = (BYTE)((qtd > 1)?((Socket2 != 255)?Socket2:255):255);
						ItemSocketOption[2] = (BYTE)((qtd > 2)?((Socket3 != 255)?Socket3:255):255);
						ItemSocketOption[3] = (BYTE)((qtd > 3)?((Socket4 != 255)?Socket4:255):255);
						ItemSocketOption[4] = (BYTE)((qtd > 4)?((Socket5 != 255)?Socket5:255):255);
					}


					this->m_Item[slot].Convert(ItemIndex,ItemOption1,ItemOption2,ItemOption3,ItemNewOption,Anc,JOH,OpEx,ItemSocketOption,0xFF);
					
					this->m_Item[slot].m_PcPointValue = ItemValue;

					this->ShopItemSet(slot,1);
					return;
				}
			}
		}
	}
}

bool CShop::GetItem(CItem* lpItem,int slot) // OK
{
	if(SHOP_INVENTORY_RANGE(slot) != 0)
	{
		if(this->m_Item[slot].IsItem() != 0)
		{
			(*lpItem) = this->m_Item[slot];
			return 1;
		}
	}

	return 0;
}

CItem* CShop::GetInventory()
{
	return m_Item;
}

long CShop::GetItemCount() // OK
{
	int count = 0;

	for(int n=0;n < SHOP_SIZE;n++)
	{
		if(this->m_Item[n].IsItem() != 0)
		{
			count++;
		}
	}

	return count;
}

bool CShop::GCShopItemListSend(int aIndex) // OK
{
	BYTE send[2048];

	PMSG_SHOP_ITEM_LIST_SEND pMsg;

	pMsg.header.set(0x31,0);

	int size = sizeof(pMsg);

	pMsg.type = 0;

	pMsg.count = 0;

	PMSG_SHOP_ITEM_LIST info;

	for(int n=0;n < SHOP_SIZE;n++)
	{
		if(this->m_Item[n].IsItem() != 0)
		{
			info.slot = n;

			gItemManager.ItemByteConvert(info.ItemInfo,this->m_Item[n]);

			memcpy(&send[size],&info,sizeof(info));
			size += sizeof(info);

			pMsg.count++;
		}
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send,&pMsg,sizeof(pMsg));

	DataSend(aIndex,send,size);

	this->GCItemValueSend(aIndex);
	this->GCItemValueSendInv(aIndex);
	return 1;
}

void CShop::GCItemValueSend(int Index)
{
#if (GAMESERVER_CLIENTE_UPDATE >= 9)
	if(gObjIsConnected(Index) == false)
	{
		return;
	}

	LPOBJ lpObj = &gObj[Index];

	if((GetTickCount()-lpObj->ShopValueSendDelay) < (DWORD)1200)
	{
		return;
	}

	BYTE send[8192];

	PMSG_ITEM_VALUE_SEND pMsg = { 0 };

	pMsg.header.set(0xF3,0xE9,0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	ITEM_VALUE_DATA info;

	for(int n=0;n < SHOP_SIZE;n++)
	{
		if(this->m_Item[n].IsItem() != 0)
		{
			info.index = this->m_Item[n].m_Index;

			info.level = this->m_Item[n].m_Level;

			info.newopt = this->m_Item[n].m_NewOption;

			info.type = 0;

			info.value = this->m_Item[n].m_BuyMoney;

			info.buysell = 0;

			if (this->m_Item[n].Coin1 > 0)
			{
				info.type = 1;
				info.value = this->m_Item[n].Coin1;
			}
			if (this->m_Item[n].Coin2 > 0)
			{
				info.type = 2;
				info.value = this->m_Item[n].Coin2;
			}
			if (this->m_Item[n].Coin3 > 0)
			{
				info.type = 3;
				info.value = this->m_Item[n].Coin3;
			}

			info.sellvalue = 0;

			if (this->m_Item[n].Sell>0)
			{
				info.sellvalue = this->m_Item[n].m_SellMoney;
			}

			pMsg.count++;

			memcpy(&send[size],&info,sizeof(info));
			size += sizeof(info);
		}
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(Index, send, size);

	lpObj->ShopValueSendDelay = GetTickCount();

#endif
	return;
}


//void CShop::GCItemValueSendInv(int Index)
//{
//	if (gObjIsConnected(Index) == false)
//	{
//		return;
//	}
//
//	LPOBJ lpObj = &gObj[Index];
//
//
//	BYTE send[4096];
//
//	PMSG_ITEM_VALUE_SEND pMsg = { 0 };
//
//	pMsg.header.set(0xF3, 0xEF, 0);
//
//	int size = sizeof(pMsg);
//
//	pMsg.count = 0;
//
//	ITEM_VALUE_DATA info;
//
//	for(int n=0;n < INVENTORY_FULL_SIZE;n++)
//	{
//		if(lpObj->Inventory[n].IsItem() != 0)
//		{
//			info.index = lpObj->Inventory[n].m_Index;
//
//			info.level = lpObj->Inventory[n].m_Level;
//
//			info.newopt = lpObj->Inventory[n].m_NewOption;
//
//			info.type = 0;
//
//			if (lpObj->Inventory[n].Coin1 > 0)
//			{
//				info.type = 1;
//			}
//			if (lpObj->Inventory[n].Coin2 > 0)
//			{
//				info.type = 2;
//			}
//			if (lpObj->Inventory[n].Coin3 > 0)
//			{
//				info.type = 3;
//			}
//
//			info.value = lpObj->Inventory[n].m_BuyMoney;
//
//			info.buysell = 1;
//
//			//info.sellvalue = 0;
//
//			if (lpObj->Inventory[n].Sell > 0)
//			{
//				info.sellvalue = lpObj->Inventory[n].m_SellMoney;
//			}
//			else
//			{
//				info.sellvalue = 0;
//			}
//
//			pMsg.count++;
//
//			memcpy(&send[size],&info,sizeof(info));
//			size += sizeof(info);
//		}
//	}
//#if(GAMESERVER_UPDATE>=701)
//
//		if(lpObj->Inventory[236].IsItem() != 0)
//		{
//			info.index = lpObj->Inventory[236].m_Index;
//
//			info.level = lpObj->Inventory[236].m_Level;
//
//			info.newopt = lpObj->Inventory[236].m_NewOption;
//
//			info.type = 0;
//
//			if (lpObj->Inventory[236].Coin1 > 0)
//			{
//				info.type = 1;
//			}
//			if (lpObj->Inventory[236].Coin2 > 0)
//			{
//				info.type = 2;
//			}
//			if (lpObj->Inventory[236].Coin3 > 0)
//			{
//				info.type = 3;
//			}
//
//			info.value = lpObj->Inventory[236].m_BuyMoney;
//
//			info.buysell = 1;
//
//			//info.sellvalue = 0;
//
//			if (lpObj->Inventory[236].Sell > 0)
//			{
//				info.sellvalue = lpObj->Inventory[236].m_SellMoney;
//			}
//			else
//			{
//				info.sellvalue = 0;
//			}
//
//			pMsg.count++;
//
//			memcpy(&send[size],&info,sizeof(info));
//			size += sizeof(info);
//		}
//#endif
//
//	pMsg.header.size[0] = SET_NUMBERHB(size);
//	pMsg.header.size[1] = SET_NUMBERLB(size);
//	// ---
//	memcpy(send,&pMsg,sizeof(pMsg));
//
//	DataSend(Index,send,size);
//
//	lpObj->ShopValueSendDelay = GetTickCount();
//	return;
//}

void CShop::GCItemValueSendInv(int aIndex)
{
	// 1) Kiểm tra index & trạng thái kết nối thật chặt
	if (!OBJECT_RANGE(aIndex))                return;
	if (gObjIsConnectedGP(aIndex) == 0)      return; // chặt hơn gObjIsConnected
	LPOBJ lpObj = &gObj[aIndex];
	if (lpObj == NULL)                        return;

	// 2) Buffer đủ lớn + chống tràn
	BYTE send[8192]; // 8KB: dư cho ~300 item value
	memset(send, 0, sizeof(send));

	PMSG_ITEM_VALUE_SEND pMsg;
	memset(&pMsg, 0, sizeof(pMsg));
	pMsg.header.set(0xF3, 0xEF, 0);

	int size = sizeof(pMsg);
	pMsg.count = 0;

	ITEM_VALUE_DATA info;
	memset(&info, 0, sizeof(info));

	// 3) Bảo vệ biên inventory
	//    Dùng giá trị nhỏ nhất để không đọc quá mảng
	int invMax = INVENTORY_FULL_SIZE;
#if defined(INVENTORY_SIZE)
	if (invMax > INVENTORY_SIZE) invMax = INVENTORY_SIZE;
#endif
	if (invMax < 0) invMax = 0;

	// 4) Duyệt inventory an toàn + chống tràn gói
	for (int n = 0; n < invMax; n++)
	{
		// phòng trường hợp lpObj bị vô hiệu giữa chừng do disconnect
		if (gObjIsConnectedGP(aIndex) == 0) break;

		if (lpObj->Inventory[n].IsItem() != 0)
		{
			info.index = lpObj->Inventory[n].m_Index;
			info.level = lpObj->Inventory[n].m_Level;
			info.newopt = lpObj->Inventory[n].m_NewOption;
			info.type = 0;

			if (lpObj->Inventory[n].Coin1 > 0) info.type = 1;
			if (lpObj->Inventory[n].Coin2 > 0) info.type = 2;
			if (lpObj->Inventory[n].Coin3 > 0) info.type = 3;

			info.value = lpObj->Inventory[n].m_BuyMoney;
			info.buysell = 1;
			info.sellvalue = (lpObj->Inventory[n].Sell > 0) ? lpObj->Inventory[n].m_SellMoney : 0;

			// Chống tràn buffer (rất quan trọng)
			if ((size + (int)sizeof(info)) > (int)sizeof(send))
			{
				LogAdd(LOG_RED, "[GCItemValueSendInv] overflow prevented idx=%d count=%d size=%d",
					aIndex, pMsg.count, size);
				break;
			}

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);
			pMsg.count++;
		}
	}

#if (GAMESERVER_UPDATE >= 701)
	// 5) Slot 236 (đồ cánh?) – chỉ xử lý nếu CHƯA duyệt ở vòng for trên
	const int exSlot = 236;
	if (exSlot >= invMax) // tránh lặp lại nếu INVENTORY_FULL_SIZE đã bao gồm 236
	{
		if (exSlot < INVENTORY_MAX && lpObj->Inventory[exSlot].IsItem() != 0)
		{
			info.index = lpObj->Inventory[exSlot].m_Index;
			info.level = lpObj->Inventory[exSlot].m_Level;
			info.newopt = lpObj->Inventory[exSlot].m_NewOption;
			info.type = 0;

			if (lpObj->Inventory[exSlot].Coin1 > 0) info.type = 1;
			if (lpObj->Inventory[exSlot].Coin2 > 0) info.type = 2;
			if (lpObj->Inventory[exSlot].Coin3 > 0) info.type = 3;

			info.value = lpObj->Inventory[exSlot].m_BuyMoney;
			info.buysell = 1;
			info.sellvalue = (lpObj->Inventory[exSlot].Sell > 0) ? lpObj->Inventory[exSlot].m_SellMoney : 0;

			if ((size + (int)sizeof(info)) <= (int)sizeof(send))
			{
				memcpy(&send[size], &info, sizeof(info));
				size += sizeof(info);
				pMsg.count++;
			}
			else
			{
				LogAdd(LOG_RED, "[GCItemValueSendInv] overflow exSlot=%d idx=%d size=%d",
					exSlot, aIndex, size);
			}
		}
	}
#endif

	// 6) Gói header size & gửi
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));

	if (gObjIsConnectedGP(aIndex) != 0) // kiểm tra lần cuối trước khi gửi
	{
		DataSend(aIndex, send, size);
		lpObj->ShopValueSendDelay = GetTickCount();
	}
}
