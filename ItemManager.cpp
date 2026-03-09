// ItemManager.cpp: implementation of the CItemManager class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ItemManager.h"
#include "BloodCastle.h"
#include "CashShop.h"
#include "CastleSiegeSync.h"
#include "CustomJewel.h"
#include "DSProtocol.h"
#include "Duel.h"
#include "EffectManager.h"
#include "EventInventory.h"
#include "GameMain.h"
#include "Fruit.h"
#include "IllusionTemple.h"
#include "ItemBagManager.h"
#include "ItemMove.h"
#include "ItemStack.h"
#include "JewelOfHarmonyOption.h"
#include "Kalima.h"
#include "LifeStone.h"
#include "IGMU_CustomMix.h"
#include "LuckyItem.h"
#include "Map.h"
#include "Mercenary.h"
#include "Message.h"
#include "MossMerchant.h"
#include "MuunSystem.h"
#include "Notice.h"
#include "ObjectManager.h"
#include "PentagramSystem.h"
#include "PersonalShop.h"
#include "Quest.h"
#include "QuestObjective.h"
#include "ServerInfo.h"
#include "ShopManager.h"
#include "SkillManager.h"
#include "SummonScroll.h"
#include "Trade.h"
#include "Util.h"
#include "SetItemOption.h"
#include "Viewport.h"
#include "Warehouse.h"
#include "Path.h"
#include "CMixGoblinExpansion.h"
#include "IGMU_CustomItemBank.h"
#include "IGMU_DropNotice.h"
#include "IGMU_ThuMuaDoExc.h"
#include "IGMU_SetItemOption.h"
#include "IGMU_CustomTraderMix.h"
#include "Log.h"
#include "IGMU_CustomMixV2.h"
#include "IGMU_WindowsQuest.h"
#include "IGMU_NVHanhTau.h"
#include "ItemOption.h"
#include "UserPanel.h"

CItemManager gItemManager;

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CItemManager::CItemManager() // OK
{
	this->m_ItemInfo.clear();
}

CItemManager::~CItemManager() // OK
{
}

void CItemManager::Load(char* filename) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(filename);

	this->m_ItemInfo.clear();

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("Error loading file: %s\nDescription: %s\nOffset: %lld", filename, res.description(), res.offset);
		return;
	}

	char* NameClass[] = NAME_CLASS_ARRAY;

	pugi::xml_node root = file.child("ItemList");

	for (pugi::xml_node child = root.child("Section"); child; child = child.next_sibling())
	{
		int Section = child.attribute("Index").as_int();

		for (pugi::xml_node Item = child.child("Item"); Item; Item = Item.next_sibling())
		{
			ITEM_INFO Item_info;

			memset(&Item_info, 0, sizeof(Item_info));

			Item_info.Index = SafeGetItem(GET_ITEM(Section, Item.attribute("Index").as_int()));

			Item_info.Name = Item.attribute("Name").as_string();

			Item_info.Kind1 = Item.attribute("Kind1").as_int();

			Item_info.Kind2 = Item.attribute("Kind2").as_int();

			Item_info.Kind3 = Item.attribute("Kind3").as_int();

			Item_info.Slot = Item.attribute("Slot").as_int();

			Item_info.Width = Item.attribute("Width").as_int();

			Item_info.Height = Item.attribute("Height").as_int();

			Item_info.DropItem = Item.attribute("Drop").as_int();

			Item_info.Level = Item.attribute("DropLevel").as_int();

			Item_info.m_wSkillIndex = Item.attribute("SkillIndex").as_int();

			Item_info.Value = Item.attribute("Value").as_int();

			Item_info.BuyMoney = Item.attribute("iZen").as_int();

			if (Section != 14)
			{
				Item_info.TwoHand = Item.attribute("TwoHand").as_int();

				Item_info.DamageMin = Item.attribute("DamageMin").as_int();

				Item_info.DamageMax = Item.attribute("DamageMax").as_int();

				Item_info.Defense = Item.attribute("Defense").as_int();

				Item_info.MagicDefense = Item.attribute("MagicDefense").as_int();

				Item_info.DefenseSuccessRate = Item.attribute("SuccessfulBlocking").as_int();

				Item_info.AttackSpeed = Item.attribute("WeaponSpeed").as_int();

				Item_info.WalkSpeed = Item.attribute("WalkSpeed").as_int();

				if (Item_info.Kind2 == ItemKind2::STAFF
					|| Item_info.Kind2 == ItemKind2::STICK
					|| Item_info.Kind2 == ItemKind2::BOOK
					|| Item_info.Kind2 == ItemKind2::RUNIC_MACE
					|| Item_info.Kind2 == ItemKind2::MAGIC_GUN
					|| Item_info.Kind2 == ItemKind2::MAGIC_STICK
					|| Item_info.Kind2 == ItemKind2::MAGIC_ORB
					)
				{
					Item_info.Durability = Item.attribute("MagicDurability").as_int();
					Item_info.MagicDurability = Item_info.Durability;
					//LogAdd(LOG_BLUE, "[ITEM LOAD] Index %d, MagicDurability %d, Durability %d", Item_info.Index, Item_info.MagicDurability, Item_info.Durability);
				}
				else
				{
					Item_info.Durability = Item.attribute("Durability").as_int();
					Item_info.MagicDurability = 0;
				}

				Item_info.MagicDamageRate = Item.attribute("Magicpower").as_int();

				if (Section == 13)
				{
					Item_info.Resistance[0] = Item.attribute("IceRes").as_int();
					Item_info.Resistance[1] = Item.attribute("PoisonRes").as_int();
					Item_info.Resistance[2] = Item.attribute("LightRes").as_int();
					Item_info.Resistance[3] = Item.attribute("FireRes").as_int();
					Item_info.Resistance[4] = Item.attribute("EarthRes").as_int();
					Item_info.Resistance[5] = Item.attribute("WindRes").as_int();
					Item_info.Resistance[6] = Item.attribute("WaterRes").as_int();
				}

				Item_info.RequireLevel = Item.attribute("ReqLevel").as_int();

				if (Section != 13)
				{
					Item_info.RequireStrength = Item.attribute("ReqStrength").as_int();
					Item_info.RequireDexterity = Item.attribute("ReqDexterity").as_int();
					Item_info.RequireEnergy = Item.attribute("ReqEnergy").as_int();
					Item_info.RequireVitality = Item.attribute("ReqVitality").as_int();
					Item_info.RequireLeadership = Item.attribute("ReqCharisma").as_int();
				}

				for (int i = 0; i < MAX_CLASS; i++)
				{
					Item_info.RequireClass[i] = Item.attribute(NameClass[i]).as_int();
				}
			}
			else
			{
				Item_info.Durability = 1;
			}

			if (Item_info.Kind1 == ItemKind1::SKILL)
			{
				Item_info.SkillIndex = Item.attribute("SkillIndex").as_int();
			}

			if (Item_info.Kind1 == ItemKind1::GUARDIAN_MOUNT)
			{
				Item_info.Durability = 0xff;
			}

			/*Item_info.Trade = Item.attribute("Trade").as_int();

			Item_info.StorePersonal = Item.attribute("StorePersonal").as_int();

			Item_info.WhareHouse = Item.attribute("WhareHouse").as_int();

			Item_info.SellNpc = Item.attribute("SellNpc").as_int();

			Item_info.Expensive = Item.attribute("Expensive").as_int();

			Item_info.Repair = Item.attribute("Repair").as_int();

			Item_info.Overlap = Item.attribute("Overlap").as_int();

			Item_info.PcFlag = Item.attribute("PcFlag").as_int();

			Item_info.MuunFlag = Item.attribute("MuunFlag").as_int();

			Item_info.Dropinventory = Item.attribute("DropInventory").as_int();*/

			Item_info.PowerATTK = Item.attribute("ATTK").as_int();

			//strncpy(Item_info.Path, Item.attribute("Path").as_string(), sizeof(Item_info.Path) - 1);

			strncpy(Item_info.Model, Item.attribute("Model").as_string(), sizeof(Item_info.Model) - 1);

			this->m_ItemInfo.insert(type_map_item::value_type(Item_info.Index, Item_info));
		}
	}

	//this->ExportTXT(gPath.GetFullPath("Item\\Item.txt"));
}

#ifndef GAMESERVER_EDITH_EXPORT
void CItemManager::ExportTXT(char* filename)
{
	FILE* fp = fopen(filename, "wb");

	if (fp)
	{
		char* NameClass[] = NAME_CLASS_ARRAY2;

		for (size_t i = 0; i < MAX_ITEM_SECTION; i++)
		{
			std::string strText = "";

			writeFile(fp, (DWORD)i, 0, true);


			writeFile(fp, "Index", strlen("Index") + 3, false);
			writeFile(fp, "Kind1", strlen("Kind1") + 3, false);
			writeFile(fp, "Kind2", strlen("Kind2") + 3, false);
			writeFile(fp, "Kind3", strlen("Kind3") + 3, false);
			writeFile(fp, "Slot", strlen("Slot") + 3, false);
			writeFile(fp, "Width", strlen("Width") + 3, false);
			writeFile(fp, "Height", strlen("Height") + 3, false);
			writeFile(fp, "DropItem", strlen("DropItem") + 2, false);
			writeFile(fp, "SkillIndex", strlen("SkillIndex") + 2, false);

			writeFile(fp, "Name", 60, false);

			if (i >= 0 && i < 12)
			{
				if (i >= 0 && i < 6)
				{
					writeFile(fp, "TwoHand", strlen("TwoHand") + 3, false);
					writeFile(fp, "Level", strlen("Level") + 3, false);
					writeFile(fp, "PowerATTK", strlen("PowerATTK") + 2, false);
					writeFile(fp, "DamageMin", strlen("DamageMin") + 2, false);
					writeFile(fp, "DamageMax", strlen("DamageMax") + 2, false);
					writeFile(fp, "WeaponSpeed", strlen("WeaponSpeed") + 2, false);
					writeFile(fp, "Durability", strlen("Durability") + 2, false);
					writeFile(fp, "MagicDurability", strlen("MagicDurability") + 2, false);
					writeFile(fp, "Magicpower", strlen("Magicpower") + 2, false);
				}
				else
				{
					writeFile(fp, "Level", strlen("Level") + 3, false);
					writeFile(fp, "PowerATTK", strlen("PowerATTK") + 2, false);
					writeFile(fp, "Defense", strlen("Defense") + 3, false);

					if (i == 6)
						writeFile(fp, "SuccessfulBlocking", strlen("SuccessfulBlocking") + 2, false);
					else if (i >= 7 && i <= 9)
						writeFile(fp, "MagicDefense", strlen("MagicDefense") + 2, false);
					else if (i == 10)
						writeFile(fp, "AttackSpeed", strlen("AttackSpeed") + 2, false);
					else if (i == 11)
						writeFile(fp, "WalkSpeed", strlen("WalkSpeed") + 2, false);

					writeFile(fp, "Durability", strlen("Durability") + 2, false);
				}
				writeFile(fp, "ReqLevel", strlen("ReqLevel") + 2, false);
				writeFile(fp, "ReqStrength", strlen("ReqStrength") + 2, false);
				writeFile(fp, "ReqDexterity", strlen("ReqDexterity") + 2, false);
				writeFile(fp, "ReqEnergy", strlen("ReqEnergy") + 2, false);
				writeFile(fp, "ReqVitality", strlen("ReqVitality") + 2, false);
				writeFile(fp, "ReqCharisma", strlen("ReqCharisma") + 2, false);
			}

			if (i != 14)
			{
				for (int i = 0; i < MAX_CLASS; i++)
				{
					writeFile(fp, NameClass[i], strlen(NameClass[i]) + 2, false);
				}
			}


			writeFile(fp, "\n", 0, false);

			for (size_t j = 0; j < MAX_ITEM_TYPE; j++)
			{
				ITEM_INFO item_info;

				if (!this->GetInfo(GET_ITEM(i, j), &item_info))
				{
					continue;
				}
				writeFile(fp, j, strlen("Index") + 3, false);
				writeFile(fp, item_info.Kind1, strlen("Kind1") + 3, false);
				writeFile(fp, item_info.Kind2, strlen("Kind2") + 3, false);
				writeFile(fp, item_info.Kind3, strlen("Kind3") + 3, false);
				writeFile(fp, item_info.Slot, strlen("Slot") + 3, false);
				writeFile(fp, item_info.Width, strlen("Width") + 3, false);
				writeFile(fp, item_info.Height, strlen("Height") + 3, false);
				writeFile(fp, item_info.DropItem, strlen("DropItem") + 2, false);
				writeFile(fp, item_info.m_wSkillIndex, strlen("SkillIndex") + 2, false);

				writeFile(fp, item_info.Name.data(), 60, false, true);

				if (i >= 0 && i < 12)
				{
					if (i >= 0 && i < 6)
					{
						writeFile(fp, item_info.TwoHand, strlen("TwoHand") + 3, false);
						writeFile(fp, item_info.Level, strlen("Level") + 3, false);

						writeFile(fp, item_info.PowerATTK, strlen("PowerATTK") + 2, false);
						writeFile(fp, item_info.DamageMin, strlen("DamageMin") + 2, false);
						writeFile(fp, item_info.DamageMax, strlen("DamageMax") + 2, false);
						writeFile(fp, item_info.AttackSpeed, strlen("WeaponSpeed") + 2, false);
						writeFile(fp, item_info.Durability, strlen("Durability") + 2, false);
						writeFile(fp, item_info.MagicDurability, strlen("MagicDurability") + 2, false);
						writeFile(fp, item_info.MagicDamageRate, strlen("Magicpower") + 2, false);
					}
					else
					{
						writeFile(fp, item_info.Level, strlen("Level") + 3, false);
						writeFile(fp, item_info.PowerATTK, strlen("PowerATTK") + 2, false);
						writeFile(fp, item_info.Defense, strlen("Defense") + 3, false);

						if (i == 6)
							writeFile(fp, item_info.DefenseSuccessRate, strlen("SuccessfulBlocking") + 2, false);
						else if (i >= 7 && i <= 9)
							writeFile(fp, item_info.MagicDefense, strlen("MagicDefense") + 2, false);
						else if (i == 10)
							writeFile(fp, item_info.AttackSpeed, strlen("AttackSpeed") + 2, false);
						else if (i == 11)
							writeFile(fp, item_info.WalkSpeed, strlen("WalkSpeed") + 2, false);

						writeFile(fp, item_info.Durability, strlen("Durability") + 2, false);
					}
					writeFile(fp, item_info.RequireLevel, strlen("ReqLevel") + 2, false);
					writeFile(fp, item_info.RequireStrength, strlen("ReqStrength") + 2, false);
					writeFile(fp, item_info.RequireDexterity, strlen("ReqDexterity") + 2, false);
					writeFile(fp, item_info.RequireEnergy, strlen("ReqEnergy") + 2, false);
					writeFile(fp, item_info.RequireVitality, strlen("ReqVitality") + 2, false);
					writeFile(fp, item_info.RequireLeadership, strlen("ReqCharisma") + 2, false);
				}
				else if (i == 12)
				{
					writeFile(fp, item_info.Level, strlen("Level") + 3, false);
					writeFile(fp, item_info.PowerATTK, strlen("PowerATTK") + 2, false);
					writeFile(fp, item_info.Defense, strlen("Defense") + 3, false);
					writeFile(fp, item_info.Durability, strlen("Durability") + 2, false);
					writeFile(fp, item_info.DamageMin, strlen("DamageMin") + 2, false);
					writeFile(fp, item_info.DamageMax, strlen("DamageMax") + 2, false);
					writeFile(fp, item_info.RequireLevel, strlen("ReqLevel") + 2, false);
					writeFile(fp, item_info.RequireStrength, strlen("ReqStrength") + 2, false);
					writeFile(fp, item_info.RequireDexterity, strlen("ReqDexterity") + 2, false);
					writeFile(fp, item_info.RequireEnergy, strlen("ReqEnergy") + 2, false);
					writeFile(fp, item_info.RequireVitality, strlen("ReqVitality") + 2, false);
					writeFile(fp, item_info.RequireLeadership, strlen("ReqCharisma") + 2, false);
				}

				if (i != 14)
				{
					for (int i = 0; i < MAX_CLASS; i++)
					{
						writeFile(fp, item_info.RequireClass[i], strlen(NameClass[i]) + 2, false);
					}
				}



				writeFile(fp, "\n", 0, false);
			}
			writeFile(fp, "end\n", 0, true);
		}
		fclose(fp);
	}
}
#endif //GAMESERVER_EDITH_EXPORT

void CItemManager::ExportBMD(char* filename)
{
	std::vector<Script_Item> ItemMemory;

	for (type_map_item::iterator it = m_ItemInfo.begin(); it != m_ItemInfo.end(); ++it)
	{
		Script_Item info;
		ITEM_INFO* ItemInfo = &it->second;

		memset(&info, 0, sizeof(info));

		info.Type = ItemInfo->Index;

		info.Index = (int)(ItemInfo->Index / 512);

		info.SubIndex = (int)(ItemInfo->Index % 512);

		info.Kind1 = ItemInfo->Kind1;

		info.Kind2 = ItemInfo->Kind2;

		info.Kind3 = ItemInfo->Kind3;

		info.m_byItemSlot = ItemInfo->Slot;

		info.Width = ItemInfo->Width;

		info.Height = ItemInfo->Height;

		info.Level = ItemInfo->Level;

		info.Value = ItemInfo->Value;

		info.iZen = ItemInfo->BuyMoney;

		info.m_wSkillIndex = ItemInfo->m_wSkillIndex;

		if (info.Index != 14)
		{
			info.TwoHand = ItemInfo->TwoHand;

			info.DamageMin = ItemInfo->DamageMin;

			info.DamageMax = ItemInfo->DamageMax;

			info.Defense = ItemInfo->Defense;

			info.MagicDefense = ItemInfo->MagicDefense;

			info.SuccessfulBlocking = ItemInfo->DefenseSuccessRate;

			info.WeaponSpeed = ItemInfo->AttackSpeed;

			info.WalkSpeed = ItemInfo->WalkSpeed;

			info.Durability = ItemInfo->Durability;

			info.MagicDurability = ItemInfo->MagicDurability;

			info.MagicPower = ItemInfo->MagicDamageRate;

			info.RequireLevel = ItemInfo->RequireLevel;

			if (info.Index != 13)
			{
				info.RequireStrength = ItemInfo->RequireStrength;

				info.RequireDexterity = ItemInfo->RequireDexterity;

				info.RequireEnergy = ItemInfo->RequireEnergy;

				info.RequireVitality = ItemInfo->RequireVitality;

				info.RequireCharisma = ItemInfo->RequireLeadership;
			}

			int ItemOption = gSetItemType.GetSetItemStatType(ItemInfo->Index);

			switch (ItemOption)
			{
			case SET_ITEM_OPTION_ADD_STRENGTH:
				info.AttType = 1;
				break;
			case SET_ITEM_OPTION_ADD_DEXTERITY:
				info.AttType = 2;
				break;
			case SET_ITEM_OPTION_ADD_VITALITY:
				info.AttType = 4;
				break;
			case SET_ITEM_OPTION_ADD_ENERGY:
				info.AttType = 3;
				break;
			case SET_ITEM_OPTION_ADD_LEADERSHIP:
				info.AttType = 5;
				break;
			case SET_ITEM_OPTION_ADD_ALL_STATS:
				info.AttType = 6;
				break;
			default:
				info.AttType = 0;
				break;
			}
		}

		for (int i = 0; i < MAX_RESISTANCE_TYPE; i++)
		{
			info.Resistance[i] = ItemInfo->Resistance[i];
		}

		for (int i = 0; i < MAX_CLASS; i++)
		{
			info.RequireClass[i] = ItemInfo->RequireClass[i];
		}

		//info.Trade = ItemInfo->Trade;
		//
		//info.StorePersonal = ItemInfo->StorePersonal;
		//
		//info.WhareHouse = ItemInfo->WhareHouse;
		//
		//info.SellNpc = ItemInfo->SellNpc;
		//
		//info.Expensive = ItemInfo->Expensive;
		//
		//info.Repair = ItemInfo->Repair;
		//
		//info.Overlap = ItemInfo->Overlap;

		//info.PcFlag = ItemInfo->PcFlag;

		//info.MuunFlag = ItemInfo->MuunFlag;

		//info.Dropinventory = ItemInfo->Dropinventory;

		info.PowerATTK = ItemInfo->PowerATTK;

		strcpy_s(info.Name, ItemInfo->Name.data());

		//strcpy_s(info.Path, ItemInfo->Path);

		//strcpy_s(info.Model, ItemInfo->Model);

		ItemMemory.push_back(info);
	}

	PackFileEncrypt(filename, (BYTE*)ItemMemory.data(), ItemMemory.size(), sizeof(Script_Item), 0xE2F1);
}

void CItemManager::ExportModel(char* filename)
{
	FILE* fp = fopen(filename, "wb");
	if (fp)
	{
		std::vector<Script_Item> ItemMemory;

		char temp[128]; // Buffer temporal para cada campo
		char buffer[512]; // Tamaño suficiente para una línea completa

		for (type_map_item::iterator it = m_ItemInfo.begin(); it != m_ItemInfo.end(); ++it)
		{
			ITEM_INFO* item_info = &it->second;

			__int64 index = item_info->Index;
			__int64 nType = (index >> 9);
			__int64 nIndex = (index % 512);
			__int64 Kind1 = item_info->Kind1;
			__int64 Kind2 = item_info->Kind2;
			__int64 Kind3 = item_info->Kind3;

			buffer[0] = '\0';

			// Formatear y concatenar cada campo al buffer
			sprintf(temp, "%-5lld ", index);
			strcat(buffer, temp);

			sprintf(temp, "%-5lld ", nType);
			strcat(buffer, temp);

			sprintf(temp, "%-5lld ", nIndex);
			strcat(buffer, temp);

			sprintf(temp, "Kind1: %-5lld ", Kind1);
			strcat(buffer, temp);

			sprintf(temp, "Kind2: %-5lld ", Kind2);
			strcat(buffer, temp);

			sprintf(temp, "Kind3: %-5lld ", Kind3);
			strcat(buffer, temp);

			// Agregar el modelo con comillas
			strcat(buffer, "\"");
			strcat(buffer, item_info->Model);
			strcat(buffer, "\"\n");

			// Escribir el buffer al archivo
			fwrite(buffer, 1, strlen(buffer), fp);
		}
		fclose(fp);
	}
}


void CItemManager::ScanDuplicateSerials()
{
	// ===== Thống kê & đo thời gian =====
	DWORD tStart = GetTickCount();
	int playersScanned = 0;
	int invSlotsChecked = 0, whSlotsChecked = 0;
	int invItemsFound = 0, whItemsFound = 0;
	int serialNonZeroCount = 0;
	int actionsDelete = 0;
	int actionsKick = 0;

	// Node mô tả vị trí item
	struct DUPE_NODE
	{
		int accountIndex; // gObj index
		int container;    // 0=Inventory, 1=Warehouse
		int slot;         // slot index trong container
	};

	// Map: serial -> vector<node>
	std::map<DWORD, std::vector<DUPE_NODE> > serialMap;

	// 1) Thu thập từ tất cả tài khoản online (Inventory + Warehouse)
	for (int i = 0; i < MAX_OBJECT; ++i)
	{
		if (!gObjIsConnected(i)) continue;

		LPOBJ lpObj = &gObj[i];
		if (lpObj->Type != OBJECT_USER) continue;

		playersScanned++;

		// --- Inventory ---
		for (int slot = 0; slot < INVENTORY_SIZE; ++slot)
		{
			invSlotsChecked++;

			if (lpObj->Inventory[slot].IsItem() == 0) continue;
			invItemsFound++;

			DWORD seri = lpObj->Inventory[slot].m_Serial;
			if (seri == 0) continue; // chỉ check serial != 0
			serialNonZeroCount++;

			DUPE_NODE n;
			n.accountIndex = i;
			n.container = 0; // Inventory
			n.slot = slot;
			serialMap[seri].push_back(n);
		}

		// --- Warehouse ---
		for (int slot = 0; slot < WAREHOUSE_SIZE; ++slot)
		{
			whSlotsChecked++;

			if (lpObj->Warehouse[slot].IsItem() == 0) continue;
			whItemsFound++;

			DWORD seri = lpObj->Warehouse[slot].m_Serial;
			if (seri == 0) continue;
			serialNonZeroCount++;

			DUPE_NODE n;
			n.accountIndex = i;
			n.container = 1; // Warehouse
			n.slot = slot;
			serialMap[seri].push_back(n);
		}
	}

	// 2) Duyệt map -> tìm duplicate
	int duplicateSerialKeys = 0;     // số serial có >1 bản
	int duplicateEntriesTotal = 0;   // tổng số entry thuộc các serial bị trùng
	int crossAccountSerials = 0;     // số serial xuất hiện ở >=2 account khác nhau

	for (std::map<DWORD, std::vector<DUPE_NODE> >::iterator it = serialMap.begin(); it != serialMap.end(); ++it)
	{
		DWORD seri = it->first;
		std::vector<DUPE_NODE>& v = it->second;

		if ((int)v.size() <= 1)
			continue; // không duplicate

		duplicateSerialKeys++;
		duplicateEntriesTotal += (int)v.size();

		// Kiểm tra có trùng giữa >=2 account khác nhau không
		std::map<std::string, int> accounts; // account -> count
		for (size_t k = 0; k < v.size(); ++k)
		{
			int accIdx = v[k].accountIndex;
			LPOBJ lpObj = &gObj[accIdx];
			accounts[std::string(lpObj->Account)]++;
		}
		if ((int)accounts.size() >= 2)
		{
			crossAccountSerials++;
		}

		// 3) Hành động trên TỪNG entry: log, xóa item (phân biệt container), và kick theo config
		for (size_t k = 0; k < v.size(); ++k)
		{
			int accIdx = v[k].accountIndex;
			int slotIdx = v[k].slot;
			int container = v[k].container;

			LPOBJ lpObj = &gObj[accIdx];


			// === Lấy code & decode (trước khi xóa) ===
			const int kBase = 512;
			DWORD code = 0;
			int iType = 0, iIdx = 0, iLv = 0, Exc = 0;
			if (container == 0) 
			{
				code = lpObj->Inventory[slotIdx].m_Index;
				iLv = (int)lpObj->Inventory[slotIdx].m_Level;
				Exc = (int)lpObj->Inventory[slotIdx].m_NewOption;
			}
			else 
			{
				code = lpObj->Warehouse[slotIdx].m_Index;
				iLv = (int)lpObj->Warehouse[slotIdx].m_Level;
				Exc = (int)lpObj->Warehouse[slotIdx].m_NewOption;
			}
			iType = (int)(code / kBase);
			iIdx = (int)(code % kBase);

			// Log chi tiết
			LogAdd(LOG_RED, "[DupeScan] Trung Serial %08X , Item [%s] Lv: %d Exc: %d -> Acc=%s Name=%s Idx=%d Container=%d Slot=%d",
				seri, gItemManager.GetItemName(code), iLv, Exc, lpObj->Account, lpObj->Name, accIdx, container, slotIdx);

			gLog.Output(LOG_HACK,
				"[DupeScan] [%s][%s] Serial:%08X , Item [%s] Lv: %d Exc: %d -> Container:%d Slot:%d -> Xoa & Kick (cfg)",
				lpObj->Account, lpObj->Name, seri, gItemManager.GetItemName(code), iLv, Exc, container, slotIdx);

			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(482));

			// Xóa item (tuân thủ config)
			if (gServerInfo.DeleteDupeItem == 1)
			{
				if (container == 0)
				{
					// Inventory
					gItemManager.InventoryDelItem(accIdx, slotIdx);
					gItemManager.GCItemDeleteSend(accIdx, slotIdx, 1);
				}
				else
				{
					// Warehouse
					// Tùy source của bạn, nếu có hàm delete/GC riêng cho Warehouse thì thay vào đây:
					 gItemManager.WarehouseDelItem(accIdx, slotIdx);
					// gItemManager.GCWarehouseItemDeleteSend(accIdx, slotIdx, 1);

					// Fallback an toàn: xóa trực tiếp mảng Warehouse + gửi lại list (tên hàm tùy dự án)
					lpObj->Warehouse[slotIdx].Clear(); // nếu class ITEM có Clear()
				}

				actionsDelete++;
			}

		

			// Kick (tuân thủ config)
			if (gServerInfo.DisconectDupeItem == 1)
			{
				gObjUserKill(accIdx);
				actionsKick++;
			}
		}

		// (tùy chọn) thông báo tổng cho serial này
		LogAdd(LOG_BLUE, "[DupeScan] Serial %08X duplicate count=%d (crossAccount=%d)",
			seri, (int)v.size(), ((int)accounts.size() >= 2) ? 1 : 0);
	}

	DWORD tEnd = GetTickCount();
	DWORD elapsed = (tEnd >= tStart) ? (tEnd - tStart) : 0;

	// 4) Log tổng kết
	LogAdd(LOG_BLUE,
		"[DupeScan][Summary] elapsed=%u ms | players=%d | invSlots=%d  | invItems=%d whItems=%d | serial!=0=%d | dupSerialKeys=%d dupEntries=%d crossAccountSerials=%d | del=%d kick=%d",
		(unsigned)elapsed,
		playersScanned,
		invSlotsChecked,
		invItemsFound, whItemsFound,
		serialNonZeroCount,
		duplicateSerialKeys, duplicateEntriesTotal, crossAccountSerials, actionsDelete, actionsKick);
}

#if (XTRarityExl)
void CItemManager::SafeConvertWithRarity(CItem* lpItem, int index, BYTE Option1, BYTE Option2, BYTE Option3, BYTE NewOption, BYTE SetOption,BYTE JewelOfHarmonyOption, BYTE ItemOptionEx, BYTE SocketOption[MAX_SOCKET_OPTION], BYTE SocketOptionBonus)
{
	LogAdd(LOG_BLUE, "[SafeConvertWithRarity] BẮT ĐẦU => Serial:%d | LoadRarity:%d | Rarity: [%d %d %d %d %d %d], Base: %d",
		lpItem->m_Serial, lpItem->m_LoadRarity,
		lpItem->m_RarityExl[0], lpItem->m_RarityExl[1], lpItem->m_RarityExl[2],
		lpItem->m_RarityExl[3], lpItem->m_RarityExl[4], lpItem->m_RarityExl[5], lpItem->m_BaseRarityRate);

	if (lpItem->m_LoadRarity == 0)
	{
		LogAdd(LOG_RED, "[SafeConvertWithRarity][SKIP] Chưa có LoadRarity => Serial:%d | LoadRarity:%d", lpItem->m_Serial, lpItem->m_LoadRarity);
		return;
	}

	if (lpItem->m_Serial == 0)
		LogAdd(LOG_RED, "[SafeConvertWithRarity] Serial = 0, KHÔNG nên ApplyRarity vì chưa xác định được serial.");

	// ✅ Backup Rarity trước khi Convert
	BYTE backupRarity[MAX_EXC_OPTION];
	memcpy(backupRarity, lpItem->m_RarityExl, sizeof(backupRarity));
	BYTE backupItemRarity = lpItem->m_BaseRarityRate;

	// ✅ Convert như bình thường
	lpItem->Convert(index, Option1, Option2, Option3, NewOption, SetOption,
		JewelOfHarmonyOption, ItemOptionEx, SocketOption, SocketOptionBonus);


	// ✅ Khôi phục lại Rarity sau Convert
	memcpy(lpItem->m_RarityExl, backupRarity, sizeof(backupRarity));
	lpItem->m_BaseRarityRate = backupItemRarity;

	// ✅ Scale lại giá trị Bonus tương ứng RarityExl (ApplyRarity dùng lại m_RarityExl đã gán)
	lpItem->ApplyRarity();
}
#endif

bool CItemManager::GetInfo(int index, ITEM_INFO* lpInfo) // OK
{
	std::map<int, ITEM_INFO>::iterator it = this->m_ItemInfo.find(index);

	if (it == this->m_ItemInfo.end())
	{
		return 0;
	}
	else
	{
		(*lpInfo) = it->second;
		return 1;
	}
}

int CItemManager::GetItemSkill(int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return -1;
	}
	else
	{
		return ItemInfo.m_wSkillIndex;
	}

}

int CItemManager::CheckItemSkill(int index)
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0 || ItemInfo.m_wSkillIndex == 0)
	{
		return 0;
	}
	else
	{
		return 1;
	}
}

const char* CItemManager::GetItemName(int index) // OK
{
	std::map<int, ITEM_INFO>::iterator it = this->m_ItemInfo.find(index);

	if (it == this->m_ItemInfo.end())
	{
		return "No Name";
	}
	else
	{
		return it->second.Name.data();
	}
}

int CItemManager::GetItemTwoHand(int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return -1;
	}
	else
	{
		return ItemInfo.TwoHand;
	}
}

int CItemManager::AdquireSkill(int Itemindex)
{
	int acquire_skill = -1;

	ITEM_INFO ItemInfo;

	if (this->GetInfo(Itemindex, &ItemInfo) != 0)
	{
		if (ItemInfo.Kind1 == ItemKind1::SKILL && ItemInfo.SkillIndex > 0)
		{
			acquire_skill = ItemInfo.SkillIndex;
		}
	}


	return acquire_skill;
}

bool CItemManager::IsInventoryItem(int Itemindex)
{
	bool success = false;

	ITEM_INFO ItemInfo;

	if (this->GetInfo(Itemindex, &ItemInfo) != 0)
	{
		if (ItemInfo.Kind2 == ItemKind2::INVENTORY_ITEM
			|| ItemInfo.Kind2 == ItemKind2::BUFF_ITEM
			|| ItemInfo.Kind2 == ItemKind2::GUARDIAN_MOUNT
			)
		{
			success = true;
		}
	}

	return success;
}

int CItemManager::GetItemDurability(int index, int level, int NewOption, int SetOption) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return 0;
	}

	if (index == GET_ITEM(12, 144) || index == GET_ITEM(12, 146) || gPentagramSystem.IsPentagramItem(index) != 0) // Mithril Fragment,Elixir Fragment
	{
		return ItemInfo.Durability;
	}

	if (index == GET_ITEM(14, 21) || index == GET_ITEM(14, 29) || index == GET_ITEM(14, 100) || index == GET_ITEM(14, 215)) // Rena,Symbol of Kundun,Lucky Coin,Card Piece
	{
		return 1;
	}

	int MaxStack = gItemStack.GetItemMaxStack(index, level);

	if ((index >= GET_ITEM(14, 0) && index <= GET_ITEM(14, 6))
		|| (index >= GET_ITEM(14, 35) && index <= GET_ITEM(14, 40))
		|| index == GET_ITEM(14, 70) || index == GET_ITEM(14, 71) || index == GET_ITEM(14, 133))
	{
		if (MaxStack > 0)
			return MaxStack;
		else
			return 1;
	}

	if (MaxStack > 0)
	{
		if (index == GET_ITEM(4, 7) || index == GET_ITEM(4, 15))
			return MaxStack;
		else
			return 1;
	}

	if (index == GET_ITEM(13, 18) || index == GET_ITEM(13, 29) || index == GET_ITEM(13, 51) || index == GET_ITEM(14, 19) || index == GET_ITEM(14, 102) || index == GET_ITEM(14, 109) || index == GET_ITEM(14, 110)) // Invisibility Cloak,Armor of Guardsman,Scroll of Blood,Devil's Invitation,Gaion's Order,Complete Secromicon,Sign of Dimensions
	{
		return 1;
	}

	int dur = 0;

	if (level >= 5)
	{
		if (level == 10)
		{
			dur = ItemInfo.Durability + ((level * 2) - 3);
		}
		else if (level == 11)
		{
			dur = ItemInfo.Durability + ((level * 2) - 1);
		}
		else if (level == 12)
		{
			dur = ItemInfo.Durability + ((level * 2) + 2);
		}
		else if (level == 13)
		{
			dur = ItemInfo.Durability + ((level * 2) + 6);
		}
		else if (level == 14)
		{
			dur = ItemInfo.Durability + ((level * 2) + 11);
		}
		else if (level == 15)
		{
			dur = ItemInfo.Durability + ((level * 2) + 17);
		}
		else
		{
			dur = ItemInfo.Durability + ((level * 2) - 4);
		}
	}
	else
	{
		dur = ItemInfo.Durability + level;
	}

	if (index != GET_ITEM(0, 19) && index != GET_ITEM(2, 13) && index != GET_ITEM(4, 18) && index != GET_ITEM(5, 10) && index != GET_ITEM(5, 36) && ItemInfo.Slot != 7) // Sword of Archangel,Scepter of Archangel,Crossbow of Archangel,Staff of Archangel,Stick of Archangel
	{
		if (SetOption != 0)
		{
			dur += 20;
		}
		else if (NewOption != 0)
		{
			dur += 15;
		}
	}

	return ((dur > 255) ? 255 : dur);
}

int CItemManager::GetItemRepairMoney(CItem* lpItem, int type) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (lpItem->m_Durability == lpItem->m_BaseDurability)
	{
		return 0;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(lpItem->m_Index, &ItemInfo) == 0)
	{
		return 0;
	}

	if (ItemInfo.Durability == 0)
	{
		return 0;
	}

	int RepairMoney = 0;

	if (lpItem->m_Index == GET_ITEM(13, 4) || lpItem->m_Index == GET_ITEM(13, 5)
#ifdef PET_SYSTEM_GAIN_EXP
		|| (lpItem->Kind3 == ItemKind3::PET_GAIN_EXPERIENCE)
#endif // PET_SYSTEM_GAIN_EXP
		) // Dark Horse,Dark Reaven
	{
		RepairMoney = lpItem->m_BuyMoney / 1;
	}
	else
	{
		RepairMoney = lpItem->m_BuyMoney / 3;
	}

	RepairMoney = ((RepairMoney > MAX_MONEY) ? MAX_MONEY : RepairMoney);

	RepairMoney = ((RepairMoney >= 100) ? ((RepairMoney / 10) * 10) : RepairMoney);

	RepairMoney = ((RepairMoney >= 1000) ? ((RepairMoney / 100) * 100) : RepairMoney);

	float sq1 = sqrt((float)RepairMoney);
	float sq2 = sqrt(sq1);

	float value = (float)((((3.0 * sq1) * sq2) * (1 - (lpItem->m_Durability / lpItem->m_BaseDurability))) + 1);

	if (lpItem->m_Durability <= 0)
	{
		if (lpItem->m_Index == GET_ITEM(13, 4) || lpItem->m_Index == GET_ITEM(13, 5)
#ifdef PET_SYSTEM_GAIN_EXP
			|| (lpItem->Kind3 == ItemKind3::PET_GAIN_EXPERIENCE)
#endif // PET_SYSTEM_GAIN_EXP
			) // Dark Horse,Dark Reaven
		{
			value *= (float)2.0f;
		}
		else
		{
			value *= (float)1.4f;
		}
	}

	int money = (int)((type == 1) ? (value * 2.5f) : value);

	money = ((money >= 100) ? ((money / 10) * 10) : money);

	money = ((money >= 1000) ? ((money / 100) * 100) : money);

	return money;
}

int CItemManager::GetInventoryItemSlot(LPOBJ lpObj, int index, int level) // OK
{
	int MaxValue = this->GetInventoryMaxValue(lpObj);

	for (int n = 0; n < MaxValue; n++)
	{
		if (lpObj->Inventory[n].IsItem() != 0)
		{
			if (lpObj->Inventory[n].m_Index == index && (level == -1 || lpObj->Inventory[n].m_Level == level))
			{
				return n;
			}
		}
	}

	return -1;
}

int CItemManager::GetInventoryItemCount(LPOBJ lpObj, int index, int level) // OK
{
	int count = 0;

	int MaxValue = this->GetInventoryMaxValue(lpObj);

	for (int n = 0; n < MaxValue; n++)
	{
		CItem* lpItem = &lpObj->Inventory[n];

		if (lpItem->IsItem() != 0)
		{
			if (lpItem->m_Index == index && (level == -1 || lpItem->m_Level == level))
			{
				if (gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level) == 0)
				{
					count++;
				}
				else
				{
					count += (int)lpItem->m_Durability;
				}
			}
		}
	}

	return count;
}

int CItemManager::GetInventoryEmptySlotCount(LPOBJ lpObj) // OK
{
	int count = 0;

	int MaxValue = this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE;

	for (int n = 0; n < MaxValue; n++)
	{
		if (lpObj->InventoryMap[n] == 0xFF)
		{
			count++;
		}
	}

	return count;
}

int CItemManager::GetInventoryMaxValue(LPOBJ lpObj) // OK
{
	int MaxValue = INVENTORY_MAIN_SIZE;

	switch (lpObj->ExtInventory)
	{
	case 0:
		MaxValue = INVENTORY_MAIN_SIZE;
		break;
	case 1:
		MaxValue = INVENTORY_EXT1_SIZE;
		break;
	case 2:
		MaxValue = INVENTORY_EXT2_SIZE;
		break;
	case 3:
		MaxValue = INVENTORY_EXT3_SIZE;
		break;
	case 4:
		MaxValue = INVENTORY_EXT4_SIZE;
		break;
	default:
		MaxValue = INVENTORY_EXT4_SIZE;
		break;
	}

	return MaxValue;
}

bool CItemManager::CheckItemRequireLevel(LPOBJ lpObj, CItem* lpItem) // OK
{
	if (lpObj->GetLevel() >= lpItem->m_RequireLevel)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireStrength(LPOBJ lpObj, CItem* lpItem) // OK
{
	if ((lpObj->Strength + lpObj->AddStrength) >= (lpItem->m_RequireStrength - lpItem->m_SubRequireStr))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireDexterity(LPOBJ lpObj, CItem* lpItem) // OK
{
	if ((lpObj->Dexterity + lpObj->AddDexterity) >= (lpItem->m_RequireDexterity - lpItem->m_SubRequireDex))
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireVitality(LPOBJ lpObj, CItem* lpItem) // OK
{
	if ((lpObj->Vitality + lpObj->AddVitality) >= lpItem->m_RequireVitality)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireEnergy(LPOBJ lpObj, CItem* lpItem) // OK
{
	if ((lpObj->Energy + lpObj->AddEnergy) >= lpItem->m_RequireEnergy)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireLeadership(LPOBJ lpObj, CItem* lpItem) // OK
{
	if ((lpObj->Leadership + lpObj->AddLeadership) >= lpItem->m_RequireLeadership)
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemRequireClass(LPOBJ lpObj, int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return 0;
	}

	if (CHECK_RANGE(lpObj->Class, MAX_CLASS) == 0)
	{
		return 0;
	}

	if (ItemInfo.RequireClass[lpObj->Class] == 0)
	{
		return 0;
	}

	if ((lpObj->ChangeUp + 1) >= ItemInfo.RequireClass[lpObj->Class])
	{
		return 1;
	}
	else
	{
		return 0;
	}
}

bool CItemManager::CheckItemMoveToInventory(LPOBJ lpObj, CItem* lpItem, int slot) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (INVENTORY_WEAR_RANGE(slot) == 0)
	{
		return 1;
	}

	if (this->CheckItemRequireLevel(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireLevel");
		return false;
	}

	if (this->CheckItemRequireStrength(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireStrength");
		return false;
	}

	if (this->CheckItemRequireDexterity(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireDexterity");
		return false;
	}

	if (this->CheckItemRequireVitality(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireVitality");
		return false;
	}

	if (this->CheckItemRequireEnergy(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireEnergy");
		return false;
	}

	if (this->CheckItemRequireLeadership(lpObj, lpItem) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireLeadership");
		return false;
	}

	if (this->CheckItemRequireClass(lpObj, lpItem->m_Index) == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "CheckItemRequireClass");
		return false;
	}

	if (lpItem->m_Slot != slot && slot != 0 && slot != 1 && slot != 10 && slot != 11)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "diferent slot ring o sword");
		return false;
	}

	if (lpItem->m_Slot != slot && ((slot == 0 || slot == 1) && lpItem->m_Slot != 0 && lpItem->m_Slot != 1))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "diferent slot sword");
		return false;
	}

	if (lpItem->m_Slot != slot && ((slot == 10 || slot == 11) && lpItem->m_Slot != 10 && lpItem->m_Slot != 11))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "diferent slot ring");
		return false;
	}

	if (slot == 1 && lpObj->Inventory[0].IsItem())
	{
		CItem* pLeft = &lpObj->Inventory[0];

		if (pLeft->m_TwoHand != 0 || pLeft->Kind2 == ItemKind2::MAGIC_SWORD)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "Đang dùng vũ khí 2 tay hoặc Magic Sword, không thể trang bị tay phải");
			return false;
		}
	}


	if (lpItem->m_TwoHand && (slot == 1 || (slot == 0 && lpObj->Inventory[1].IsItem() != 0)))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "Slot m_TwoHand");
		return false;
	}


	if (slot == 0 && lpObj->Inventory[1].IsItem() != 0)
	{
		int kind2 = lpObj->Inventory[1].Kind2;

		if (lpItem->Kind2 == ItemKind2::BOW && kind2 != ItemKind2::ARROW && kind2 != ItemKind2::QUIVER)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "ARROW | QUIVER");
			return false;
		}

		if (lpItem->Kind2 == ItemKind2::CROSSBOW && kind2 != ItemKind2::BOLT && kind2 != ItemKind2::QUIVER)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "BOLT | QUIVER");
			return false;
		}
	}

	if (lpObj->Map == MAP_ATLANS)
	{
		if (lpItem->m_Index == GET_ITEM(13, 2) || lpItem->m_Index == GET_ITEM(13, 3)) // Uniria,Dinorant
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "MAP_ATLANS");
			return false;
		}
	}

	if (CC_MAP_RANGE(lpObj->Map) != 0 || IT_MAP_RANGE(lpObj->Map) != 0)
	{
		if (lpItem->m_Index == GET_ITEM(13, 10) || (lpItem->m_Index >= GET_ITEM(13, 39) && lpItem->m_Index <= GET_ITEM(13, 42)) || lpItem->m_Index == GET_ITEM(13, 68) || lpItem->m_Index == GET_ITEM(13, 76) || lpItem->m_Index == GET_ITEM(13, 122)) // Rings
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "ring transformation en evento");
			return false;
		}
	}

	if (lpItem->m_Index == GET_ITEM(13, 10) || (lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 0) || (lpItem->m_Index >= GET_ITEM(13, 38) && lpItem->m_Index <= GET_ITEM(13, 42)) || lpItem->m_Index == GET_ITEM(13, 68) || lpItem->m_Index == GET_ITEM(13, 76) || lpItem->m_Index == GET_ITEM(13, 107) || lpItem->m_Index == GET_ITEM(13, 122)) // Rings
	{
		if (lpObj->Inventory[slot ^ 1].IsItem() != 0 && lpObj->Inventory[slot ^ 1].m_Index == lpItem->m_Index)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "ring transformation");
			return false;
		}
	}

	return true;
}

bool CItemManager::CheckItemMoveToTrade(LPOBJ lpObj, CItem* lpItem, BYTE TargetFlag) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (gServerInfo.m_TradeItemBlockLucky != 0 && lpItem->IsLuckyItem() != 0)
	{
		return 0;
	}

	if (lpItem->m_IsPeriodicItem != 0)
	{
		return 0;
	}

	if (lpItem->IsPentagramItem() != 0)
	{
		if (gPentagramSystem.CheckPentagramSocket(lpObj, lpItem) != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(499));
			return 0;
		}
	}

	if (gItemMove.CheckItemMoveAllowTrade(lpItem->m_Index) == 0)
	{
		return 0;
	}

	if (this->CheckItemMoveToBlock(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (gServerInfo.ItemLockTrade && lpItem->IsLock() == TRUE)
	{
		if (TargetFlag > 0)gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}
	//itemLock
	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}

	if (lpObj->TradeDuel != 0)
	{
		return 0;
	}

	return 1;
}

bool CItemManager::CheckItemMoveToVault(LPOBJ lpObj, CItem* lpItem, BYTE TargetFlag) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (gServerInfo.m_TradeItemBlockLucky != 0 && lpItem->IsLuckyItem() != 0)
	{
		return 0;
	}

	if (lpItem->m_IsPeriodicItem != 0)
	{
		return 0;
	}

	if (lpItem->IsPentagramItem() != 0) {
		if (gPentagramSystem.CheckPentagramSocket(lpObj, lpItem) != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(499));
			return 0;
		}
	}

	if (gItemMove.CheckItemMoveAllowVault(lpItem->m_Index) == 0)
	{
		return 0;
	}

	//itemLock
	if (lpObj->Lock > 0 && lpObj->LoadGuildWarehouse == 1)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}

	return 1;
}

bool CItemManager::CheckItemMoveToChaos(LPOBJ lpObj, CItem* lpItem, BYTE TargetFlag) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	//if (lpObj->Transaction == 1)
	//{
	//	// Optional: log lại để bắt cheat
	//	LogAdd(LOG_RED, "[ANTI-DUPE] ItemMove while Transaction=1 (%s)(%s)", lpObj->Account, lpObj->Name);
	//	return 0;
	//}

#if (WINDOWSQUEST == 1)
	if (lpItem->m_IsPeriodicItem != 0 && g_ExWinQuestSystem.CheckItemIsNangCap(lpObj->Index, lpItem->m_Serial) == 0)
#else
	if (lpItem->m_IsPeriodicItem != 0)
#endif
	{
		return 0;
	}


	if (gServerInfo.ItemLockMoveChaos && lpItem->IsLock() == TRUE)
	{
		if (TargetFlag > 0)gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}

	if (TargetFlag == 16 && lpItem->IsLuckyItem() == 0)
	{
		return 0;
	}

	if (TargetFlag != 8 && TargetFlag != 16 && lpItem->IsLuckyItem() != 0)
	{
		return 0;
	}

	if (lpItem->IsPentagramItem() != 0)
	{
		if (gPentagramSystem.CheckPentagramSocket(lpObj, lpItem) != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(499));
			return 0;
		}
	}

	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}

	return 1;
}

#ifdef CHAOS_MACHINE_EXTENSION
bool CItemManager::CheckItemMoveToMixExpansion(LPOBJ lpObj, CItem* lpItem, BYTE TargetFlag)
{
	if (lpItem->IsItem() == 0)
	{
		return false;
	}

	if (lpItem->m_IsPeriodicItem != 0)
	{
		return false;
	}

	if (lpItem->IsPentagramItem() != 0)
	{
		if (gPentagramSystem.CheckPentagramSocket(lpObj, lpItem) != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(499));
			return 0;
		}
	}

	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0;
	}

	return true;
}
#endif // CHAOS_MACHINE_EXTENSION


bool CItemManager::CheckItemMoveToBlock(LPOBJ lpObj, CItem* lpItem) // OK
{
	if (gServerInfo.m_TradeItemBlock == 0 || lpObj->Authority == 32)
	{
		return 1;
	}


	if (BotThuMua.IsInTrade(lpObj->Index) == 1)
	{
		return 1;
	}

	if (gServerInfo.m_TradeItemBlockExc != 0 && lpItem->IsExcItem() != 0 && GetNewOptionCount(lpItem->m_NewOption) >= gServerInfo.m_TradeItemBlockExc)
	{
		return 0;
	}

	if (gServerInfo.m_TradeItemBlockSet != 0 && lpItem->IsSetItem() != 0)
	{
		return 0;
	}

	if (gServerInfo.m_TradeItemBlockHarmony != 0 && lpItem->IsJewelOfHarmonyItem() != 0)
	{
		return 0;
	}

	return 1;
}

bool CItemManager::CheckItemInventorySpace(LPOBJ lpObj, int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return 0;
	}

	int MaxY = (this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (lpObj->InventoryMap[((y * 8) + x)] == 0xFF)
			{
				if (this->InventoryRectCheck(lpObj->Index, x, y, ItemInfo.Width, ItemInfo.Height) != 0xFF)
				{
					return 1;
				}
			}
		}
	}

	return 0;
}

bool CItemManager::CheckItemInventorySpace(LPOBJ lpObj, int index, int count, bool copy, bool copy2)
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return false;
	}

	int MaxY = (this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE) / 8;

	BYTE InventoryMap[INVENTORY_FULL_SIZE];

	memcpy(InventoryMap, lpObj->InventoryMap, INVENTORY_FULL_SIZE);

	int totalAdd = 0;

	for (size_t i = 0; i < count; i++)
	{
		if (CheckItemInventorySpace(&InventoryMap[0], MaxY, ItemInfo.Width, ItemInfo.Height))
		{
			totalAdd++;
		}
	}

	return totalAdd == count;
}

bool CItemManager::CheckItemInventorySpace(BYTE* InventoryMap, int MaxY, int width, int height)
{
	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (InventoryMap[((y * 8) + x)] == 0xFF)
			{
				BYTE indexslot = this->InventoryRectCheck(InventoryMap, x, y, width, height);

				if (indexslot != 0xFF)
				{
					InventoryItemSet(InventoryMap, indexslot, 1, width, height);
					return true;
				}
			}
		}
	}

	return 0;
}

bool CItemManager::CheckItemInventorySpace(LPOBJ lpObj, int width, int height) // OK
{
	int MaxY = (this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (lpObj->InventoryMap[((y * 8) + x)] == 0xFF)
			{
				if (this->InventoryRectCheck(lpObj->Index, x, y, width, height) != 0xFF)
				{
					return 1;
				}
			}
		}
	}

	return 0;
}

void CItemManager::InventoryItemSet(int aIndex, int slot, BYTE type) // OK
{
	if (INVENTORY_BASE_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(gObj[aIndex].Inventory[slot].m_Index, &ItemInfo) == 0)
	{
		return;
	}

	int x = (slot - INVENTORY_WEAR_SIZE) % 8;
	int y = (slot - INVENTORY_WEAR_SIZE) / 8;

	if (INVENTORY_MAIN_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 8))
	{
		return;
	}

	if (INVENTORY_EXT1_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 12))
	{
		return;
	}

	if (INVENTORY_EXT2_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 16))
	{
		return;
	}

	if (INVENTORY_EXT3_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 20))
	{
		return;
	}

	if (INVENTORY_EXT4_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 24))
	{
		return;
	}

	if (INVENTORY_SHOP_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 28))
	{
		return;
	}

	for (int sy = 0; sy < ItemInfo.Height; sy++)
	{
		for (int sx = 0; sx < ItemInfo.Width; sx++)
		{
			gObj[aIndex].InventoryMap[(((sy + y) * 8) + (sx + x))] = type;
		}
	}
}

void CItemManager::InventoryItemSet(BYTE* InventoryMap, int slot, int width, int height, BYTE type)
{
	if (INVENTORY_BASE_RANGE(slot) == 0)
	{
		return;
	}

	int x = (slot - INVENTORY_WEAR_SIZE) % 8;
	int y = (slot - INVENTORY_WEAR_SIZE) / 8;

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			InventoryMap[(((sy + y) * 8) + (sx + x))] = type;
		}
	}
}

BYTE CItemManager::InventoryRectCheck(int aIndex, int x, int y, int width, int height) // OK
{
	int slot = ((y * 8) + x) + INVENTORY_WEAR_SIZE;

	if (INVENTORY_MAIN_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 8))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 12))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 16))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 20))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 24))
	{
		return 0xFF;
	}

	if (INVENTORY_SHOP_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 28))
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (gObj[aIndex].InventoryMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return slot;
}

BYTE CItemManager::InventoryRectCheck(BYTE* InventoryMap, int x, int y, int width, int height)
{
	int slot = ((y * 8) + x) + INVENTORY_WEAR_SIZE;

	if (INVENTORY_MAIN_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 8))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 12))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 16))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 20))
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 24))
	{
		return 0xFF;
	}

	if (INVENTORY_SHOP_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 28))
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (InventoryMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return slot;
}

#if XTRarityExl
BYTE CItemManager::InventoryInsertItem(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		gLog.Output(LOG_InsertItem, "[InsertItem-FAIL] [%s][%s] Không tìm thấy ItemInfo (Index: %d)",
			gObj[aIndex].Account, gObj[aIndex].Name, item.m_Index);
		return 0xFF;
	}

	int MaxY = (this->GetInventoryMaxValue(&gObj[aIndex]) - INVENTORY_WEAR_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].InventoryMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->InventoryRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
					gObj[aIndex].Inventory[slot] = item;

					// ✅ Nếu item trong inventory có rarity thì convert lại để tính chỉ số bonus
					CItem* pInvItem = &gObj[aIndex].Inventory[slot];

					// ✅ Bắt buộc đảm bảo Copy RarityExl lại thủ công
					this->CopyItem(pInvItem, &item);

					this->SafeConvertWithRarity(pInvItem, item.m_Index, item.m_Option1, item.m_Option2, item.m_Option3,
						item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx,
						item.m_SocketOption, item.m_SocketOptionBonus);

					// ✅ Gửi lại client để nhận RarityExl và trigger tooltip
					this->SendStatusItemRarity(&gObj[aIndex], aIndex, slot, 0);

					// ✅ Set lại vị trí đã dùng trong InventoryMap
					this->InventoryItemSet(aIndex, slot, 1);

					LogAdd(LOG_RED, "[DEBUG][InsertItem] [%s] RarityExl:Seri: %d [%d %d %d %d %d %d] -> SpecialValue: [%d %d %d %d %d %d], ItemRarity: %d",
						gItemManager.GetItemName(pInvItem->m_Index), pInvItem->m_Serial, pInvItem->m_RarityExl[0], pInvItem->m_RarityExl[1], pInvItem->m_RarityExl[2],
						pInvItem->m_RarityExl[3], pInvItem->m_RarityExl[4], pInvItem->m_RarityExl[5],
						pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 0], pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 1],
						pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 2], pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 3],
						pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 4], pInvItem->m_SpecialValue[SPECIAL_EXCELLENT1 + 5], pInvItem->m_BaseRarityRate);


					gLog.Output(LOG_InsertItem, "[InsertItem] [%s][%s] (%s | Index: %04d Slot: %d Level: %02d Serial: %08X, Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmony: %02d, OptionEx: %03d, Socket: %d %d %d %d %d, Lock %d , Rarity [%d %d %d %d %d %d], ItemRarity: %d)",
						gObj[aIndex].Account, gObj[aIndex].Name,
						this->GetItemName(item.m_Index), item.m_Index, slot, item.m_Level, item.m_Serial,
						item.m_Option1, item.m_Option2, item.m_Option3, item.m_NewOption, item.m_JewelOfHarmonyOption,
						item.m_ItemOptionEx, item.m_SocketOption[0], item.m_SocketOption[1], item.m_SocketOption[2],
						item.m_SocketOption[3], item.m_SocketOption[4], item.m_IsLockItem, item.m_RarityExl[0], item.m_RarityExl[1]
						, item.m_RarityExl[2], item.m_RarityExl[3], item.m_RarityExl[4], item.m_RarityExl[5], item.m_BaseRarityRate);


					return slot;
				}
			}
		}
	}

	gLog.Output(LOG_InsertItem, "[InsertItem-FAIL] [%s][%s] Không còn chỗ trống cho item (%s | Index: %04d Level: %02d Serial: %08X)",
		gObj[aIndex].Account, gObj[aIndex].Name,
		this->GetItemName(item.m_Index), item.m_Index, item.m_Level, item.m_Serial);

	return 0xFF;
}

BYTE CItemManager::InventoryAddItem(int aIndex, CItem item, int slot) // OK
{
	if (INVENTORY_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Inventory[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_WEAR_RANGE(slot) == 0)
	{
		ITEM_INFO ItemInfo;

		if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
		{
			return 0xFF;
		}

		int x = (slot - INVENTORY_WEAR_SIZE) % 8;
		int y = (slot - INVENTORY_WEAR_SIZE) / 8;

		if (this->InventoryRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height) == 0xFF)
		{
			return 0xFF;
		}


#if (XTRarityExl)
		this->CopyItem(&gObj[aIndex].Inventory[slot], &item);
		gObj[aIndex].Inventory[slot].m_LoadRarity = 1;
		//LogAdd(LOG_BLUE, "[InventoryAddItem-WEAR] Set LoadRarity = 1");


		this->SafeConvertWithRarity(&gObj[aIndex].Inventory[slot], item.m_Index, item.m_Option1, item.m_Option2, item.m_Option3,
			item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx,
			item.m_SocketOption, item.m_SocketOptionBonus);
#else
		lpObj->Inventory[slot] = item;
#endif

#if (XTRarityExl)
		/*LogAdd(LOG_BLUE, "[InventoryAddItem-WEAR][Convert] Seri:%d Rarity: [%d %d %d %d %d %d]",
			item.m_Serial,
			item.m_RarityExl[0], item.m_RarityExl[1], item.m_RarityExl[2],
			item.m_RarityExl[3], item.m_RarityExl[4], item.m_RarityExl[5]);*/


		this->SendStatusItemRarity(lpObj, aIndex, slot, 0); // type 0 = Inventory

		//LogAdd(LOG_BLUE, "SEND Inventory 2");
#endif

		this->InventoryItemSet(aIndex, slot, 1);

		return slot;
	}
	else
	{
		if (this->CheckItemRequireClass(lpObj, item.m_Index) == 0)
		{
			return 0xFF;
		}


#if (XTRarityExl)
		this->CopyItem(&gObj[aIndex].Inventory[slot], &item);
		gObj[aIndex].Inventory[slot].m_LoadRarity = 1;
		//LogAdd(LOG_BLUE, "[InventoryAddItem] Set LoadRarity = 1");


		this->SafeConvertWithRarity(&gObj[aIndex].Inventory[slot], item.m_Index, item.m_Option1, item.m_Option2, item.m_Option3,
			item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx,
			item.m_SocketOption, item.m_SocketOptionBonus);
#else
		lpObj->Inventory[slot] = item;
#endif

#if (XTRarityExl)
		/*LogAdd(LOG_BLUE, "[InventoryAddItem-BODY][Convert] Seri:%d Rarity: [%d %d %d %d %d %d]",
			item.m_Serial,
			item.m_RarityExl[0], item.m_RarityExl[1], item.m_RarityExl[2],
			item.m_RarityExl[3], item.m_RarityExl[4], item.m_RarityExl[5]);*/


		this->SendStatusItemRarity(lpObj, aIndex, slot, 0); // type 0 = Inventory
		//LogAdd(LOG_BLUE, "SEND Inventory 3");
#endif

		if (lpObj->Inventory[slot].m_Option1 != 0)
		{
			gSkillManager.AddSkillWeapon(lpObj, lpObj->Inventory[slot].m_SpecialIndex[SPECIAL_OPTION1], lpObj->Inventory[slot].m_Level);
		}

		return slot;
	}
}
#else
BYTE CItemManager::InventoryInsertItem(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int MaxY = (this->GetInventoryMaxValue(&gObj[aIndex]) - INVENTORY_WEAR_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].InventoryMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->InventoryRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
					gObj[aIndex].Inventory[slot] = item;
					this->InventoryItemSet(aIndex, slot, 1);
					return slot;
				}
			}
		}
	}

	return 0xFF;
}

BYTE CItemManager::InventoryAddItem(int aIndex, CItem item, int slot) // OK
{
	if (INVENTORY_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Inventory[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_WEAR_RANGE(slot) == 0)
	{
		ITEM_INFO ItemInfo;

		if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
		{
			return 0xFF;
		}

		int x = (slot - INVENTORY_WEAR_SIZE) % 8;
		int y = (slot - INVENTORY_WEAR_SIZE) / 8;

		if (this->InventoryRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height) == 0xFF)
		{
			return 0xFF;
		}

		lpObj->Inventory[slot] = item;

		this->InventoryItemSet(aIndex, slot, 1);

		return slot;
	}
	else
	{
		if (this->CheckItemRequireClass(lpObj, item.m_Index) == 0)
		{
			return 0xFF;
		}

		lpObj->Inventory[slot] = item;

		if (lpObj->Inventory[slot].m_Option1 != 0)
		{
			gSkillManager.AddSkillWeapon(lpObj, lpObj->Inventory[slot].m_SpecialIndex[SPECIAL_OPTION1], lpObj->Inventory[slot].m_Level);
		}

		return slot;
	}
}
#endif

BYTE CItemManager::InventoryInsertItemBuy(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		gLog.Output(LOG_InsertItem, "[InsertItem-FAIL] [%s][%s] Không tìm thấy ItemInfo (Index: %d)",
			gObj[aIndex].Account, gObj[aIndex].Name, item.m_Index);
		return 0xFF;
	}

	int MaxY = (this->GetInventoryMaxValue(&gObj[aIndex]) - INVENTORY_WEAR_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].InventoryMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->InventoryRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
					gObj[aIndex].Inventory[slot] = item;

					// ✅ Set lại vị trí đã dùng trong InventoryMap
					this->InventoryItemSet(aIndex, slot, 1);

					gLog.Output(LOG_InsertItem, "[InsertItemBuy] [%s][%s] [Shop Number %d] (%s | Index: %04d Slot: %d Level: %02d Serial: %d, Option1: %01d, Option2: %01d, Option3: %01d, NewOption: %03d, JewelOfHarmony: %02d, OptionEx: %03d, Socket: %d %d %d %d %d, Lock %d)",
						gObj[aIndex].Account, gObj[aIndex].Name, gObj[aIndex].TargetShopNumber,
						this->GetItemName(item.m_Index), item.m_Index, slot, item.m_Level, item.m_Serial,
						item.m_Option1, item.m_Option2, item.m_Option3, item.m_NewOption, item.m_JewelOfHarmonyOption,
						item.m_ItemOptionEx, item.m_SocketOption[0], item.m_SocketOption[1], item.m_SocketOption[2],
						item.m_SocketOption[3], item.m_SocketOption[4], item.m_IsLockItem);

					return slot;
				}
			}
		}
	}

	gLog.Output(LOG_InsertItem, "[InsertItem-FAIL] [%s][%s] Không còn chỗ trống cho item (%s | Index: %04d Level: %02d Serial: %d)",
		gObj[aIndex].Account, gObj[aIndex].Name,
		this->GetItemName(item.m_Index), item.m_Index, item.m_Level, item.m_Serial);

	return 0xFF;
}

void CItemManager::InventoryDelItem(int aIndex, int slot) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (INVENTORY_WEAR_RANGE(slot) == 0)
	{
		this->InventoryItemSet(aIndex, slot, 0xFF);
		lpObj->Inventory[slot].Clear();
	}
	else
	{
		if (lpObj->Inventory[slot].m_Option1 != 0)
		{
			gSkillManager.DelSkillWeapon(lpObj, lpObj->Inventory[slot].m_SpecialIndex[SPECIAL_OPTION1], lpObj->Inventory[slot].m_Level);
		}
		lpObj->Inventory[slot].Clear();
	}
}

bool CItemManager::InventoryBreakItemStack(LPOBJ lpObj, CItem* lpItem, int slot)
{
	int MaxStack, CreateItemIndex;

	if (lpItem->IsItem() == 0)
	{
		return false;
	}

	if ((MaxStack = gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level)) <= 0)
	{
		return false;
	}

	if (lpItem->m_Durability > 1)
	{
		if (gItemStack.IsBreakUp(lpItem->m_Index, lpItem->m_Level) != 0)
		{
			if (this->CheckItemInventorySpace(lpObj, lpItem->m_Index) == true)
			{
				DecreaseItemDur(lpObj, slot, 1);
				GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, lpItem->m_Index, lpItem->m_Level, 0, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, -1, 0, 0, 0, 0, 0, 0xFF, 0);
			}
		}
	}

	return false;
}

bool CItemManager::InventoryInsertItemStack(LPOBJ lpObj, CItem* lpItem) // OK
{
	int MaxStack, CreateItemIndex;

	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if ((MaxStack = gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level)) <= 0)
	{
		return 0;
	}

	int MaxValue = this->GetInventoryMaxValue(lpObj);

	for (int n = INVENTORY_WEAR_SIZE; n < MaxValue; n++)
	{
		if (lpObj->Inventory[n].IsItem() != 0)
		{
			if (lpObj->Inventory[n].m_Index == lpItem->m_Index && lpObj->Inventory[n].m_Level == lpItem->m_Level && lpObj->Inventory[n].m_SocketOptionBonus == lpItem->m_SocketOptionBonus)
			{
				if (lpObj->Inventory[n].m_Durability < MaxStack)
				{
					int AddDur = (int)(MaxStack - lpObj->Inventory[n].m_Durability);

					AddDur = ((AddDur > lpItem->m_Durability) ? (int)lpItem->m_Durability : AddDur);

					lpItem->m_Durability -= AddDur;

					lpObj->Inventory[n].m_Durability += AddDur;

					if (lpObj->Inventory[n].m_Durability == MaxStack && (CreateItemIndex = gItemStack.GetCreateItemIndex(lpItem->m_Index, lpItem->m_Level)) != -1)
					{
						this->InventoryDelItem(lpObj->Index, n);
						this->GCItemDeleteSend(lpObj->Index, n, 1);
						GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, CreateItemIndex, (BYTE)lpItem->m_Level, 1, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, lpItem->m_SocketOptionBonus, 0);

						if (lpItem->m_Durability < 1)
						{
							return 1;
						}
					}
					else
					{
						this->GCItemDurSend(lpObj->Index, n, (BYTE)lpObj->Inventory[n].m_Durability, 0);
						if (lpItem->m_Durability < 1) { return 1; }
					}
				}
			}
		}
	}

	return 0;
}

bool CItemManager::InventoryAddItemStack(LPOBJ lpObj, int SourceSlot, int TargetSlot) // OK
{
	int MaxStack, CreateItemIndex;

	if (lpObj->Inventory[SourceSlot].IsItem() == 0 || lpObj->Inventory[TargetSlot].IsItem() == 0)
	{
		return 0;
	}

	if (lpObj->Inventory[SourceSlot].m_Index != lpObj->Inventory[TargetSlot].m_Index || lpObj->Inventory[SourceSlot].m_Level != lpObj->Inventory[TargetSlot].m_Level || lpObj->Inventory[SourceSlot].m_SocketOptionBonus != lpObj->Inventory[TargetSlot].m_SocketOptionBonus)
	{
		return 0;
	}

	if ((MaxStack = gItemStack.GetItemMaxStack(lpObj->Inventory[SourceSlot].m_Index, lpObj->Inventory[SourceSlot].m_Level)) <= 0)
	{
		return 0;
	}

	if (lpObj->Inventory[TargetSlot].m_Durability >= MaxStack)
	{
		return 0;
	}

	int AddDur = (int)(MaxStack - lpObj->Inventory[TargetSlot].m_Durability);

	AddDur = ((AddDur > lpObj->Inventory[SourceSlot].m_Durability) ? (int)lpObj->Inventory[SourceSlot].m_Durability : AddDur);

	lpObj->Inventory[SourceSlot].m_Durability -= AddDur;

	lpObj->Inventory[TargetSlot].m_Durability += AddDur;

	if (lpObj->Inventory[TargetSlot].m_Durability == MaxStack && (CreateItemIndex = gItemStack.GetCreateItemIndex(lpObj->Inventory[SourceSlot].m_Index, lpObj->Inventory[SourceSlot].m_Level)) != -1)
	{
		this->InventoryDelItem(lpObj->Index, TargetSlot);
		this->GCItemDeleteSend(lpObj->Index, TargetSlot, 1);
		GDCreateItemSendLock(lpObj->Index, 0xEB, 0, 0, CreateItemIndex, (BYTE)lpObj->Inventory[SourceSlot].m_Level, 0, 0, 0, 0, lpObj->Index, 0, 0, 0, 0, 0, lpObj->Inventory[SourceSlot].m_SocketOptionBonus, 0);
	}
	else
	{
		this->GCItemDurSend(lpObj->Index, TargetSlot, (BYTE)lpObj->Inventory[TargetSlot].m_Durability, 0);
	}

	if (lpObj->Inventory[SourceSlot].m_Durability < 1)
	{
		this->InventoryDelItem(lpObj->Index, SourceSlot);
		this->GCItemDeleteSend(lpObj->Index, SourceSlot, 1);
	}

	return 1;
}

void CItemManager::TradeItemSet(int aIndex, int slot, BYTE type) // OK
{
	if (TRADE_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(gObj[aIndex].Trade[slot].m_Index, &ItemInfo) == 0)
	{
		return;
	}

	int x = slot % 8;
	int y = slot / 8;

	if ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 4)
	{
		return;
	}

	for (int sy = 0; sy < ItemInfo.Height; sy++)
	{
		for (int sx = 0; sx < ItemInfo.Width; sx++)
		{
			gObj[aIndex].TradeMap[(((sy + y) * 8) + (sx + x))] = type;
		}
	}
}

BYTE CItemManager::TradeRectCheck(int aIndex, int x, int y, int width, int height) // OK
{
	if ((x + width) > 8 || (y + height) > 4)
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (gObj[aIndex].TradeMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return ((y * 8) + x);
}

BYTE CItemManager::TradeInsertItem(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].TradeMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->TradeRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
					gObj[aIndex].Trade[slot] = item;
					this->TradeItemSet(aIndex, slot, 1);
					return slot;
				}
			}
		}
	}

	return 0xFF;
}

BYTE CItemManager::TradeAddItem(int aIndex, CItem item, int slot) // OK
{
	if (TRADE_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Trade[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int x = slot % 8;
	int y = slot / 8;

	if (this->TradeRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height) == 0xFF)
	{
		return 0xFF;
	}

	lpObj->Trade[slot] = item;
	this->TradeItemSet(aIndex, slot, 1);
	return slot;
}

void CItemManager::TradeDelItem(int aIndex, int slot) // OK
{
	this->TradeItemSet(aIndex, slot, 0xFF);
	gObj[aIndex].Trade[slot].Clear();
}

void CItemManager::WarehouseItemSet(int aIndex, int slot, BYTE type) // OK
{
	if (WAREHOUSE_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(gObj[aIndex].Warehouse[slot].m_Index, &ItemInfo) == 0)
	{
		return;
	}

	int x = slot % 8;
	int y = slot / 8;

	if (WAREHOUSE_MAIN_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 15))
	{
		return;
	}

	if (WAREHOUSE_EXT1_RANGE(slot) != 0 && ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 30))
	{
		return;
	}

	for (int sy = 0; sy < ItemInfo.Height; sy++)
	{
		for (int sx = 0; sx < ItemInfo.Width; sx++)
		{
			gObj[aIndex].WarehouseMap[(((sy + y) * 8) + (sx + x))] = type;
		}
	}
}

BYTE CItemManager::WarehouseRectCheck(int aIndex, int x, int y, int width, int height) // OK
{
	int slot = ((y * 8) + x);

	if (WAREHOUSE_MAIN_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 15))
	{
		return 0xFF;
	}

	if (WAREHOUSE_EXT1_RANGE(slot) != 0 && ((x + width) > 8 || (y + height) > 30))
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (gObj[aIndex].WarehouseMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return slot;
}

BYTE CItemManager::WarehouseInsertItem(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int MaxY = ((gObj[aIndex].ExtWarehouse == 0) ? WAREHOUSE_EXT1_SIZE : WAREHOUSE_SIZE) / 8;

	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].WarehouseMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->WarehouseRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
#if XTRarityExl
					CItem* pItem = &gObj[aIndex].Warehouse[slot];
					this->CopyItem(pItem, &item);
					
					/*	LogAdd(LOG_BLUE, "[DEBUG][WarehouseInsertItem] Sau khi Copy: Seri: %d -> RarityExl: [%d %d %d %d %d %d]",
							pItem->m_Serial,
							pItem->m_RarityExl[0], pItem->m_RarityExl[1], pItem->m_RarityExl[2],
							pItem->m_RarityExl[3], pItem->m_RarityExl[4], pItem->m_RarityExl[5]);*/

						this->SafeConvertWithRarity(pItem,
							pItem->m_Index,
							pItem->m_Option1,
							pItem->m_Option2,
							pItem->m_Option3,
							pItem->m_NewOption,
							pItem->m_SetOption,
							pItem->m_JewelOfHarmonyOption,
							pItem->m_ItemOptionEx,
							pItem->m_SocketOption,
							pItem->m_SocketOptionBonus);
#else
					gObj[aIndex].Warehouse[slot] = item;
#endif

					this->WarehouseItemSet(aIndex, slot, 1);
					return slot;
				}
			}
		}
	}

	return 0xFF;
}



#if (XTRarityExl)
void CItemManager::CopyItem(CItem* dest, const CItem* src)
{
	if (!dest || !src)
		return;

	if (dest->m_LoadRarity != 0)
	{
		LogAdd(LOG_RED, "[CopyItem]  Bỏ qua ghi đè RarityExl do dest->m_LoadRarity != 0 (Serial: %d)", dest->m_Serial);
		return;
	}

	// Sao chép toàn bộ cấu trúc gốc
	memcpy(dest, src, sizeof(CItem));

	// Kiểm tra xem có rarityExl không
	bool emptyRarity = true;

	for (int i = 0; i < MAX_EXC_OPTION; i++)
	{
		if (src->m_RarityExl[i] != 0)
		{
			emptyRarity = false;
			break;
		}
	}

	if (src->m_Serial == 0 || emptyRarity)
	{
		LogAdd(LOG_RED, "[CopyItem] Bỏ qua copy RarityExl vì src Serial = %d hoặc Rarity toàn 0, LoadRarity: %d", src->m_Serial, src->m_LoadRarity);
	}
	else
	{
		memcpy(dest->m_RarityExl, src->m_RarityExl, sizeof(dest->m_RarityExl));

		// ✅ Copy thêm ItemRarity tổng
		dest->m_BaseRarityRate = src->m_BaseRarityRate;

		// ✅ Gán LoadRarity = 1 nếu có dữ liệu
		dest->m_LoadRarity = 1;

		LogAdd(LOG_BLUE, "[CopyItem] Set LoadRarity = 1");
		LogAdd(LOG_BLUE, "[CopyItem] Copy thành công RarityExl + ItemRarity từ src -> dest (Serial: %d) LoadRarity:%d [%d %d %d %d %d %d] | ItemRarity:%d",
			dest->m_Serial, dest->m_LoadRarity,
			src->m_RarityExl[0], src->m_RarityExl[1], src->m_RarityExl[2],
			src->m_RarityExl[3], src->m_RarityExl[4], src->m_RarityExl[5],
			src->m_BaseRarityRate);
	}
}

#endif


BYTE CItemManager::WarehouseAddItem(int aIndex, CItem item, int slot) // OK
{
	if (WAREHOUSE_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Warehouse[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int x = slot % 8;
	int y = slot / 8;

	if (this->WarehouseRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height) == 0xFF)
	{
		return 0xFF;
	}

	lpObj->Warehouse[slot] = item;

#if (XTRarityExl)
	CItem* pWHItem = &lpObj->Warehouse[slot];
	// ✅ Copy item sang kho
	this->CopyItem(pWHItem, &item);

	pWHItem->m_LoadRarity = 1; // Để giữ trạng thái sau này

	//LogAdd(LOG_BLUE, "[WarehouseAddItem] Set LoadRarity = 1");
	// ✅ Gửi lại client để nhận Rarity hiển thị tooltip

	this->SafeConvertWithRarity(pWHItem, item.m_Index, item.m_Option1, item.m_Option2, item.m_Option3,
		item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx,
		item.m_SocketOption, item.m_SocketOptionBonus);

	this->SendStatusItemRarity(lpObj, aIndex, slot, 2); // type = 2 = warehouse
	//this->LockItemSaveSend(aIndex); // Gửi item lên DS

	LogAdd(LOG_BLUE, "[DEBUG][WarehouseAddItem] LoadRarity: %d Seri: %d -> RarityExl: [%d %d %d %d %d %d], ItemRarity: %d",
		pWHItem->m_LoadRarity, pWHItem->m_Serial,
		pWHItem->m_RarityExl[0], pWHItem->m_RarityExl[1], pWHItem->m_RarityExl[2],
		pWHItem->m_RarityExl[3], pWHItem->m_RarityExl[4], pWHItem->m_RarityExl[5], pWHItem->m_BaseRarityRate);
#endif

	this->WarehouseItemSet(aIndex, slot, 1);
	return slot;
}

void CItemManager::WarehouseDelItem(int aIndex, int slot) // OK
{
	this->WarehouseItemSet(aIndex, slot, 0xFF);
	gObj[aIndex].Warehouse[slot].Clear();
}

void CItemManager::ChaosBoxItemSet(int aIndex, int slot, BYTE type) // OK
{
	if (CHAOS_BOX_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(gObj[aIndex].ChaosBox[slot].m_Index, &ItemInfo) == 0)
	{
		return;
	}

	int x = slot % 8;
	int y = slot / 8;

	if ((x + ItemInfo.Width) > 8 || (y + ItemInfo.Height) > 4)
	{
		return;
	}

	for (int sy = 0; sy < ItemInfo.Height; sy++)
	{
		for (int sx = 0; sx < ItemInfo.Width; sx++)
		{
			gObj[aIndex].ChaosBoxMap[(((sy + y) * 8) + (sx + x))] = type;
		}
	}
}

BYTE CItemManager::ChaosBoxRectCheck(int aIndex, int x, int y, int width, int height) // OK
{
	if ((x + width) > 8 || (y + height) > 4)
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (gObj[aIndex].ChaosBoxMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return ((y * 8) + x);
}

BYTE CItemManager::ChaosBoxInsertItem(int aIndex, CItem item) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	for (int y = 0; y < 4; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].ChaosBoxMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->ChaosBoxRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height);

				if (slot != 0xFF)
				{
					gObj[aIndex].ChaosBox[slot] = item;
					this->ChaosBoxItemSet(aIndex, slot, 1);
					return slot;
				}
			}
		}
	}

	return 0xFF;
}

BYTE CItemManager::ChaosBoxAddItem(int aIndex, CItem item, int slot) // OK
{
	if (CHAOS_BOX_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->ChaosBox[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int x = slot % 8;
	int y = slot / 8;

	if (this->ChaosBoxRectCheck(aIndex, x, y, ItemInfo.Width, ItemInfo.Height) == 0xFF)
	{
		return 0xFF;
	}

	lpObj->ChaosBox[slot] = item;
	this->ChaosBoxItemSet(aIndex, slot, 1);
	return slot;
}

void CItemManager::ChaosBoxDelItem(int aIndex, int slot) // OK
{
	this->ChaosBoxItemSet(aIndex, slot, 0xFF);
	gObj[aIndex].ChaosBox[slot].Clear();
}

#ifdef CHAOS_MACHINE_EXTENSION
void CItemManager::MixExpansionItemSet(int aIndex, int slot, BYTE type)
{
	if (MIX_INVENTORY_RANGE(slot) == 0)
	{
		return;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(gObj[aIndex].InventoryMix[slot].m_Index, &ItemInfo) == 0)
	{
		return;
	}

	gObj[aIndex].InventoryMixMap[slot] = type;
}

BYTE CItemManager::MixExpansionRectCheck(int aIndex, int x, int y, int width, int height)
{
	if ((x + width) > 8 || (y + height) > 15)
	{
		return 0xFF;
	}

	for (int sy = 0; sy < height; sy++)
	{
		for (int sx = 0; sx < width; sx++)
		{
			if (gObj[aIndex].InventoryMixMap[(((sy + y) * 8) + (sx + x))] != 0xFF)
			{
				return 0xFF;
			}
		}
	}

	return ((y * 8) + x);
}

BYTE CItemManager::MixExpansionInsertItem(int aIndex, CItem item)
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	for (int y = 0; y < 15; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (gObj[aIndex].InventoryMixMap[((y * 8) + x)] == 0xFF)
			{
				BYTE slot = this->MixExpansionRectCheck(aIndex, x, y, 1, 1);

				if (slot != 0xFF)
				{
					gObj[aIndex].InventoryMix[slot] = item;
					this->MixExpansionItemSet(aIndex, slot, 1);
					return slot;
				}
			}
		}
	}
	return 0xFF;
}

BYTE CItemManager::MixExpansionAddItem(int aIndex, CItem item, int slot)
{
	if (MIX_INVENTORY_RANGE(slot) == 0)
	{
		return 0xFF;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->InventoryMix[slot].IsItem() != 0 || item.IsItem() == 0)
	{
		return 0xFF;
	}

	ITEM_INFO ItemInfo;

	if (this->GetInfo(item.m_Index, &ItemInfo) == 0)
	{
		return 0xFF;
	}

	int x = slot % 8;
	int y = slot / 8;

	if (this->MixExpansionRectCheck(aIndex, x, y, 1, 1) == 0xFF)
	{
		return 0xFF;
	}

	lpObj->InventoryMix[slot] = item;

	this->MixExpansionItemSet(aIndex, slot, 1);

	return slot;
}

void CItemManager::MixExpansionDelItem(int aIndex, int slot)
{
	this->MixExpansionItemSet(aIndex, slot, 0xFF);

	gObj[aIndex].InventoryMix[slot].Clear();
}
#endif // CHAOS_MACHINE_EXTENSION

void CItemManager::ItemByteConvert(BYTE* lpMsg, CItem item) // OK
{
	lpMsg[0] = item.m_Index & 0xFF;

	lpMsg[1] = 0;
	lpMsg[1] |= item.m_Level * 8;
	lpMsg[1] |= item.m_Option1 * 128;
	lpMsg[1] |= item.m_Option2 * 4;
	lpMsg[1] |= item.m_Option3 & 3;

	lpMsg[2] = (BYTE)item.m_Durability;

	lpMsg[3] = 0;
	lpMsg[3] |= (item.m_Index & 256) >> 1;
	lpMsg[3] |= ((item.m_Option3 > 3) ? 64 : 0);
	lpMsg[3] |= item.m_NewOption;

	lpMsg[4] = item.m_SetOption;

	lpMsg[5] = 0;
	lpMsg[5] |= (item.m_Index & GET_ITEM(15, 0)) >> 5;
	lpMsg[5] |= ((item.m_ItemOptionEx & 128) >> 4);
	lpMsg[5] |= ((item.m_IsPeriodicItem & 1) << 1);
	lpMsg[5] |= ((item.m_IsExpiredItem & 1) << 2);

	if (item.IsSocketItem() == 0 && item.IsPentagramItem() == 0 && item.IsPentagramJewel() == 0 && item.IsPentagramMithril() == 0 && item.IsMuunItem() == 0)
	{
		lpMsg[6] = item.m_JewelOfHarmonyOption;
	}
	else
	{
		lpMsg[6] = item.m_SocketOptionBonus;
	}

	memcpy(&lpMsg[7], item.m_SocketOption, MAX_SOCKET_OPTION);
}

void CItemManager::DBItemByteConvert(BYTE* lpMsg, CItem* lpItem) // OK
{
	if (lpItem->IsItem() == 0)
	{
		memset(lpMsg, 0xFF, 16);
		return;
	}

	if (lpItem->m_Index == GET_ITEM(13, 19) || lpItem->m_Index == GET_ITEM(14, 64))
	{
		memset(lpMsg, 0xFF, 16);
		return;
	}

	lpMsg[0] = lpItem->m_Index & 0xFF;

	lpMsg[1] = 0;
	lpMsg[1] |= lpItem->m_Level * 8;
	lpMsg[1] |= lpItem->m_Option1 * 128;
	lpMsg[1] |= lpItem->m_Option2 * 4;
	lpMsg[1] |= lpItem->m_Option3 & 3;

	lpMsg[2] = (BYTE)lpItem->m_Durability;

	lpMsg[3] = SET_NUMBERHB(SET_NUMBERHW(lpItem->m_Serial));
	lpMsg[4] = SET_NUMBERLB(SET_NUMBERHW(lpItem->m_Serial));
	lpMsg[5] = SET_NUMBERHB(SET_NUMBERLW(lpItem->m_Serial));
	lpMsg[6] = SET_NUMBERLB(SET_NUMBERLW(lpItem->m_Serial));

	lpMsg[7] = 0;
	lpMsg[7] |= (lpItem->m_Index & 256) >> 1;
	lpMsg[7] |= ((lpItem->m_Option3 > 3) ? 64 : 0);
	lpMsg[7] |= lpItem->m_NewOption;

	lpMsg[8] = 0;
	lpMsg[8] |= lpItem->m_SetOption & 15;

	lpMsg[9] = 0;
	lpMsg[9] |= (lpItem->m_Index & GET_ITEM(15, 0)) >> 5;
	lpMsg[9] |= ((lpItem->m_ItemOptionEx & 128) >> 4);
	lpMsg[9] |= ((lpItem->m_IsPeriodicItem & 1) << 1);
	lpMsg[9] |= ((lpItem->m_IsExpiredItem & 1) << 2);

	if (lpItem->IsSocketItem() == 0 && lpItem->IsPentagramItem() == 0 && lpItem->IsPentagramJewel() == 0 && lpItem->IsPentagramMithril() == 0 && lpItem->IsMuunItem() == 0)
	{
		lpMsg[10] = lpItem->m_JewelOfHarmonyOption;
	}
	else
	{
		lpMsg[10] = lpItem->m_SocketOptionBonus;
	}

	memcpy(&lpMsg[11], lpItem->m_SocketOption, MAX_SOCKET_OPTION);

}


bool CItemManager::ConvertItemByte(CItem* lpItem, BYTE* lpMsg) // OK
{
	if (lpMsg[0] == 0xFF && (lpMsg[7] & 0x80) == 0x80 && (lpMsg[9] & 0xF0) == 0xF0)
	{
		return 0;
	}

#if (XTRarityExl)
	BYTE backupRarity[MAX_SPECIAL];
	BYTE backupLoadRarity = lpItem->m_LoadRarity;
	BYTE backupItemRarity = lpItem->m_BaseRarityRate;
	memcpy(backupRarity, lpItem->m_RarityExl, sizeof(backupRarity));

	LogAdd(LOG_BLUE, "[ConvertItemByte bắt đầu Backup] LoadRarity:%d Serial:%d => PHỤC HỒI Rarity sau Clear(): [%d %d %d %d %d %d], ItemRarity: %d",
		lpItem->m_LoadRarity, lpItem->m_Serial,
		lpItem->m_RarityExl[0], lpItem->m_RarityExl[1], lpItem->m_RarityExl[2],
		lpItem->m_RarityExl[3], lpItem->m_RarityExl[4], lpItem->m_RarityExl[5], lpItem->m_BaseRarityRate);


#endif
	lpItem->Clear();

	if (isArrayZeroed(lpMsg) == true)
	{
		return 0;
	}

	lpItem->m_Index = lpMsg[0] | ((lpMsg[9] & 0xF0) * 32) | ((lpMsg[7] & 0x80) * 2);

	lpItem->m_Option1 = (lpMsg[1] / 128) & 1;

	lpItem->m_Option2 = (lpMsg[1] / 4) & 1;

	lpItem->m_Option3 = (lpMsg[1] & 3) + ((lpMsg[7] & 64) / 16);

	lpItem->m_Level = (lpMsg[1] / 8) & 15;

	lpItem->m_Durability = lpMsg[2];

	lpItem->m_Durability = ((lpItem->m_Index == GET_ITEM(13, 70)) ? 2 : lpItem->m_Durability);

	int MaxStack = gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level);

	lpItem->m_Durability = ((MaxStack == 0) ? lpItem->m_Durability : ((lpItem->m_Durability > MaxStack) ? MaxStack : lpItem->m_Durability));

	lpItem->m_Serial = MAKE_NUMBERDW(MAKE_NUMBERW(lpMsg[3], lpMsg[4]), MAKE_NUMBERW(lpMsg[5], lpMsg[6]));

	lpItem->m_NewOption = lpMsg[7] & 63;

	lpItem->m_SetOption = lpMsg[8] & 15;

	lpItem->m_ItemOptionEx = (lpMsg[9] & 8) * 16;

	lpItem->m_IsPeriodicItem = ((lpMsg[9] & 2) / 2) & 1;

	lpItem->m_IsExpiredItem = ((lpMsg[9] & 4) / 4) & 1;

	if (lpMsg[11] == 0 && lpMsg[12] == 0 && lpMsg[13] == 0 && lpMsg[14] == 0 && lpMsg[15] == 0)
	{
		memset(lpItem->m_SocketOption, 0xFF, MAX_SOCKET_OPTION);
	}
	else
	{
		memcpy(lpItem->m_SocketOption, &lpMsg[11], MAX_SOCKET_OPTION);
	}

	if (lpItem->IsSocketItem() == 0 && lpItem->IsPentagramItem() == 0 && lpItem->IsPentagramJewel() == 0 && lpItem->IsPentagramMithril() == 0 && lpItem->IsMuunItem() == 0)
	{
		lpItem->m_JewelOfHarmonyOption = lpMsg[10];

		lpItem->m_SocketOptionBonus = 0xFF;
	}
	else
	{
		lpItem->m_JewelOfHarmonyOption = 0;

		lpItem->m_SocketOptionBonus = lpMsg[10];
	}

#if (XTRarityExl)
	//== PHỤC HỒI RARITY
	if (backupLoadRarity)
	{
		memcpy(lpItem->m_RarityExl, backupRarity, sizeof(lpItem->m_RarityExl));
		lpItem->m_BaseRarityRate = backupItemRarity;
		lpItem->m_LoadRarity = 1;
	

		LogAdd(LOG_BLUE, "[ConvertItemByte sau khi backup] LoadRarity:%d Serial:%d => PHỤC HỒI Rarity sau Clear(): [%d %d %d %d %d %d], ItemRarity: %d",
			lpItem->m_LoadRarity, lpItem->m_Serial,
			lpItem->m_RarityExl[0], lpItem->m_RarityExl[1], lpItem->m_RarityExl[2],
			lpItem->m_RarityExl[3], lpItem->m_RarityExl[4], lpItem->m_RarityExl[5], lpItem->m_BaseRarityRate);
	}
#endif

	//gItemManager.SafeConvertWithRarity(lpItem, lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);

	lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);



	return 1;
}

bool CItemManager::IsValidItem(LPOBJ lpObj, CItem* lpItem) // OK
{
	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (lpItem->IsPentagramItem() == 0 && lpItem->m_Durability == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireLevel(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireStrength(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireDexterity(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireVitality(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireEnergy(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireLeadership(lpObj, lpItem) == 0)
	{
		return 0;
	}

	if (this->CheckItemRequireClass(lpObj, lpItem->m_Index) == 0)
	{
		return 0;
	}

	return 1;
}

void CItemManager::UpdateInventoryViewport(int aIndex, int slot) // FIX
{
	if (INVENTORY_WEAR_RANGE(slot) == 0)
	{
		return;
	}

	if (slot == 10 || slot == 11)
	{
		if (gSkillManager.SkillChangeUse(aIndex) != 0)
		{
			gObjViewportListProtocolCreate(&gObj[aIndex]);
			gObjectManager.CharacterUpdateMapEffect(&gObj[aIndex]);
		}
	}

	gObjectManager.CharacterMakePreviewCharSet(aIndex);
	this->GCItemChangeSend(aIndex, slot);
}

void CItemManager::DeleteInventoryItemCount(LPOBJ lpObj, int index, int level, int count) // OK
{
	int MaxValue = this->GetInventoryMaxValue(lpObj);

	for (int n = 0; (n < MaxValue && count > 0); n++)
	{
		if (lpObj->Inventory[n].IsItem() != 0)
		{
			if (lpObj->Inventory[n].m_Index == index && (level == -1 || lpObj->Inventory[n].m_Level == level))
			{
				if (gItemStack.GetItemMaxStack(lpObj->Inventory[n].m_Index, lpObj->Inventory[n].m_Level) <= 0)
				{
					this->InventoryDelItem(lpObj->Index, n);
					this->GCItemDeleteSend(lpObj->Index, n, 1);
					count--;
				}
				else
				{
					if (lpObj->Inventory[n].m_Durability > count)
					{
						lpObj->Inventory[n].m_Durability -= count;
						this->GCItemDurSend(lpObj->Index, n, (BYTE)lpObj->Inventory[n].m_Durability, 0);
						count = 0;
					}
					else
					{
						count -= (int)lpObj->Inventory[n].m_Durability;
						this->InventoryDelItem(lpObj->Index, n);
						this->GCItemDeleteSend(lpObj->Index, n, 1);
					}
				}
			}
		}
	}
}

void CItemManager::DecreaseItemDur(LPOBJ lpObj, int slot, int dur)
{
	if (INVENTORY_FULL_RANGE(slot) == 0)
		return;

	CItem* lpItem = &lpObj->Inventory[slot];

	if (lpItem->IsItem() == 0)
		return;

	// 🔥 CHẶN UNDERFLOW
	if (lpItem->m_Durability <= dur)
	{
		this->InventoryDelItem(lpObj->Index, slot);
		this->GCItemDeleteSend(lpObj->Index, slot, 1);
		return;
	}

	lpItem->m_Durability -= dur;

	this->GCItemDurSend(lpObj->Index, slot, (BYTE)lpItem->m_Durability, 0);
}


int CItemManager::RepairItem(LPOBJ lpObj, CItem* lpItem, int slot, int type) // OK
{
	if (lpItem->m_Slot == 0xFF || INVENTORY_WEAR_RANGE(lpItem->m_Slot) == 0)
	{
		return 0;
	}

	if (lpItem->m_Index == GET_ITEM(0, 41)) // Minning Axe
	{
		return 0;
	}

	if (gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level) > 0)
	{
		return 0;
	}

	if (lpItem->m_Slot == 8 && !(lpItem->m_Index == GET_ITEM(13, 4)
#ifdef PET_SYSTEM_GAIN_EXP
		|| lpItem->Kind3 == ItemKind3::PET_GAIN_EXPERIENCE
#endif // MOD_PET_EXPERIENCE
		))
	{
		return 0;
	}

	if (lpItem->IsLuckyItem() != 0 || lpItem->m_IsPeriodicItem != 0 || lpItem->IsPentagramItem() != 0)
	{
		return 0;
	}

	if (lpItem->m_IsPeriodicItem != 0 || lpItem->IsPentagramItem() != 0)
	{
		return 0;
	}

	if (lpItem->m_Index >= GET_ITEM(12, 130) && lpItem->m_Index <= GET_ITEM(12, 135)) // Mini Wings
	{
		return 0;
	}

	if (lpObj->Interface.type != INTERFACE_TRAINER && (lpItem->m_Index == GET_ITEM(13, 4) || lpItem->m_Index == GET_ITEM(13, 5)))
	{
		return 0;
	}

	if (lpItem->m_Index == GET_ITEM(13, 20) && (lpItem->m_Level >= 0 && lpItem->m_Level <= 2)) // Wizard's Ring,Starter Ring
	{
		return 0;
	}

	if (lpItem->m_Index == GET_ITEM(13, 10) || (lpItem->m_Index >= GET_ITEM(13, 38) && lpItem->m_Index <= GET_ITEM(13, 42)) || lpItem->m_Index == GET_ITEM(13, 68) || lpItem->m_Index == GET_ITEM(13, 76) || lpItem->m_Index == GET_ITEM(13, 122)) // Rings
	{
		return 0;
	}

	int money = this->GetItemRepairMoney(lpItem, type);

	money = ((money < 0) ? 0 : money);

	if (lpObj->Money < ((DWORD)money))
	{
		return 0;
	}

	lpObj->Money -= money;

	//gItemManager.SafeConvertWithRarity(lpItem, lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);

	lpItem->Convert(lpItem->m_Index, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus);

	lpItem->m_Durability = lpItem->m_BaseDurability;

	if (INVENTORY_WEAR_RANGE(slot) != 0 && lpItem->CheckDurabilityState() != 0)
	{
		gObjectManager.CharacterCalcAttribute(lpObj->Index);
	}

	this->GCItemDurSend(lpObj->Index, slot, (BYTE)lpItem->m_Durability, 0);

	if (lpItem->m_Index == GET_ITEM(13, 4))
	{
		GCPetItemInfoSend(lpObj->Index, 1, 0, slot, lpItem->m_PetItemLevel, lpItem->m_PetItemExp, (BYTE)lpItem->m_Durability);
	}
	else if (lpItem->m_Index == GET_ITEM(13, 5))
	{
		GCPetItemInfoSend(lpObj->Index, 0, 0, slot, lpItem->m_PetItemLevel, lpItem->m_PetItemExp, (BYTE)lpItem->m_Durability);
	}
#ifdef PET_SYSTEM_GAIN_EXP
	else if (lpItem->Kind3 == ItemKind3::PET_GAIN_EXPERIENCE)
	{
		GCPetItemInfoSend(lpObj->Index, 1, 0, slot, lpItem->m_PetItemLevel, lpItem->m_PetItemExp, (BYTE)lpItem->m_Durability);
	}
#endif // PET_SYSTEM_GAIN_EXP

	return lpObj->Money;
}

BYTE CItemManager::MoveItemToInventoryFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_FULL_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->Inventory[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItemStack(lpObj, SourceSlot, TargetSlot) != 0)
	{
		return 0xFF;
	}

	BYTE map[INVENTORY_SIZE];

	memcpy(map, lpObj->InventoryMap, INVENTORY_SIZE);

	this->InventoryItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (this->InventoryAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->InventoryMap, map, INVENTORY_SIZE);
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->InventoryItemSet(lpObj->Index, TargetSlot, 1);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

	return TargetFlag;
}

BYTE CItemManager::MoveItemToInventoryFromTrade(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (TRADE_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->Trade[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItem(lpObj->Index, lpObj->Trade[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->TradeDelItem(lpObj->Index, SourceSlot);

	if (OBJECT_RANGE(lpObj->TargetNumber) != 0)
	{
		lpObj->TradeOk = 0;
		lpObj->TradeOkTime = GetTickCount();
		gTrade.GCTradeOkButtonSend(lpObj->Index, 0);
		gObj[lpObj->TargetNumber].TradeOk = 0;
		gObj[lpObj->TargetNumber].TradeOkTime = GetTickCount();
		gTrade.GCTradeOkButtonSend(lpObj->TargetNumber, 2);
		gTrade.GCTradeItemDelSend(lpObj->TargetNumber, SourceSlot);
	}

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

#if(CustomTrader_Mix)

	gCustomTraderMix.CheckItemIsTrade(lpObj->Index);

#endif

	return TargetFlag;
}

BYTE CItemManager::MoveItemToWarehouseFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (lpObj->Transaction == 1)
	{
		// Optional: log lại để bắt cheat
		LogAdd(LOG_RED, "[ANTI-DUPE] ItemMove while Transaction=1 (%s)(%s)", lpObj->Account, lpObj->Name);
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (WAREHOUSE_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (WAREHOUSE_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtWarehouse < 1)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToVault(lpObj, &lpObj->Inventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}
#if (XTRarityExl)
	LogAdd(LOG_BLUE, "[MoveItemToWarehouseFromInventory] Trước khi gọi WarehouseAddItem  ->LoadRarity: %d Serial:%d RarityExl: [%d %d %d %d %d %d], ItemRarity: %d",
		lpObj->Inventory[SourceSlot].m_LoadRarity,lpObj->Inventory[SourceSlot].m_Serial,
		lpObj->Inventory[SourceSlot].m_RarityExl[0], lpObj->Inventory[SourceSlot].m_RarityExl[1], lpObj->Inventory[SourceSlot].m_RarityExl[2],
		lpObj->Inventory[SourceSlot].m_RarityExl[3], lpObj->Inventory[SourceSlot].m_RarityExl[4], lpObj->Inventory[SourceSlot].m_RarityExl[5], lpObj->Inventory[SourceSlot].m_BaseRarityRate);

#endif
	if (this->WarehouseAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);

#if(GAMESERVER_UPDATE>=701)

	gPentagramSystem.MovePentagramToWarehouseFromInventory(lpObj, &lpObj->Warehouse[TargetSlot]);

#endif

	return 2;
}

BYTE CItemManager::MoveItemToWarehouseFromWarehouse(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (WAREHOUSE_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (WAREHOUSE_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (WAREHOUSE_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtWarehouse < 1)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Warehouse[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Warehouse[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	BYTE map[WAREHOUSE_SIZE];

	memcpy(map, lpObj->WarehouseMap, WAREHOUSE_SIZE);

	this->WarehouseItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (this->WarehouseAddItem(lpObj->Index, lpObj->Warehouse[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->WarehouseMap, map, WAREHOUSE_SIZE);
		return 0xFF;
	}

	this->WarehouseDelItem(lpObj->Index, SourceSlot);

	this->WarehouseItemSet(lpObj->Index, TargetSlot, 1);

	return 2;
}

BYTE CItemManager::MoveItemToInventoryFromWarehouse(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (WAREHOUSE_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (WAREHOUSE_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtWarehouse < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	int tax = gWarehouse.GetWarehouseTaxMoney(lpObj->Level, lpObj->WarehousePW);

	if (lpObj->Money < ((DWORD)tax) && lpObj->WarehouseMoney < tax)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Warehouse[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Warehouse[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->Warehouse[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}
#if XTRarityExl
	LogAdd(LOG_RED, "[BeforeInventoryAddItem] Seri:%d Rarity: [%d %d %d %d %d %d], ItemRarity:%d",
		lpObj->Warehouse[SourceSlot].m_Serial,
		lpObj->Warehouse[SourceSlot].m_RarityExl[0], lpObj->Warehouse[SourceSlot].m_RarityExl[1], lpObj->Warehouse[SourceSlot].m_RarityExl[2],
		lpObj->Warehouse[SourceSlot].m_RarityExl[3], lpObj->Warehouse[SourceSlot].m_RarityExl[4], lpObj->Warehouse[SourceSlot].m_RarityExl[5], lpObj->Warehouse[SourceSlot].m_BaseRarityRate);
#endif

	if (this->InventoryAddItem(lpObj->Index, lpObj->Warehouse[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->WarehouseDelItem(lpObj->Index, SourceSlot);

	if (lpObj->Money >= ((DWORD)tax))
	{
		lpObj->Money -= tax;
		gWarehouse.GCWarehouseMoneySend(lpObj->Index, 1, lpObj->Money, lpObj->WarehouseMoney);
	}
	else if (lpObj->WarehouseMoney >= tax)
	{
		lpObj->WarehouseMoney -= tax;
		gWarehouse.GCWarehouseMoneySend(lpObj->Index, 1, lpObj->Money, lpObj->WarehouseMoney);
	}

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

#if(GAMESERVER_UPDATE>=701)

	gPentagramSystem.MovePentagramToInventoryFromWarehouse(lpObj, &lpObj->Inventory[TargetSlot]);

#endif

	return TargetFlag;
}

BYTE CItemManager::MoveItemToInventoryFromChaosBox(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (CHAOS_BOX_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->ChaosBox[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->ChaosBox[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->ChaosBox[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItem(lpObj->Index, lpObj->ChaosBox[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->ChaosBoxDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

	return TargetFlag;
}

BYTE CItemManager::MoveItemToInventoryFromPersonalShop(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_SHOP_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	//itemLock
	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		return 0xFF;
	}

	if (lpObj->TradeDuel != 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->Inventory[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

#if(GAMESERVER_UPDATE>=802)

	gPersonalShop.GDPShopItemValueDeleteSaveSend(lpObj->Index, SourceSlot);

#endif

	return TargetFlag;
}

BYTE CItemManager::MoveItemToTradeFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_FULL_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (TRADE_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToTrade(lpObj, &lpObj->Inventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->TradeAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	BYTE ItemInfo[MAX_ITEM_INFO];

	this->ItemByteConvert(ItemInfo, lpObj->Trade[TargetSlot]);

	gTrade.GCTradeItemAddSend(lpObj->TargetNumber, TargetSlot, ItemInfo);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);

#if(CustomTrader_Mix)
	gCustomTraderMix.CheckItemIsTrade(lpObj->Index);
#endif

	SendStatusItemLock(lpObj, lpObj->TargetNumber, TargetSlot, 23);
#if (XTRarityExl)
	SendStatusItemRarity(lpObj, lpObj->TargetNumber, TargetSlot, 23);
#endif
#if(GAMESERVER_UPDATE>=701)

	gPentagramSystem.GCPentagramJewelTradeInfoSend(lpObj->Index, lpObj->TargetNumber, &lpObj->Trade[TargetSlot]);

#endif

	return 1;
}

BYTE CItemManager::MoveItemToTradeFromTrade(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (TRADE_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (TRADE_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	BYTE map[TRADE_SIZE];

	memcpy(map, lpObj->TradeMap, TRADE_SIZE);

	this->TradeItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (this->TradeAddItem(lpObj->Index, lpObj->Trade[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->TradeMap, map, TRADE_SIZE);
		return 0xFF;
	}

	this->TradeDelItem(lpObj->Index, SourceSlot);

	this->TradeItemSet(lpObj->Index, TargetSlot, 1);

	gTrade.GCTradeItemDelSend(lpObj->TargetNumber, SourceSlot);

	BYTE ItemInfo[MAX_ITEM_INFO];

	this->ItemByteConvert(ItemInfo, lpObj->Trade[TargetSlot]);

	gTrade.GCTradeItemAddSend(lpObj->TargetNumber, TargetSlot, ItemInfo);

#if(CustomTrader_Mix)
	gCustomTraderMix.CheckItemIsTrade(lpObj->Index);
#endif

	SendStatusItemLock(lpObj, lpObj->TargetNumber, TargetSlot, 23);
#if (XTRarityExl)
	SendStatusItemRarity(lpObj, lpObj->TargetNumber, TargetSlot, 23);
#endif
	return 1;
}

BYTE CItemManager::MoveItemToTradeFromEventInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
#if(GAMESERVER_UPDATE>=802)

	if (EVENT_INVENTORY_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (TRADE_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToTrade(lpObj, &lpObj->EventInventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->EventInventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->EventInventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->TradeAddItem(lpObj->Index, lpObj->EventInventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	gEventInventory.EventInventoryDelItem(lpObj->Index, SourceSlot);

	BYTE ItemInfo[MAX_ITEM_INFO];

	this->ItemByteConvert(ItemInfo, lpObj->Trade[TargetSlot]);

	gTrade.GCTradeItemAddSend(lpObj->TargetNumber, TargetSlot, ItemInfo);

	return 1;

#else

	return 0xFF;

#endif
}


BYTE CItemManager::MoveItemToChaosBoxFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_FULL_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (CHAOS_BOX_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToChaos(lpObj, &lpObj->Inventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->ChaosBoxAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.CheckItemIsChaosBox(lpObj->Index);
#endif
	return TargetFlag;
}

BYTE CItemManager::MoveItemToChaosBoxFromChaosBox(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (CHAOS_BOX_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (CHAOS_BOX_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->ChaosBox[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->ChaosBox[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	BYTE map[CHAOS_BOX_SIZE];

	memcpy(map, lpObj->ChaosBoxMap, CHAOS_BOX_SIZE);

	this->ChaosBoxItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (this->ChaosBoxAddItem(lpObj->Index, lpObj->ChaosBox[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->ChaosBoxMap, map, CHAOS_BOX_SIZE);
		return 0xFF;
	}

	this->ChaosBoxDelItem(lpObj->Index, SourceSlot);

	this->ChaosBoxItemSet(lpObj->Index, TargetSlot, 1);
#if(IGMU_CUSTOMMIXV1)
	gIGMU_CustomMix.CheckItemIsChaosBox(lpObj->Index);
#endif
	return TargetFlag;
}

BYTE CItemManager::MoveItemToPersonalShopFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_SHOP_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToTrade(lpObj, &lpObj->Inventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);

#if(GAMESERVER_UPDATE>=802)

	gPersonalShop.GDPShopItemValueInsertSaveSend(lpObj->Index, TargetSlot, &lpObj->Inventory[TargetSlot]);

#endif

	return 0;
}

BYTE CItemManager::MoveItemToPersonalShopFromPersonalShop(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (INVENTORY_SHOP_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_SHOP_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	BYTE map[INVENTORY_SIZE];

	memcpy(map, lpObj->InventoryMap, INVENTORY_SIZE);

	this->InventoryItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (this->InventoryAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->InventoryMap, map, INVENTORY_SIZE);
		return 0xFF;
	}

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->InventoryItemSet(lpObj->Index, TargetSlot, 1);

#if(GAMESERVER_UPDATE>=802)

	gPersonalShop.GDPShopItemValueDeleteSaveSend(lpObj->Index, SourceSlot);

	gPersonalShop.GDPShopItemValueInsertSaveSend(lpObj->Index, TargetSlot, &lpObj->Inventory[TargetSlot]);

#endif

	return 0;
}

BYTE CItemManager::MoveItemToEventInventoryFromTrade(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
	if (TRADE_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (EVENT_INVENTORY_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Trade[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gEventInventory.EventInventoryAddItem(lpObj->Index, lpObj->Trade[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->TradeDelItem(lpObj->Index, SourceSlot);

	if (OBJECT_RANGE(lpObj->TargetNumber) != 0)
	{
		lpObj->TradeOk = 0;
		lpObj->TradeOkTime = GetTickCount();
		gTrade.GCTradeOkButtonSend(lpObj->Index, 0);
		gObj[lpObj->TargetNumber].TradeOk = 0;
		gObj[lpObj->TargetNumber].TradeOkTime = GetTickCount();
		gTrade.GCTradeOkButtonSend(lpObj->TargetNumber, 2);
		gTrade.GCTradeItemDelSend(lpObj->TargetNumber, SourceSlot);
	}

	return TargetFlag;
}

BYTE CItemManager::MoveItemToEventInventoryFromEventInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
#if(GAMESERVER_UPDATE>=802)

	if (EVENT_INVENTORY_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (EVENT_INVENTORY_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->EventInventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->EventInventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gEventInventory.EventInventoryAddItemStack(lpObj, SourceSlot, TargetSlot) != 0)
	{
		return 0xFF;
	}

	BYTE map[EVENT_INVENTORY_SIZE];

	memcpy(map, lpObj->EventInventoryMap, EVENT_INVENTORY_SIZE);

	gEventInventory.EventInventoryItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (gEventInventory.EventInventoryAddItem(lpObj->Index, lpObj->EventInventory[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->EventInventoryMap, map, EVENT_INVENTORY_SIZE);
		return 0xFF;
	}

	gEventInventory.EventInventoryDelItem(lpObj->Index, SourceSlot);

	gEventInventory.EventInventoryItemSet(lpObj->Index, TargetSlot, 1);

	return TargetFlag;

#else

	return 0xFF;

#endif
}

BYTE CItemManager::MoveItemToMuunInventoryFromMuunInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag) // OK
{
#if(GAMESERVER_UPDATE>=803)

	if (MUUN_INVENTORY_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (MUUN_INVENTORY_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (SourceSlot == TargetSlot)
	{
		return 0xFF;
	}

	if (gMuunSystem.CheckItemMoveToMuunInventory(lpObj, &lpObj->MuunInventory[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	BYTE map[MUUN_INVENTORY_SIZE];

	memcpy(map, lpObj->MuunInventoryMap, MUUN_INVENTORY_SIZE);

	gMuunSystem.MuunInventoryItemSet(lpObj->Index, SourceSlot, 0xFF);

	if (gMuunSystem.MuunInventoryAddItem(lpObj->Index, lpObj->MuunInventory[SourceSlot], TargetSlot) == 0xFF)
	{
		memcpy(lpObj->MuunInventoryMap, map, MUUN_INVENTORY_SIZE);
		return 0xFF;
	}

	gMuunSystem.MuunInventoryDelItem(lpObj->Index, SourceSlot);

	gMuunSystem.MuunInventoryItemSet(lpObj->Index, TargetSlot, 1);

	if (MUUN_INVENTORY_WEAR_RANGE(SourceSlot) != 0)
	{
		gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
		gMuunSystem.GCMuunItemChangeSend(lpObj->Index, SourceSlot);
		gMuunSystem.GCMuunItemStatusSend(lpObj->Index, SourceSlot, 0);
		lpObj->MuunItemStatus[SourceSlot] = 0;
	}

	if (MUUN_INVENTORY_WEAR_RANGE(TargetSlot) != 0)
	{
		gObjectManager.CharacterMakePreviewCharSet(lpObj->Index);
		gMuunSystem.GCMuunItemChangeSend(lpObj->Index, TargetSlot);
	}

	return TargetFlag;

#else

	return 0xFF;

#endif
}

#ifdef CHAOS_MACHINE_EXTENSION
BYTE CItemManager::MoveItemToMixExpansionFromInventory(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag)
{
	if (lpObj->m_iMixIndex == 0xFF || lpObj->m_iMixState != 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (CHAOS_BOX_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(SourceSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "revisando CheckItemMoveToMixExpansion: [SourceSlot: %d][TargetSlot: %d]", SourceSlot, TargetSlot);

	if (this->CheckItemMoveToMixExpansion(lpObj, &lpObj->Inventory[SourceSlot], TargetFlag) == 0)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->Inventory[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "revisando MixExpansionAddItem: [SourceSlot: %d][TargetSlot: %d]", SourceSlot, TargetSlot);

	if (this->MixExpansionAddItem(lpObj->Index, lpObj->Inventory[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, "si paso MixExpansionAddItem: [SourceSlot: %d][TargetSlot: %d]", SourceSlot, TargetSlot);

	this->InventoryDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, SourceSlot);

	return TargetFlag;
}

BYTE CItemManager::MoveItemToInventoryFromMixExpansion(LPOBJ lpObj, BYTE SourceSlot, BYTE TargetSlot, BYTE TargetFlag)
{
	if (lpObj->m_iMixIndex == 0xFF)
	{
		return 0xFF;
	}

	if (MIX_INVENTORY_RANGE(SourceSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_FULL_RANGE(TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT1_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 1)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT2_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 2)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT3_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 3)
	{
		return 0xFF;
	}

	if (INVENTORY_EXT4_RANGE(TargetSlot) != 0 && lpObj->ExtInventory < 4)
	{
		return 0xFF;
	}

	if (gObjInventorySearchSerialNumber(lpObj, lpObj->InventoryMix[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (gObjWarehouseSearchSerialNumber(lpObj, lpObj->InventoryMix[SourceSlot].m_Serial) == 0)
	{
		return 0xFF;
	}

	if (this->CheckItemMoveToInventory(lpObj, &lpObj->InventoryMix[SourceSlot], TargetSlot) == 0)
	{
		return 0xFF;
	}

	if (this->InventoryAddItem(lpObj->Index, lpObj->InventoryMix[SourceSlot], TargetSlot) == 0xFF)
	{
		return 0xFF;
	}

	this->MixExpansionDelItem(lpObj->Index, SourceSlot);

	this->UpdateInventoryViewport(lpObj->Index, TargetSlot);

	return TargetFlag;
}
#endif // CHAOS_MACHINE_EXTENSION

#ifdef INVENTORY_EXT_BUY
void CItemManager::CGInventoryBuyRecv(PMSG_ITEM_BUY_RECV* lpMsg, int aIndex)
{
	if (gServerInfo.m_SwitchBuyInventoryExt == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->ExtInventory >= 4)
	{
		return;
	}

	int Inven = lpObj->ExtInventory;

	if (lpObj->DieRegen != 0)
	{
		if (gServerInfo.m_InventoryExtMsg[1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[1]));
		}
		return;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		if (gServerInfo.m_InventoryExtMsg[1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[1]));
		}
		return;
	}

	if (lpObj->Transaction == 1 && lpObj->TradeDuel == 0)
	{
		if (gServerInfo.m_InventoryExtMsg[1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[1]));
		}
		return;
	}

	if (Inven != lpMsg->slot)
	{
		if (gServerInfo.m_InventoryExtMsg[1] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[1]));
		}
		return;
	}

	if (gServerInfo.m_PriceInventoryExt[Inven] > (DWORD)lpObj->Coin1)
	{
		if (gServerInfo.m_InventoryExtMsg[2] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[2]));
		}
		return;
	}

	if (gObjectManager.CharacterUseInventoryExpansion(lpObj, 0))
	{
		GDSetCoinSend(lpObj->Index, -((int)gServerInfo.m_PriceInventoryExt[Inven]), 0, 0, "Buy Inventory Ext");

		if (gServerInfo.m_InventoryExtMsg[0] != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(gServerInfo.m_InventoryExtMsg[0]));
		}

		GCFireworksSend(lpObj, lpObj->X, lpObj->Y);
	}
}
#endif // INVENTORY_EXT_BUY

bool CItemManager::runtime_action_item(LPOBJ lpObj, CItem* lpItem, BYTE iSourceIndex, BYTE iTargetIndex)
{
	bool success_delete = true;

	if (gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level) != 0)
	{
		if (lpItem->m_Durability >= 1)
		{
			success_delete = false;
			this->DecreaseItemDur(lpObj, iSourceIndex, 1);
		}
	}

	if (success_delete)
	{
		this->InventoryDelItem(lpObj->Index, iSourceIndex);

		if (iTargetIndex != 0xFF)
		{
			this->GCItemDeleteSend(lpObj->Index, iSourceIndex, 1);
		}
	}

	if (iTargetIndex != 0xFF)
	{
		this->GCItemModifySend(lpObj->Index, iTargetIndex);
	}

	return success_delete;
}

#if XTRarityExl
void CItemManager::ProcessItemLockQueue()
{
	DWORD now = GetTickCount();

	std::vector<ITEM_LOCK_QUEUE> tempQueue;

	for (std::vector<ITEM_LOCK_QUEUE>::iterator it = this->m_ItemLockQueue.begin(); it != this->m_ItemLockQueue.end(); )
	{
		if (now - it->tick >= 300)
		{
			LPOBJ lpObj = &gObj[it->aIndex];

			this->SendStatusItemRarity(lpObj, it->aIndex, it->slot, 0);
			this->SendStatusItemRarity(lpObj, it->aIndex, it->slot, 2);

			//this->SendStatusItemLock(lpObj, it->aIndex, it->slot, 0);
			//this->SendStatusItemLock(lpObj, it->aIndex, it->slot, 2);

			/*LogAdd(LOG_BLACK, "[ItemLockQueue] Send D2:17 Slot:%d Serial:%d Rarity[%d %d %d %d %d %d]",
				it->slot,
				lpObj->Inventory[it->slot].m_Serial,
				lpObj->Inventory[it->slot].m_RarityExl[0], lpObj->Inventory[it->slot].m_RarityExl[1],
				lpObj->Inventory[it->slot].m_RarityExl[2], lpObj->Inventory[it->slot].m_RarityExl[3],
				lpObj->Inventory[it->slot].m_RarityExl[4], lpObj->Inventory[it->slot].m_RarityExl[5]
			);*/

			it = this->m_ItemLockQueue.erase(it); // xóa phần tử và trả về iterator tiếp theo
		}
		else
		{
			++it;
		}
	}
}
#endif

void CItemManager::CGItemGetRecv(PMSG_ITEM_GET_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	PMSG_ITEM_GET_SEND pMsg = { 0 };

	pMsg.header.setE(0x22, sizeof(pMsg));

	pMsg.result = 0xFF;

	memset(pMsg.ItemInfo, 0, sizeof(pMsg.ItemInfo));

	if (lpObj->DieRegen != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

#if(GAMESERVER_UPDATE>=402)

	if (gDuel.GetDuelArenaBySpectator(aIndex) != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

#endif

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	int index = MAKE_NUMBERW(lpMsg->index[0], lpMsg->index[1]);

	if (MAP_ITEM_RANGE(index) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (MAP_RANGE(lpObj->Map) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gMap[lpObj->Map].CheckItemGive(aIndex, index) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	CMapItem* lpItem = &gMap[lpObj->Map].m_Item[index];

	// >>> BLOCK PICK ITEM BY ITEMMOVE <<<
	if (gItemMove.CheckItemMoveAllowPick(lpItem->m_Index) == false)
	{
		gNotice.GCNoticeSend(
			aIndex,
			1,  // type: 1 = normal notice
			0, 0, 0, 0, 0,
			"Item này không thể nhặt!"
		);

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}


#if(BNhiemVuHanhTau)

	if (gCBNVHanhTau.PickUpItem(aIndex, lpItem->m_Index) != 0 && gMap[lpObj->Map].CheckItemGive(aIndex, index) == TRUE)
	{
		lpItem->Clear();
		pMsg.result = 0xFD;
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}
#endif
#if(WINDOWSQUEST==TRUE)
	if (g_ExWinQuestSystem.PickUpItem(aIndex, lpItem->m_Index) == 1 && gMap[lpObj->Map].CheckItemGive(aIndex, index) == TRUE)
	{
		lpItem->Clear();
		pMsg.result = 0xFD;
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}
	else if (g_ExWinQuestSystem.PickUpItem(aIndex, lpItem->m_Index) == 2)
	{
		lpItem->Clear();
		pMsg.result = 0xFD;
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}
#endif
#if (JEWELBANKVER2)
	int GetSlotItemBank = gBCustomItemBank.GetSlotIsItem(lpItem->m_Index, lpItem->m_Level);
	if (GetSlotItemBank != -1)
	{
		if (gBCustomItemBank.CheckItemBankAutoPick(aIndex, gBCustomItemBank.mListItemBank[GetSlotItemBank].ItemIndex, gBCustomItemBank.mListItemBank[GetSlotItemBank].ItemLevel))
		{
			int SL = gBCustomItemBank.GetCountItemSlot(GetSlotItemBank, lpItem->m_Index, lpItem->m_Level);
			if (gBCustomItemBank.CongTruBank(aIndex, gBCustomItemBank.mListItemBank[GetSlotItemBank].ItemIndex, gBCustomItemBank.mListItemBank[GetSlotItemBank].ItemLevel, +(SL)))
			{
				//lpItem->Clear();
				// gửi 0x22 kiểu bank với mapIndex ở 2 byte đầu ItemInfo
				//pMsg.result = 0x7E; // mã riêng cho Bank
				//WORD wMapIdx = (WORD)index;      // index slot trên map
				//pMsg.ItemInfo[0] = SET_NUMBERLB(wMapIdx);
				//pMsg.ItemInfo[1] = SET_NUMBERHB(wMapIdx);

				//pMsg.result = -1;
				//pMsg.header.size -= sizeof(pMsg.ItemInfo);
				DataSend(aIndex, (LPBYTE)&pMsg, pMsg.header.size);
				return;
			}
		}
	}
#endif
	if (lpItem->IsEventItem() != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpItem->IsMuunItem() != 0 || lpItem->IsMuunUtil() != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gQuestObjective.CheckQuestObjectiveItemCount(lpObj, lpItem->m_Index, lpItem->m_Level) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if ((lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 0) || lpItem->m_Index == GET_ITEM(13, 38)) // Rings
	{
		if (this->GetInventoryItemCount(lpObj, lpItem->m_Index, lpItem->m_Level) > 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	if (lpItem->m_Index == GET_ITEM(14, 15)) // Money
	{
#if HUNTING_LOG
		if (gUserPanel.plugin_active_[0])
		{
			lpObj->MoneyVuaNhan = lpItem->m_BuyMoney;
			lpObj->MoneyHunting += lpItem->m_BuyMoney;
		}
#endif
		gMap[lpObj->Map].ItemGive(aIndex, index);

		if (gServerInfo.m_PartyDivideZen == 1)
		{
			if (gParty.IsParty(gObj[aIndex].PartyNumber) == 1)
			{

				PARTY_INFO* lpParty = &gParty.m_PartyInfo[lpObj->PartyNumber];

				int money = lpItem->m_BuyMoney / lpParty->Count;

				for (int n = 0; n < MAX_PARTY_USER; n++)
				{
					if (OBJECT_RANGE(lpParty->Index[n]) != 0)
					{
						if (lpObj->Map == gObj[lpParty->Index[n]].Map && gObjCalcDistance(lpObj, &gObj[lpParty->Index[n]]) < MAX_PARTY_DISTANCE)
						{
							if (gObjCheckMaxMoney(lpParty->Index[n], money) == 0)
							{
								gObj[lpParty->Index[n]].Money = MAX_MONEY;

							}
							else
							{
								gObj[lpParty->Index[n]].Money += money;
							}

							pMsg.result = 0xFE;

							pMsg.ItemInfo[0] = SET_NUMBERHB(SET_NUMBERHW(gObj[lpParty->Index[n]].Money));
							pMsg.ItemInfo[1] = SET_NUMBERLB(SET_NUMBERHW(gObj[lpParty->Index[n]].Money));
							pMsg.ItemInfo[2] = SET_NUMBERHB(SET_NUMBERLW(gObj[lpParty->Index[n]].Money));
							pMsg.ItemInfo[3] = SET_NUMBERLB(SET_NUMBERLW(gObj[lpParty->Index[n]].Money));

							DataSend(lpParty->Index[n], (BYTE*)&pMsg, pMsg.header.size);
						}
					}
				}
				return;
			}
		}

		if (gObjCheckMaxMoney(aIndex, lpItem->m_BuyMoney) == 0)
		{
			lpObj->Money = MAX_MONEY;
		}
		else
		{
			lpObj->Money += lpItem->m_BuyMoney;
		}

		pMsg.result = 0xFE;

		pMsg.ItemInfo[0] = SET_NUMBERHB(SET_NUMBERHW(lpObj->Money));
		pMsg.ItemInfo[1] = SET_NUMBERLB(SET_NUMBERHW(lpObj->Money));
		pMsg.ItemInfo[2] = SET_NUMBERHB(SET_NUMBERLW(lpObj->Money));
		pMsg.ItemInfo[3] = SET_NUMBERLB(SET_NUMBERLW(lpObj->Money));

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	CItem item = (*lpItem);

	IGMU_DropNotice.PickUpNotice(lpObj, &item); // thêm mới

	if (this->InventoryInsertItemStack(lpObj, &item) != 0)
	{
		gMap[lpObj->Map].ItemGive(aIndex, index);

		pMsg.result = 0xFD;
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	pMsg.result = this->InventoryInsertItem(aIndex, item);

	if (pMsg.result == 0xFF)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	gMap[lpObj->Map].ItemGive(aIndex, index);
#if XTRarityExl

	CItem* pWHItem = &lpObj->Inventory[pMsg.result];

	// ✅ Copy item sang kho
	this->CopyItem(pWHItem, &item);

	if (item.IsItem())
	{
		for (int i = 0; i < MAX_EXC_OPTION; i++)
		{
			if (item.m_RarityExl[i] >= RARITY_NORMAL || item.m_BaseRarityRate > RARITY_NORMAL)
			{
				this->ItemRaritySaveSend(aIndex); // ✅ Gửi gói lưu về DS chứa cả RarityExl
				break;
			}
		}
	}

	// ✅ Log trạng thái Rarity sau khi insert
	LogAdd(LOG_BLUE, "[DEBUG][CGItemGetRecv] LoadRarity: %d - RarityExl sau insert Seri: %d slot %d: [%d %d %d %d %d %d], ItemRarity:%d",
		item.m_LoadRarity,item.m_Serial, pMsg.result,
		item.m_RarityExl[0], item.m_RarityExl[1], item.m_RarityExl[2],
		item.m_RarityExl[3], item.m_RarityExl[4], item.m_RarityExl[5], item.m_BaseRarityRate);
#endif
	this->ItemByteConvert(pMsg.ItemInfo, item);

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	GCPartyItemInfoSend(aIndex, &item);
#if LOCKITEM

	if (item.m_IsLockItem != 0)
	{
		gItemManager.SendStatusItemLock(lpObj, aIndex, pMsg.result);
		//LogAdd(LOG_BLUE, "[DEBUG][CGItemGetRecv] SendStatusItemLock");
	}
#endif
#if XTRarityExl
	if (item.m_RarityExl >= 0 || item.m_BaseRarityRate >= 0)
	{
		gItemManager.SendStatusItemRarity(lpObj, aIndex, pMsg.result);

		//LogAdd(LOG_BLUE, "[DEBUG][CGItemGetRecv] SendStatusItemLock");
	}
#endif
	if (item.m_IsPeriodicItem != 0)
	{
		gCashShop.GCCashShopPeriodicItemSend(aIndex, item.m_Index, pMsg.result, item.m_PeriodicItemTime);
	}

	if (BC_MAP_RANGE(lpObj->Map) != 0)
	{
		if (gBloodCastle.CheckEventItemSerial(lpObj->Map, lpItem) != 0)
		{
			gBloodCastle.GetEventItem(lpObj->Map, aIndex, lpItem);
		}
	}

	if (IT_MAP_RANGE(lpObj->Map) != 0)
	{
		if (gIllusionTemple.CheckEventItemSerial(lpObj->Map, lpItem) != 0)
		{
			gIllusionTemple.GetEventItem(lpObj->Map, aIndex, lpItem);
		}
	}
}

void CItemManager::CGItemDropRecv(PMSG_ITEM_DROP_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	PMSG_ITEM_DROP_SEND pMsg;

	pMsg.header.set(0x23, sizeof(pMsg));

	pMsg.result = 0;

	pMsg.slot = lpMsg->slot;

	if (lpObj->DieRegen != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

#if(GAMESERVER_UPDATE>=402)

	if (gDuel.GetDuelArenaBySpectator(aIndex) != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

#endif

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->slot) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	CItem* lpItem = &lpObj->Inventory[lpMsg->slot];

	if (lpItem->IsItem() == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gServerInfo.ItemLockDrop && lpItem->IsLock() == TRUE)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpItem->IsLuckyItem() != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpItem->m_IsPeriodicItem != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	//Item Lock
	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gItemMove.CheckItemMoveAllowDrop(lpItem->m_Index) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if ((lpItem->m_Index < GET_ITEM(12, 0) && lpItem->m_Level > 4) || lpItem->IsExcItem() != 0 || lpItem->IsSetItem() != 0 || lpItem->IsJewelOfHarmonyItem() != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	int DropItemIndex = gItemBagManager.DropItemByItemIndex(lpItem->m_Index, lpItem->m_Level, lpObj, lpObj->Map, lpMsg->x, lpMsg->y);

	if (DropItemIndex != 0)
	{
		if (DropItemIndex == 2)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(824));
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		if (this->runtime_action_item(lpObj, lpItem, lpMsg->slot, 0xFF) == false)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	//if (gItemBagManager.DropItemByItemIndex(lpItem->m_Index, lpItem->m_Level, lpObj, lpObj->Map, lpMsg->x, lpMsg->y) != 0)
	//{
	//	if (this->runtime_action_item(lpObj, lpItem, lpMsg->slot, 0xFF) == false)
	//	{
	//		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
	//		return;
	//	}
	//	//this->InventoryDelItem(aIndex, lpMsg->slot);
	//}
	else if (lpItem->m_Index == GET_ITEM(13, 7) && (lpItem->m_Level == 0 || lpItem->m_Level == 1)) // Siege Summon
	{
#if(GAMESERVER_TYPE==1)
		if (gMercenary.CreateMercenary(aIndex, 286 + lpItem->m_Level, lpMsg->x, lpMsg->y) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
#endif
	}
	else if (lpItem->m_Index == GET_ITEM(13, 11) && lpItem->m_Level == 1) // Life Stone
	{
#if(GAMESERVER_TYPE==1)

		if (gLifeStone.CreateLifeStone(aIndex) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);

#endif
	}
	else if (lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 1) // Starter Ring 40
	{
		if (lpObj->Level < 40)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(257));
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
		gItemBagManager.DropItemBySpecialValue(ITEM_BAG_STARTER_RING1, lpObj, lpObj->Map, lpMsg->x, lpMsg->y);
	}
	else if (lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 2) // Starter Ring 80
	{
		if (lpObj->Level < 80)
		{
			gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(258));
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
		gItemBagManager.DropItemBySpecialValue(ITEM_BAG_STARTER_RING2, lpObj, lpObj->Map, lpMsg->x, lpMsg->y);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 28)) // Lost Map
	{
		if (gKalima.CreateKalimaGate(aIndex, lpItem->m_Level, lpMsg->x, lpMsg->y) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 63)) // Width Gruel
	{
		GCFireworksSend(lpObj, lpMsg->x, lpMsg->y);
		this->InventoryDelItem(aIndex, lpMsg->slot);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 99)) // Christmas Firecracker
	{
		GCFireworksSend(lpObj, lpMsg->x, lpMsg->y);
		this->InventoryDelItem(aIndex, lpMsg->slot);
	}
	else if (gSummonScroll.CheckSummonScroll(lpItem->m_Index) != 0)
	{
		if (gSummonScroll.CreateSummonScrollMonster(aIndex, lpItem->m_Index, lpObj->Map, lpMsg->x, lpMsg->y) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
	}
	else
	{
		if (gMap[lpObj->Map].ItemDrop(lpItem->m_Index, lpItem->m_Level, lpItem->m_Durability, lpMsg->x, lpMsg->y, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_Serial, aIndex, lpItem->m_PetItemLevel, lpItem->m_PetItemExp, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus, lpItem->m_PeriodicItemTime) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
	}

	pMsg.result = 1;

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	this->UpdateInventoryViewport(aIndex, lpMsg->slot);
}

bool CItemManager::CGPkDrop(PMSG_ITEM_DROP_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return 0;
	}

	if (lpObj->DieRegen != 0)
	{
		return 0;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		return 0;
	}

#if(GAMESERVER_UPDATE>=402)

	if (gDuel.GetDuelArenaBySpectator(aIndex) != 0)
	{
		return 0;
	}

#endif

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		return 0;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->slot) == 0)
	{
		return 0;
	}

	CItem* lpItem = &lpObj->Inventory[lpMsg->slot];

	if (lpItem->IsItem() == 0)
	{
		return 0;
	}

	if (lpItem->IsLuckyItem() != 0)
	{
		return 0;
	}

	if (lpItem->m_IsPeriodicItem != 0)
	{
		return 0;
	}

	if (gServerInfo.ItemLockDrop && lpItem->IsLock() == TRUE)
	{
		LogAdd(LOG_RED, "[PkDrop] [%s][%s] Locked item cannot be dropped.", lpObj->Account, lpObj->Name);
		return 0;
	}


	if (gItemMove.CheckItemMoveAllowDrop(lpItem->m_Index) == 0)
	{
		return 0;
	}

	if (lpItem->m_Level > gServerInfo.m_PkItemDropMaxLevel)
	{
		return 0;
	}

	if (lpItem->m_Level < gServerInfo.m_PkItemDropMinLevel)
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropExecellent == 0 && lpItem->IsExcItem() != 0)
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropSocketItem == 0 && lpItem->IsSocketItem() != 0)
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropSetItem == 0 && lpItem->IsSetItem() != 0)
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropHarmony == 0 && lpItem->IsJewelOfHarmonyItem() != 0)
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropRaven == 0 && lpItem->m_Index == GET_ITEM(13, 5))
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropHorse == 0 && lpItem->m_Index == GET_ITEM(13, 4))
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropFenrir == 0 && lpItem->m_Index == GET_ITEM(13, 37))
	{
		return 0;
	}

	if (gServerInfo.m_PkItemDropSetItem == 1 && lpItem->IsSetItem() != 0 && (lpItem->Kind1 == ItemKind1::RING || lpItem->Kind1 == ItemKind1::PENDANT))
	{
		return 0;
	}

	if (lpItem->m_Index == GET_ITEM(13, 7) && (lpItem->m_Level == 0 || lpItem->m_Level == 1)) // Siege Summon
	{
		return  0;
	}
	else if (lpItem->m_Index == GET_ITEM(13, 11) && lpItem->m_Level == 1) // Life Stone
	{
		return 0;
	}
	else if (lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 1) // Starter Ring 40
	{
		return 0;
	}
	else if (lpItem->m_Index == GET_ITEM(13, 20) && lpItem->m_Level == 2) // Starter Ring 80
	{
		return 0;
	}
	else
	{
		if (gMap[lpObj->Map].ItemDrop(lpItem->m_Index, lpItem->m_Level, lpItem->m_Durability, lpMsg->x, lpMsg->y, lpItem->m_Option1, lpItem->m_Option2, lpItem->m_Option3, lpItem->m_NewOption, lpItem->m_SetOption, lpItem->m_Serial, aIndex, lpItem->m_PetItemLevel, lpItem->m_PetItemExp, lpItem->m_JewelOfHarmonyOption, lpItem->m_ItemOptionEx, lpItem->m_SocketOption, lpItem->m_SocketOptionBonus, lpItem->m_PeriodicItemTime) == 0)
		{
			return 0;
		}

		this->InventoryDelItem(aIndex, lpMsg->slot);
	}

	PMSG_ITEM_DROP_SEND pMsg;

	pMsg.header.set(0x23, sizeof(pMsg));

	pMsg.slot = lpMsg->slot;

	pMsg.result = 1;

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	this->UpdateInventoryViewport(aIndex, lpMsg->slot);

	return 1;
}

void CItemManager::CGItemMoveRecv(PMSG_ITEM_MOVE_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	//if (lpObj->Transaction == 1)
	//{
	//	// Optional: log lại để bắt cheat
	//	LogAdd(LOG_RED,"[ANTI-DUPE] ItemMove while Transaction=1 (%s)(%s)", lpObj->Account, lpObj->Name);
	//	return;
	//}

	PMSG_ITEM_MOVE_SEND pMsg;

	pMsg.header.setE(0x24, sizeof(pMsg));

	pMsg.SubCode = 0xFF;

	pMsg.Index = lpMsg->TargetSlot;

	memset(pMsg.ItemInfo, 0xFF, sizeof(pMsg.ItemInfo));

	//if (lpObj->DieRegen != 0)
	//{
	//	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
	//	return;
	//}

	if (lpObj->DieRegen != 0 || lpObj->Live == 0 || lpObj->RegenOk > 0 || lpObj->Teleport != 0 || lpObj->State != OBJECT_PLAYING)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

		return;
	}

	if (lpMsg->SourceFlag == REQUEST_EQUIPMENT_TRADE || lpMsg->TargetFlag == REQUEST_EQUIPMENT_TRADE) // Trade
	{
		if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_TRADE || lpObj->Interface.state == 0 || OBJECT_RANGE(lpObj->TargetNumber) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	if (lpMsg->SourceFlag == REQUEST_EQUIPMENT_STORAGE || lpMsg->TargetFlag == REQUEST_EQUIPMENT_STORAGE) // Warehouse
	{
		if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_WAREHOUSE || lpObj->Interface.state == 0 || lpObj->LoadWarehouse == 0 || lpObj->WarehouseLock == 1)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	if (lpMsg->SourceFlag == REQUEST_EQUIPMENT_CHAOS_MIX || (lpMsg->SourceFlag >= REQUEST_EQUIPMENT_ELPIS_MIX && lpMsg->SourceFlag <= 20) || lpMsg->TargetFlag == REQUEST_EQUIPMENT_CHAOS_MIX || (lpMsg->TargetFlag >= REQUEST_EQUIPMENT_ELPIS_MIX && lpMsg->TargetFlag <= 20)) // Chaos Box
	{
		if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_CHAOS_BOX || lpObj->ChaosLock != 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	if (lpMsg->SourceFlag == REQUEST_EQUIPMENT_MYSHOP || lpMsg->TargetFlag == REQUEST_EQUIPMENT_MYSHOP) // Personal Shop
	{
		if (lpObj->PShopOpen != 0 || lpObj->PShopTransaction != 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	if (lpMsg->SourceFlag == REQUEST_EQUIPMENT_TRAINER_MIX || lpMsg->TargetFlag == REQUEST_EQUIPMENT_TRAINER_MIX) // Trainer
	{
		if (lpObj->Interface.use == INTERFACE_NONE || lpObj->Interface.type != INTERFACE_TRAINER || lpObj->ChaosLock != 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}
	}

	switch (lpMsg->SourceFlag)
	{
	case REQUEST_EQUIPMENT_INVENTORY:
	{
		if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // -> Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToInventoryFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
			#if(XT_CustomSetItemOption)
				gXTSetItemOption.ShowNotice(lpMsg->TargetSlot, lpObj);
			#endif
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_TRADE) // -> Trade
		{
			if ((pMsg.SubCode = this->MoveItemToTradeFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Trade[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_STORAGE) // -> Warehouse
		{
			if ((pMsg.SubCode = this->MoveItemToWarehouseFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Warehouse[lpMsg->TargetSlot]);
			}
		}
		if ((lpMsg->TargetFlag == REQUEST_EQUIPMENT_CHAOS_MIX || (lpMsg->TargetFlag >= REQUEST_EQUIPMENT_TRAINER_MIX && lpMsg->TargetFlag <= 20))) // -> Chaos Box
		{
			if ((pMsg.SubCode = this->MoveItemToChaosBoxFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->ChaosBox[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_MYSHOP) // -> Personal Shop
		{
			if ((pMsg.SubCode = this->MoveItemToPersonalShopFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == 23) // Inventory -> MixExpansion Inventory
		{
#ifdef CHAOS_MACHINE_EXTENSION
			if ((pMsg.SubCode = this->MoveItemToMixExpansionFromInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->InventoryMix[lpMsg->TargetSlot]);
			}
#endif // CHAOS_MACHINE_EXTENSION
		}
	}
	break;
	case REQUEST_EQUIPMENT_TRADE:
	{
		if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // Trade -> Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToInventoryFromTrade(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_TRADE) // Trade -> Trade
		{
			if ((pMsg.SubCode = this->MoveItemToTradeFromTrade(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Trade[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == 21) // Trade -> Event Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToEventInventoryFromTrade(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
#if(GAMESERVER_UPDATE>=802)
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->EventInventory[lpMsg->TargetSlot]);
#endif
			}
		}
	}
	break;
	case REQUEST_EQUIPMENT_STORAGE:
	{
		if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // Warehouse -> Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToInventoryFromWarehouse(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_STORAGE) // Warehouse -> Warehouse
		{
			if ((pMsg.SubCode = this->MoveItemToWarehouseFromWarehouse(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Warehouse[lpMsg->TargetSlot]);
			}
		}
	}
	break;
	case REQUEST_EQUIPMENT_MYSHOP:
	{
		if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // Personal Shop -> Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToInventoryFromPersonalShop(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
		else if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_MYSHOP) // Personal Shop -> Personal Shop
		{
			if ((pMsg.SubCode = this->MoveItemToPersonalShopFromPersonalShop(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
	}
	break;
	case 21:
	{
		if (lpMsg->TargetFlag == 1) // Event Inventory -> Trade
		{
			if ((pMsg.SubCode = this->MoveItemToTradeFromEventInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
#if(GAMESERVER_UPDATE>=802)
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Trade[lpMsg->TargetSlot]);
#endif
			}
		}
		else if (lpMsg->TargetFlag == 21) // Event Inventory -> Event Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToEventInventoryFromEventInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
#if(GAMESERVER_UPDATE>=802)
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->EventInventory[lpMsg->TargetSlot]);
#endif
			}
		}
	}
	break;
	case 22:
		if (lpMsg->TargetFlag == 22) // Muun Inventory -> Muun Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToMuunInventoryFromMuunInventory(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
#if(GAMESERVER_UPDATE>=802)
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->MuunInventory[lpMsg->TargetSlot]);
#endif
			}
		}
		break;
	case 23:
	{
#ifdef CHAOS_MACHINE_EXTENSION
		if (lpMsg->SourceFlag == 23 && lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // Inventory -> MixExpansion Inventory
		{
			if ((pMsg.SubCode = this->MoveItemToInventoryFromMixExpansion(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
			{
				this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
			}
		}
#endif // CHAOS_MACHINE_EXTENSION
	}
	break;
	default:
	{
		if ((lpMsg->SourceFlag == REQUEST_EQUIPMENT_CHAOS_MIX || (lpMsg->SourceFlag >= REQUEST_EQUIPMENT_TRAINER_MIX && lpMsg->SourceFlag <= 20))) //-- Chaos Box ->
		{
			if (lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY) // Chaos Box -> Inventory
			{
				if ((pMsg.SubCode = this->MoveItemToInventoryFromChaosBox(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
				{
					this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[lpMsg->TargetSlot]);
				}
			}
			else if ((lpMsg->TargetFlag == REQUEST_EQUIPMENT_CHAOS_MIX || (lpMsg->TargetFlag >= 5 && lpMsg->TargetFlag <= 20))) // Chaos Box -> Chaos Box
			{
				if ((pMsg.SubCode = this->MoveItemToChaosBoxFromChaosBox(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot, lpMsg->TargetFlag)) != 0xFF)
				{
					this->ItemByteConvert(pMsg.ItemInfo, lpObj->ChaosBox[lpMsg->TargetSlot]);
				}
			}
		}
	}
	break;
	}

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	if (pMsg.SubCode == 0xFF && lpMsg->SourceFlag == REQUEST_EQUIPMENT_INVENTORY && lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY)
	{
		if (lpObj->Inventory[lpMsg->SourceSlot].IsItem() != 0)
		{
			this->GCItemDurSend(lpObj->Index, lpMsg->SourceSlot, (BYTE)lpObj->Inventory[lpMsg->SourceSlot].m_Durability, 0);
		}
	}

	if (pMsg.SubCode != 0xFF && lpMsg->TargetFlag == REQUEST_EQUIPMENT_INVENTORY)
	{
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsPeriodicItem != 0)
		{
			gCashShop.GCCashShopPeriodicItemSend(aIndex, lpObj->Inventory[lpMsg->TargetSlot].m_Index, lpMsg->TargetSlot, lpObj->Inventory[lpMsg->TargetSlot].m_PeriodicItemTime);
		}
	}
	if (pMsg.SubCode != 0xFF && (lpMsg->TargetFlag == 0
		|| lpMsg->TargetFlag == 1
		|| lpMsg->TargetFlag == 2
		|| lpMsg->TargetFlag == 3
		|| (lpMsg->TargetFlag >= 5 && lpMsg->TargetFlag <= 20)
		|| lpMsg->TargetFlag == 4)
		)
	{
		gItemManager.SendStatusItemLock(lpObj, aIndex, lpMsg->TargetSlot, lpMsg->TargetFlag);
#if XTRarityExl
		gItemManager.SendStatusItemRarity(lpObj, aIndex, lpMsg->TargetSlot, lpMsg->TargetFlag);
#endif
	}

#if(IGMU_CUSTOMMIXINFO)
	if (lpObj->Interface.use != 0 && lpObj->Interface.type == INTERFACE_CHAOS_BOX && pMsg.SubCode != 0xFF)
	{
		gIGMUCustomMix.GetSendInfoMix(lpObj);
	}
#endif
}

void CItemManager::CGItemUseRecv(PMSG_ITEM_USE_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	GCLifeSend(aIndex, 0xFD, (BYTE)lpObj->Life, lpObj->Shield);

	if (lpObj->DieRegen != 0)
	{
		return;
	}

	if (lpObj->Interface.use != 0 && lpObj->Interface.type != INTERFACE_SHOP)
	{
		return;
	}

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1 && lpObj->TradeDuel == 0)
	{
		return;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->SourceSlot) == 0)
	{
		return;
	}

	if (lpMsg->SourceSlot == lpMsg->TargetSlot)
	{
		return;
	}

	CItem* lpItem = &lpObj->Inventory[lpMsg->SourceSlot];

	if (lpItem->IsItem() == 0)
	{
		return;
	}

	if (!gItemManager.CheckItemInventorySpace(&gObj[aIndex], 4, 4) && gItemStack.GetCountDropStack(lpItem->m_Index) > 0)
	{
		gNotice.GCNoticeSend(aIndex, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(824));
		return;
	}
	int DropItemIndex = gItemBagManager.DropItemByItemIndex2(lpItem->m_Index, lpItem->m_Level, lpObj, lpObj->Map, lpObj->X, lpObj->Y);

	if (DropItemIndex != 0)
	{
		if (this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, 0xFF) == false)
		{
			return;
		}


		/*int DropStack = gItemStack.GetCountDropStack(lpItem->m_Index);

		if (DropStack == 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
		}
		else if (DropStack > 0)
		{
			this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, DropStack);
			return;
		}*/
	}

	if ((lpItem->m_Index >= GET_ITEM(12, 7) && lpItem->m_Index <= GET_ITEM(12, 24)) || lpItem->m_Index == GET_ITEM(12, 35) || (lpItem->m_Index >= GET_ITEM(12, 44) && lpItem->m_Index <= GET_ITEM(12, 48)) || lpItem->m_Index >= GET_ITEM(15, 0))
	{
		if (gObjectManager.CharacterUseScroll(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(12, 30)) // Bundle of Jewel of Bless
	{
		if (gObjectManager.CharacterUseJewelOfBles(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
			this->GCItemModifySend(aIndex, lpMsg->TargetSlot);
		}

#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}


	}
	else if (lpItem->m_Index == GET_ITEM(13, 15)) // Fruit
	{
		if (lpMsg->type == 0)
		{
			if (gFruit.UseFruitAddPoint(lpObj, ((lpItem->m_Level < 4) ? (3 - lpItem->m_Level) : lpItem->m_Level)) != 0)
			{
				this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
				this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
			}
		}
		else
		{
			if (gFruit.UseFruitSubPoint(lpObj, ((lpItem->m_Level < 4) ? (3 - lpItem->m_Level) : lpItem->m_Level)) != 0)
			{
				this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
				this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
			}
		}
	}
	else if (lpItem->m_Index == GET_ITEM(13, 48)) // Kalima Ticket
	{
		int k = gKalima.GetKalimaGateLevel(lpObj); // trả về 0..6, -1 nếu không hợp lệ
		if (k >= 0)
		{
			int levelForCreate = k + 1; // CreateKalimaGate chờ mức 1..7
			if (levelForCreate < 1) levelForCreate = 1;
			if (levelForCreate > MAX_KALIMA_LEVEL) levelForCreate = MAX_KALIMA_LEVEL;

			if (gKalima.CreateKalimaGate(aIndex, levelForCreate, lpObj->X, lpObj->Y) != 0)
			{
				this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
			}
		}
	}

	else if (lpItem->m_Index >= GET_ITEM(13, 54) && lpItem->m_Index <= GET_ITEM(13, 58)) // Fruit Reset
	{
		if (gFruit.UseFruitResetPoint(lpObj, (lpItem->m_Index - GET_ITEM(13, 54)), (int)(lpItem->m_Durability * 10)) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(13, 66)) // Santa Town Invitation
	{
		gObjTeleport(aIndex, 62, 223, 23);
		this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
	}
	else if (lpItem->m_Index == GET_ITEM(13, 69)) // Talisman of Resurrection
	{
		if (gObjectManager.CharacterUseTalismanOfResurrection(lpObj, lpMsg->SourceSlot) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(13, 70)) // Talisman of Mobility
	{
		if (gObjectManager.CharacterUseTalismanOfMobility(lpObj, lpMsg->SourceSlot) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if ((lpItem->m_Index >= GET_ITEM(14, 0) && lpItem->m_Index <= GET_ITEM(14, 6)) || (lpItem->m_Index >= GET_ITEM(14, 35) && lpItem->m_Index <= GET_ITEM(14, 40)) || lpItem->m_Index == GET_ITEM(14, 70) || lpItem->m_Index == GET_ITEM(14, 71) || lpItem->m_Index == GET_ITEM(14, 133))
	{
		/*if (gObjectManager.CharacterUsePotion(lpObj, lpItem) != 0)
		{
			this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
		}*/

		DWORD CurrentTick = GetTickCount();
		DWORD Delay = CurrentTick - gObj[aIndex].m_PotionTick;
		// ----
		if (Delay < (DWORD)gServerInfo.m_CheckAutoPotionHackTolerance)
		{
			return;
		}
		else
		{
			if (gObjectManager.CharacterUsePotion(lpObj, lpItem) != 0)
			{
				lpObj->m_PotionTick = GetTickCount();
				this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);

			}
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 7)) // Siege Potion
	{
		if (lpItem->m_Level == 0)
		{
			gEffectManager.AddEffect(lpObj, 0, EFFECT_BLESS_POTION, 120, 0, 0, 0, 0);
		}
		else
		{
			gEffectManager.AddEffect(lpObj, 0, EFFECT_SOUL_POTION, 60, 20, 8, 0, 0);
		}

		this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 8)) // Antidote
	{
		gEffectManager.DelEffect(lpObj, EFFECT_POISON);
		gEffectManager.DelEffect(lpObj, EFFECT_ICE);
		this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 9)) // Ale
	{
		gObjUseDrink(lpObj, lpItem->m_Level);
		this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
		this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
	}
	else if (lpItem->m_Index == GET_ITEM(14, 10)) // Town Portal Scroll
	{
		if (gObjectManager.CharacterUsePortal(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 13)) // Jewel of Bless
	{
		if (gObjectManager.CharacterUseJewelOfBles(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}

	}
	else if (lpItem->m_Index == GET_ITEM(14, 14)) // Jewel of Soul
	{
		if (gObjectManager.CharacterUseJewelOfSoul(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}

	}
	else if (lpItem->m_Index == GET_ITEM(14, 16)) // Jewel of Life
	{
	/*LogAdd(LOG_BLUE, "[JewelOfLife-Attempt] [%s][%s] Dùng Jewel of Life từ slot %d vào slot %d (Target Index: %d)",
		lpObj->Account, lpObj->Name, lpMsg->SourceSlot, lpMsg->TargetSlot,
		lpObj->Inventory[lpMsg->TargetSlot].m_Index);*/
	
	if (gObjectManager.CharacterUseJewelOfLife(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
	{
		this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
	}
	/*else
	{
		LogAdd(LOG_RED, "[JewelOfLife-Failed] [%s][%s] Dùng Jewel thất bại hoặc không đủ điều kiện (Target Index: %d)",
			lpObj->Account, lpObj->Name, lpObj->Inventory[lpMsg->TargetSlot].m_Index);
	}*/
	
#if XTRarityExl
	if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
	{
		gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
	}
#endif
	if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
	{
		gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
	}

	}
	else if (lpItem->m_Index == GET_ITEM(14, 20)) // Remedy of Love
	{
		if (lpItem->m_Level == 0)
		{
			gObjUseDrink(lpObj, 2);
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 42)) // Jewel of Harmony
	{
		if (gJewelOfHarmonyOption.AddJewelOfHarmonyOption(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 43) || lpItem->m_Index == GET_ITEM(14, 44)) // Smelting Stone
	{
		if (gJewelOfHarmonyOption.AddSmeltStoneOption(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 91)) // SU Creation Card
	{
		if (gObjectManager.CharacterUseCreationCard(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 160)) // Jewel of Extension
	{
		if (gLuckyItem.CharacterUseJewelOfExtension(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 161)) // Jewel of Elevation
	{
		if (gLuckyItem.CharacterUseJewelOfElevation(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 162)) // Inventory Expansion
	{
		if (gObjectManager.CharacterUseInventoryExpansion(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 163)) // Warehouse Expansion
	{
		if (gObjectManager.CharacterUseWarehouseExpansion(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 169)) // RF Creation Card
	{
		if (gObjectManager.CharacterUseCreationCard(lpObj, lpItem) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
		}
	}
	else if (lpItem->m_Index == GET_ITEM(14, 209)) // Tradeable Seal
	{
		if (gObjectManager.CharacterUseTradeableSeal(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->InventoryDelItem(aIndex, lpMsg->SourceSlot);
			this->GCItemDeleteSend(aIndex, lpMsg->SourceSlot, 1);
			this->GCItemModifySend(aIndex, lpMsg->TargetSlot);
		}
	}
	else if (gCustomJewel.CheckCustomJewelByItem(lpItem->m_Index) != 0)
	{
		if (gObjectManager.CharacterUseCustomJewel(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}
	}

	else if (lpItem->m_Index == GET_ITEM(14, 203)) // Jewel of Bless lock
	{
		int sourceSlot = lpMsg->SourceSlot;
		int targetSlot = lpMsg->TargetSlot;
		CItem& targetItem = lpObj->Inventory[targetSlot];
		
		/*LogAdd(LOG_BLUE, "[BlessLock] Player: %s (Index: %d) dùng Jewel of Bless Lock từ slot %d đến item slot %d (ItemIndex: %d, Serial: %u)",
			lpObj->Name, lpObj->Index, sourceSlot, targetSlot, targetItem.m_Index, targetItem.m_Serial);*/
		
		if (targetItem.IsNoUse() == 1)
		{
			//LogAdd(LOG_RED, "[BlessLock] -> BỎ QUA: Vật phẩm tại slot %d không thể sử dụng (IsNoUse == 1)", targetSlot);
			return;
		}
		
		targetItem.m_LoadLockItem = 1;
		//LogAdd(LOG_BLUE, "[BlessLock] -> Đánh dấu LoadLockItem = 1 cho slot %d", targetSlot);
		
		if (!targetItem.IsLock())
		{
			targetItem.m_IsLockItem = 1;
			//LogAdd(LOG_BLUE, "[BlessLock] -> Item chưa lock, tiến hành set m_IsLockItem = 1");
		}
		/*else
		{
			LogAdd(LOG_BLUE, "[BlessLock] -> Item đã được lock từ trước, bỏ qua gán lại");
		}*/
		
		int blessResult = gObjectManager.CharacterUseJewelOfBles(lpObj, sourceSlot, targetSlot);
		if (blessResult != 0)
		{
			//LogAdd(LOG_BLUE, "[BlessLock] -> Tăng cấp vật phẩm thành công. Gọi runtime_action_item");
			this->runtime_action_item(lpObj, lpItem, sourceSlot, targetSlot);
		}
		/*else
		{
			LogAdd(LOG_RED, "[BlessLock] -> Tăng cấp vật phẩm thất bại.");
		}*/
		
#if XTRarityExl
		if (targetItem.m_RarityExl > 0 || targetItem.m_BaseRarityRate > 0)
		{
			//LogAdd(LOG_BLUE, "[BlessLock] -> Gửi trạng thái LOCK về client cho slot %d", targetSlot);
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, targetSlot, 0);
		}
#endif

		if (targetItem.m_IsLockItem == 1 )
		{
			//LogAdd(LOG_BLUE, "[BlessLock] -> Gửi trạng thái LOCK về client cho slot %d", targetSlot);
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, targetSlot, 0);
		}

		
		
		//LogAdd(LOG_BLUE, "[BlessLock] -> Gửi LockItemSaveSend để lưu DB");
		gItemManager.LockItemSaveSend(lpObj->Index);
	}



	else if (lpItem->m_Index == GET_ITEM(14, 204)) // Jewel of soul lock
	{
		if (lpObj->Inventory[lpMsg->TargetSlot].IsNoUse() == 1)
		{
			//LogAdd(LOG_RED, "[BlessLock] -> BỎ QUA: Vật phẩm tại slot %d không thể sử dụng (IsNoUse == 1)", targetSlot);
			return;
		}

		lpObj->Inventory[lpMsg->TargetSlot].m_LoadLockItem = 1;

		if (!lpObj->Inventory[lpMsg->TargetSlot].IsLock() )
		{
			lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem = 1;
		}

		if (gObjectManager.CharacterUseJewelOfSoul(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}

#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}

		gItemManager.LockItemSaveSend(aIndex); // Save Item Lock
	}

	else if (lpItem->m_Index == GET_ITEM(14, 205)) // Jewel of life lock
	{
		if (lpObj->Inventory[lpMsg->TargetSlot].IsNoUse() == 1)
		{
			//LogAdd(LOG_RED, "[BlessLock] -> BỎ QUA: Vật phẩm tại slot %d không thể sử dụng (IsNoUse == 1)", targetSlot);
			return;
		}

		lpObj->Inventory[lpMsg->TargetSlot].m_LoadLockItem = 1;

		if (!lpObj->Inventory[lpMsg->TargetSlot].IsLock())
		{
			lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem = 1;
		}

		if (gObjectManager.CharacterUseJewelOfLife(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}

#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}

		gItemManager.LockItemSaveSend(aIndex); // Save Item Lock
	}

	else if (lpItem->m_Index == GET_ITEM(14, 206)) // Jewel of harmony lock
	{
		lpObj->Inventory[lpMsg->TargetSlot].m_LoadLockItem = 1;

		if (!lpObj->Inventory[lpMsg->TargetSlot].IsLock())
		{
			lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem = 1;
		}

		if (gJewelOfHarmonyOption.AddJewelOfHarmonyOption(lpObj, lpMsg->SourceSlot, lpMsg->TargetSlot) != 0)
		{
			this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		}

#if XTRarityExl
		if (lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl != 0 || lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate != 0)
		{
			gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}
#endif
		if (lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1)
		{
			gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
		}

		gItemManager.LockItemSaveSend(aIndex); // Save Item Lock
	}

#if XTRarityExl
	else if (lpItem->m_Index == GET_ITEM(14, 253) && lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1 || lpItem->m_Index == GET_ITEM(14, 253) && lpObj->Inventory[lpMsg->TargetSlot].m_RarityExl > 0 || lpItem->m_Index == GET_ITEM(14, 253) && lpObj->Inventory[lpMsg->TargetSlot].m_BaseRarityRate > 0) // Ngoc Lock
#else
	else if (lpItem->m_Index == GET_ITEM(14, 253) && lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem == 1) // Ngoc Lock
#endif
{

		lpObj->Inventory[lpMsg->TargetSlot].m_LoadLockItem = 1;
		lpObj->Inventory[lpMsg->TargetSlot].m_IsLockItem = 0;

		this->runtime_action_item(lpObj, lpItem, lpMsg->SourceSlot, lpMsg->TargetSlot);
		gItemManager.SendStatusItemLock(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
#if XTRarityExl
		gItemManager.SendStatusItemRarity(lpObj, lpObj->Index, lpMsg->TargetSlot, 0);
#endif
		gItemManager.LockItemSaveSend(aIndex); // Save Item Lock
	}

	else
	{
		EFFECT_INFO* lpInfo = gEffectManager.GetInfoByItem(lpItem->m_Index);

		if (lpInfo != 0)
		{
			if (gEffectManager.AddEffect(lpObj, 0, lpInfo->Index, 0, 0, 0, 0, 0) != 0)
			{
				this->DecreaseItemDur(lpObj, lpMsg->SourceSlot, 1);
			}
		}
	}
#if (XTRarityExl)
	this->ReConvertAllInventory(lpObj);
#endif
}

void CItemManager::CGItemBuyRecv(PMSG_ITEM_BUY_RECV* lpMsg, int aIndex, int ok) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	PMSG_ITEM_BUY_SEND pMsg;

	pMsg.header.set(0x32, sizeof(pMsg));

	pMsg.result = 0xFF;

	if ((GetTickCount() - lpObj->ShopDelay) < 700)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_SHOP)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (SHOP_RANGE(lpObj->TargetShopNumber) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	CItem item;

	if (gShopManager.GetItemByIndex(lpObj->TargetShopNumber, &item, lpMsg->slot) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (ok == 0 && gServerInfo.m_CustomShopMessageBox > 0)
	{

		if (gServerInfo.m_CustomShopMessageBox == 1 && (item.Coin1 > 0 || item.Coin2 > 0 || item.Coin3 > 0))
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

			PMSG_ITEM_BUY_NEW pMsg;

			pMsg.header.set(0xF3, 0xED, sizeof(pMsg));

			pMsg.slot = lpMsg->slot;

			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.header.size);
			return;
		}

		if (gServerInfo.m_CustomShopMessageBox == 2)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

			PMSG_ITEM_BUY_NEW pMsg;

			pMsg.header.set(0xF3, 0xED, sizeof(pMsg));

			pMsg.slot = lpMsg->slot;

			DataSend(aIndex, (LPBYTE)&pMsg, pMsg.header.size);
			return;
		}
	}

	int tax = (item.m_BuyMoney * gCastleSiegeSync.GetTaxRateStore(lpObj->Index)) / 100;

	DWORD value;

	int valuex;

	if (gItemStack.GetItemMaxStack(item.m_Index, item.m_Level) == 0
		|| item.Kind2 == ItemKind2::ARROW
		|| item.Kind2 == ItemKind2::BOLT
		|| item.Kind2 == ItemKind2::QUIVER)
	{
		value = (DWORD)item.m_BuyMoney;
		valuex = 1;
	}
	else
	{
		value = (DWORD)(item.m_BuyMoney * (DWORD)item.m_Durability);
		valuex = (int)item.m_Durability;
	}

	if (((DWORD)lpObj->Money) < ((item.m_BuyMoney + tax) * valuex))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(834));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if ((item.Coin1) > 0 && (lpObj->Coin1 < (item.Coin1 * valuex)))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(834));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if ((item.Coin2) > 0 && (lpObj->Coin2 < (item.Coin2 * valuex)))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(834));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (item.Coin3 > 0 && (lpObj->Coin3 < (item.Coin3 * valuex)))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(834));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (item.m_Index == GET_ITEM(13, 4) || item.m_Index == GET_ITEM(13, 5)
#ifdef PET_SYSTEM_GAIN_EXP
		|| item.Kind3 == ItemKind3::PET_GAIN_EXPERIENCE
#endif // PET_SYSTEM_GAIN_EXP
		) //Dark Horse,Dark Reaven
	{
		GDCreateItemSendLock(aIndex, 0xEB, 0, 0, item.m_Index, (BYTE)item.m_Level, (BYTE)item.m_Durability, item.m_Option1, item.m_Option2, item.m_Option3, -1, item.m_NewOption, item.m_SetOption, item.m_JewelOfHarmonyOption, item.m_ItemOptionEx, item.m_SocketOption, item.m_SocketOptionBonus, 0);

		if (item.Coin1 > 0 || item.Coin2 > 0 || item.Coin3 > 0)
		{
			GDSetCoinSend(lpObj->Index, -(item.Coin1), -(item.Coin2), -(item.Coin3), "CommonShop");
		}
		else
		{
			lpObj->Money -= item.m_BuyMoney + tax;

			GCMoneySend(aIndex, lpObj->Money);

			gCastleSiegeSync.AddTributeMoney(tax);
		}

		//gShop.GCItemValueSend(aIndex);
		gShop.GCItemValueSendInv(aIndex);

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (item.m_Index >= GET_ITEM(13, 71) && item.m_Index <= GET_ITEM(13, 75)) // Random Item
	{
		if (gMossMerchant.GambleItem(lpObj, (item.m_Index - GET_ITEM(13, 71))) == 0)
		{
			DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			return;
		}


		lpObj->Money -= item.m_BuyMoney + tax;

		GCMoneySend(aIndex, lpObj->Money);

		gCastleSiegeSync.AddTributeMoney(tax);

		gShop.GCItemValueSend(aIndex);

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}



	if (this->InventoryInsertItemStack(lpObj, &item) != 0)
	{
		if (item.Coin1 > 0 || item.Coin2 > 0 || item.Coin3 > 0)
		{
			GDSetCoinSend(lpObj->Index, -(item.Coin1 * valuex), -(item.Coin2 * valuex), -(item.Coin3 * valuex), "CommonShopBuy");
		}
		else
		{
			lpObj->Money -= value + tax;

			GCMoneySend(aIndex, lpObj->Money);

			gCastleSiegeSync.AddTributeMoney(tax);
		}
		gShop.GCItemValueSendInv(aIndex);

		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	pMsg.result = this->InventoryInsertItemBuy(aIndex, item);

	if (pMsg.result == 0xFF)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (item.Coin1 > 0 || item.Coin2 > 0 || item.Coin3 > 0)
	{
		GDSetCoinSend(lpObj->Index, -(item.Coin1 * valuex), -(item.Coin2 * valuex), -(item.Coin3 * valuex), "CommonShopBuy");
	}
	else
	{
		lpObj->Money -= value + tax;

		GCMoneySend(aIndex, lpObj->Money);

		gCastleSiegeSync.AddTributeMoney(tax);
	}

	gLog.Output(LOG_BUY_SHOP, "[%s][%s] BuyItem [Shop Number %d] slot[%d] - %s +%d [%.0f,%d,%d,%d] ex[%d] set[%d] 380[%d] oEx[%d] ho[%d] sk[%03d,%03d,%03d,%03d,%03d][%d] seri[%08X]",
		lpObj->Account,
		lpObj->Name,
		lpObj->TargetShopNumber,
		lpMsg->slot,
		gItemManager.GetItemName(item.m_Index),
		item.m_Level, item.m_Durability,
		item.m_Option1, item.m_Option2,
		item.m_Option3, item.m_NewOption,
		item.m_SetOption, item.Is380Item(),
		item.m_ItemOptionEx,
		item.m_JewelOfHarmonyOption,
		item.m_SocketOption[0],
		item.m_SocketOption[1],
		item.m_SocketOption[2],
		item.m_SocketOption[3],
		item.m_SocketOption[4],
		item.m_SocketOptionBonus,
		item.m_Serial);

	this->ItemByteConvert(pMsg.ItemInfo, item);

	gShop.GCItemValueSend(aIndex);

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::CGItemSellRecv(PMSG_ITEM_SELL_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	PMSG_ITEM_SELL_SEND pMsg;

	pMsg.header.set(0x33, sizeof(pMsg));

	pMsg.result = 0;

	pMsg.money = 0;

	if (lpObj->Interface.use == 0 || lpObj->Interface.type != INTERFACE_SHOP)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (SHOP_RANGE(lpObj->TargetShopNumber) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->slot) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	gObjFixInventoryPointer(aIndex);

	if (lpObj->Transaction == 1)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	CItem* lpItem = &lpObj->Inventory[lpMsg->slot];

	if (lpItem->IsItem() == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gServerInfo.AllowSellItemLock == 0 && lpItem->IsLock() == TRUE)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gItemMove.CheckItemMoveAllowSell(lpItem->m_Index) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	//itemLock
	if (lpObj->Lock > 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(778));
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (gServerInfo.m_TradeItemBlockSell != 0 && this->CheckItemMoveToBlock(lpObj, lpItem) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpItem->m_Index == GET_ITEM(13, 4) || lpItem->m_Index == GET_ITEM(13, 5)
#ifdef PET_SYSTEM_GAIN_EXP
		|| (lpItem->Kind3 == ItemKind3::PET_GAIN_EXPERIENCE)
#endif // PET_SYSTEM_GAIN_EXP
		) // Dark Horse,Dark Reaven
	{
		lpItem->PetValue();
	}
	else
	{
		lpItem->Value();
	}

	DWORD value;

	if (gItemStack.GetItemMaxStack(lpItem->m_Index, lpItem->m_Level) == 0
		|| lpItem->Kind2 == ItemKind2::ARROW
		|| lpItem->Kind2 == ItemKind2::BOLT
		|| lpItem->Kind2 == ItemKind2::QUIVER
		)
	{
		value = (DWORD)lpItem->m_SellMoney;
	}
	else
	{
		value = (DWORD)(lpItem->m_SellMoney * (DWORD)lpItem->m_Durability);
	}

	if (lpItem->Sell > 0)
	{
		if (lpItem->Coin1 > 0)
		{
			GDSetCoinSend(lpObj->Index, value, 0, 0, "CommonShopSell");
		}
		else if (lpItem->Coin2 > 0)
		{
			GDSetCoinSend(lpObj->Index, 0, value, 0, "CommonShopSell");
		}
		else if (lpItem->Coin3 > 0)
		{
			GDSetCoinSend(lpObj->Index, 0, 0, value, "CommonShopSell");
		}
		else
		{
			if (gObjCheckMaxMoney(aIndex, value) == 0)
			{
				lpObj->Money = MAX_MONEY;
			}
			else
			{
				lpObj->Money += value;
			}
		}
	}
	else
	{
		if (gObjCheckMaxMoney(aIndex, value) == 0)
		{
			lpObj->Money = MAX_MONEY;
		}
		else
		{
			lpObj->Money += value;
		}
	}

#if(GAMESERVER_UPDATE>=701)

	gPentagramSystem.DelAllPentagramJewelInfo(lpObj, lpItem, PENTAGRAM_JEWEL_TYPE_INVENTORY);

#endif

	CItem ritem = lpObj->Inventory[lpMsg->slot];
	gLog.Output(LOG_SELL_SHOP, "[%s][%s] SellItem [Shop Number %d] slot[%d] - %s +%d [%.0f,%d,%d,%d] ex[%d] set[%d] 380[%d] oEx[%d] ho[%d] sk[%03d,%03d,%03d,%03d,%03d][%d] seri[%08X], Value[%d]",
		lpObj->Account,
		lpObj->Name,
		lpObj->TargetShopNumber,
		lpMsg->slot,
		gItemManager.GetItemName(ritem.m_Index),
		ritem.m_Level, ritem.m_Durability,
		ritem.m_Option1, ritem.m_Option2,
		ritem.m_Option3, ritem.m_NewOption,
		ritem.m_SetOption, ritem.Is380Item(),
		ritem.m_ItemOptionEx,
		ritem.m_JewelOfHarmonyOption,
		ritem.m_SocketOption[0],
		ritem.m_SocketOption[1],
		ritem.m_SocketOption[2],
		ritem.m_SocketOption[3],
		ritem.m_SocketOption[4],
		ritem.m_SocketOptionBonus,
		ritem.m_Serial, value);

	this->InventoryDelItem(aIndex, lpMsg->slot);

	pMsg.result = 1;

	pMsg.money = lpObj->Money;

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);

	this->UpdateInventoryViewport(aIndex, lpMsg->slot);
}

void CItemManager::CGItemBreakRecv(PMSG_ITEM_REPAIR_RECV* lpMsg, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) != 0)
	{
		if (lpMsg->slot != 0xFF)
		{
			this->InventoryBreakItemStack(lpObj, &lpObj->Inventory[lpMsg->slot], lpMsg->slot);
		}
	}

}

void CItemManager::CGItemRepairRecv(PMSG_ITEM_REPAIR_RECV* lpMsg, int aIndex) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpMsg->slot != 0xFF)
	{
		if (!(lpObj->Inventory[lpMsg->slot].m_Index == GET_ITEM(13, 4) || lpObj->Inventory[lpMsg->slot].m_Index == GET_ITEM(13, 5)
#ifdef MOD_PET_EXPERIENCE
			|| lpObj->Inventory[lpMsg->slot].Kind3 == ItemKind3::PET_GAIN_EXPERIENCE
#endif // MOD_PET_EXPERIENCE
			))
		{
			if (lpObj->Interface.use == INTERFACE_TRADE)
			{
				return;
			}
		}
	}

	PMSG_ITEM_REPAIR_SEND pMsg;

	pMsg.header.set(0x34, sizeof(pMsg));

	pMsg.money = 0;


	if (lpMsg->type == 1 && lpObj->Level < 50)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	if (lpMsg->slot == 0xFF)
	{
		int MaxValue = this->GetInventoryMaxValue(lpObj);

		for (int n = 0; n < MaxValue; n++)
		{
			if (lpObj->Inventory[n].IsItem() == 0)
			{
				continue;
			}

			pMsg.money = this->RepairItem(lpObj, &lpObj->Inventory[n], n, lpMsg->type);

			if (pMsg.money != 0)
			{
				DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
			}
		}

		gObjectManager.CharacterCalcAttribute(aIndex);
		return;
	}

	if (INVENTORY_FULL_RANGE(lpMsg->slot) == 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		return;
	}

	pMsg.money = this->RepairItem(lpObj, &lpObj->Inventory[lpMsg->slot], lpMsg->slot, lpMsg->type);

	if (pMsg.money != 0)
	{
		DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
		gObjectManager.CharacterCalcAttribute(aIndex);
	}
}

void CItemManager::GCItemMoveSend(int aIndex, BYTE result, BYTE slot, BYTE* ItemInfo) // OK
{
	PMSG_ITEM_MOVE_SEND pMsg;

	pMsg.header.setE(0x24, sizeof(pMsg));

	pMsg.SubCode = result;

	pMsg.Index = slot;

	memcpy(pMsg.ItemInfo, ItemInfo, MAX_ITEM_INFO);

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::GCItemChangeSend(int aIndex, BYTE slot) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	PMSG_ITEM_CHANGE_SEND pMsg;

	pMsg.header.set(0x25, sizeof(pMsg));

	pMsg.index[0] = SET_NUMBERHB(aIndex);
	pMsg.index[1] = SET_NUMBERLB(aIndex);

	this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[slot]);

	//pMsg.ItemInfo[1] = slot * 16;
	//pMsg.ItemInfo[1] |= ((lpObj->Inventory[slot].m_Level - 1) / 2) & 0x0F;
	pMsg.slot = slot;

#if(GAMESERVER_UPDATE>=701)
	pMsg.attribute = lpObj->ElementalAttribute;
#endif
#if LOCKITEM
	if (lpObj->Inventory[slot].m_RenderColor != 0xFFFFFFFF)
	{
		DWORD rgba = lpObj->Inventory[slot].m_RenderColor;
		pMsg.ItemInfo[8] = ((rgba) & 0xff);
		pMsg.ItemInfo[9] = (((rgba) >> 8) & 0xff);
		pMsg.ItemInfo[10] = (((rgba) >> 16) & 0xff);
		pMsg.ItemInfo[11] = ((rgba) >> 24);
	}
#endif

	MsgSendV2(lpObj, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::GCItemDeleteSend(int aIndex, BYTE slot, BYTE flag) // OK
{
	PMSG_ITEM_DELETE_SEND pMsg;

	pMsg.header.set(0x28, sizeof(pMsg));

	pMsg.slot = slot;

	pMsg.flag = flag;

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::GCItemDurSend(int aIndex, BYTE slot, BYTE dur, BYTE flag) // OK
{
	PMSG_ITEM_DUR_SEND pMsg;

	pMsg.header.set(0x2A, sizeof(pMsg));

	pMsg.slot = slot;

	pMsg.dur = dur;

	pMsg.flag = flag;

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::GCItemListSend(int aIndex, bool SendTime) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	BYTE send[4096];

	PMSG_ITEM_LIST_SEND pMsg;

	pMsg.header.setE(0xF3, 0x10, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;

	PMSG_ITEM_LIST info;

	for (int n = 0; n < INVENTORY_SIZE; n++)
	{
		CItem* lpItem = &lpObj->Inventory[n];

		if (lpItem->IsItem() != 0 && lpItem->m_ItemExist != 0)
		{
			info.slot = n;

			this->ItemByteConvert(info.ItemInfo, lpObj->Inventory[n]);

#if (XTRarityExl)
			this->SendStatusItemRarity(lpObj, aIndex, n, 0);
			LogAdd(LOG_BLUE, "SendStatusItemRarity GCItemListSend");
#endif

			if ((size + sizeof(info)) <= sizeof(send))
			{
				memcpy(&send[size], &info, sizeof(info));
				size += sizeof(info);
				pMsg.count++;
			}
		}
	}


	//LogAdd(LOG_BLUE, "[GCItemListSend][count: %d][Size: %d][data1: %d][data2: %d]", pMsg.count, size, sizeof(PMSG_ITEM_LIST_SEND), sizeof(PMSG_ITEM_LIST));

	pMsg.header.SetSize(size);
	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(aIndex, send, size);

	if (SendTime)
	{
		for (int n = 0; n < INVENTORY_SIZE; n++)
		{
			CItem* lpItem = &lpObj->Inventory[n];

			if (lpItem->IsItem() != 0 && lpItem->m_ItemExist != 0 && lpItem->m_IsPeriodicItem != 0)
			{
				gCashShop.GCCashShopPeriodicItemSend(aIndex, lpItem->m_Index, n, lpItem->m_PeriodicItemTime);
			}
		}
	}
}

void CItemManager::GCItemEquipmentSend(int aIndex) // OK
{
	PMSG_ITEM_EQUIPMENT_SEND pMsg;

	pMsg.header.set(0xF3, 0x13, sizeof(pMsg));

	pMsg.index[0] = SET_NUMBERHB(aIndex);

	pMsg.index[1] = SET_NUMBERLB(aIndex);

	memcpy(pMsg.Equipment, gObj[aIndex].CharSet, (sizeof(DWORD) * EQUIPMENT_NEW_LENGTH));

	MsgSendV2(&gObj[aIndex], (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::GCItemModifySend(int aIndex, BYTE slot) // OK
{
	LPOBJ lpObj = &gObj[aIndex];

	if (lpObj->Inventory[slot].IsItem() == 0)
	{
		return;
	}

	PMSG_ITEM_MODIFY_SEND pMsg;

	pMsg.header.set(0xF3, 0x14, sizeof(pMsg));

	pMsg.slot = slot;

	this->ItemByteConvert(pMsg.ItemInfo, lpObj->Inventory[slot]);

	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::CGItemBuyConfirmRecv(PMSG_ITEM_BUY_NEW* lpMsg, int aIndex) // OK
{
	PMSG_ITEM_BUY_RECV pMsg;

	pMsg.header.set(0x32, sizeof(pMsg));

	pMsg.slot = lpMsg->slot;

	CGItemBuyRecv(&pMsg, aIndex, 1);
}

bool CItemManager::ChaosBoxHasItem(LPOBJ lpObj) // OK
{
	for (int n = 0; n < CHAOS_BOX_SIZE; n++)
	{
		if (lpObj->ChaosBox[n].IsItem() != 0)
		{
			return 1;
		}
	}
	return 0;
}

bool CItemManager::TradeHasItem(LPOBJ lpObj) // OK
{
	for (int n = 0; n < TRADE_SIZE; n++)
	{
		if (lpObj->Trade[n].IsItem() != 0)
		{
			return 1;
		}
	}
	return 0;
}

int CItemManager::GetInventoryItemSpace(LPOBJ lpObj, int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return 0;
	}

	int MaxY = (this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE) / 8;
	int count = 0;
	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (lpObj->InventoryMap[((y * 8) + x)] == 0xFF)
			{
				if (this->InventoryRectCheck(lpObj->Index, x, y, ItemInfo.Width, ItemInfo.Height) != 0xFF)
				{
					count++;
				}
			}
		}
	}

	return count;
}


void CItemManager::CGItemPostChatRecv(PMSG_ITEM_BUY_RECV* lpMsg, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];

	if (gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if (lpObj->Inventory[lpMsg->slot].IsItem() == 0)
	{
		return;
	}

	PHEADER_DEFAULT_SUBCODE_CHAT_ITEM pMsg;

	pMsg.header.set(0xF3, 0x15, sizeof(pMsg));

	memcpy(pMsg.ID, lpObj->Name, sizeof(pMsg.ID));

	//CItem* pInvItem = &gObj[aIndex].Inventory[lpMsg->slot];

	this->ItemByteConvert(pMsg.Item, lpObj->Inventory[lpMsg->slot]);

	pMsg._RenderColor = lpObj->Inventory[lpMsg->slot].m_RenderColor;

	pMsg.isLock = lpObj->Inventory[lpMsg->slot].m_IsLockItem;

#if (XTRarityExl)
	for (int i = 0; i < MAX_SPECIAL; ++i)
	{
		pMsg.m_BaseRarityRate = lpObj->Inventory[lpMsg->slot].m_BaseRarityRate;

		if (i < MAX_EXC_OPTION) // chỉ những dòng exl có Rarity thực
		{
			int rarity = lpObj->Inventory[lpMsg->slot].m_RarityExl[i];
			if (rarity < 0 || rarity >= MAX_RARITY_TYPE)
			{
				LogAdd(LOG_RED, "[CGItemPostChatRecv] Cảnh báo: rarity bất thường (%d) ở slot %d", rarity, lpMsg->slot);
			}
			pMsg.m_RarityExl[i] = rarity;
		}
		else
		{
			pMsg.m_RarityExl[i] = 0; // các dòng không phải exl => không có rarity
		}

		pMsg.m_SpecialIndex[i] = lpObj->Inventory[lpMsg->slot].m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
		pMsg.m_SpecialValue[i] = lpObj->Inventory[lpMsg->slot].m_SpecialValue[SPECIAL_EXCELLENT1 + i];
	}
#endif

	DataSendAll((BYTE*)&pMsg, pMsg.header.size);
}


#if XTRarityExl
void CItemManager::ReConvertAllWareHouse(LPOBJ lpObj)
{
	for (int i = 0; i < WAREHOUSE_SIZE; ++i)
	{
		CItem* pItem = &lpObj->Warehouse[i];

		if (pItem->IsItem() == 0)
			continue;

		// Nếu không có dòng EXL nào → bỏ qua
		if ((pItem->m_NewOption & 0x3F) == 0)
			continue;

		BYTE tempRarity[MAX_SPECIAL];
		bool isDefaultRarity = false;

		for (int x = 0; x < MAX_SPECIAL; ++x)
		{
			if (pItem->m_RarityExl[x] >= 0 && pItem->m_RarityExl[x] < MAX_RARITY_TYPE)
			{
				tempRarity[x] = pItem->m_RarityExl[x];
			}
			else
			{
				tempRarity[x] = RARITY_NORMAL;
				isDefaultRarity = true;
			}
		}

		/*LogAdd(LOG_BLUE, "[ReConvertAllWareHouse] LoadRarity: %d , Slot:%d Seri:%d RarityExl:%d,%d,%d,%d,%d,%d%s",
			i, pItem->m_LoadRarity, pItem->m_Serial,
			tempRarity[0], tempRarity[1], tempRarity[2],
			tempRarity[3], tempRarity[4], tempRarity[5],
			(isDefaultRarity ? " [Defaulted]" : ""));*/
	}
}

void CItemManager::ReConvertAllInventory(LPOBJ lpObj)
{
	for (int i = 0; i < INVENTORY_FULL_SIZE; ++i)
	{
		CItem* pItem = &lpObj->Inventory[i];

		if (!pItem->IsItem())
			continue;

		if ((pItem->m_NewOption & 0x3F) == 0)
			continue;

		BYTE tempRarity[MAX_SPECIAL];
		bool isDefaultRarity = false;
		bool needConvert = false;

		for (int x = 0; x < MAX_SPECIAL; ++x)
		{
			if (pItem->m_RarityExl[x] >= 0 && pItem->m_RarityExl[x] < MAX_RARITY_TYPE)
			{
				tempRarity[x] = pItem->m_RarityExl[x];
				if (pItem->m_SpecialValue[x] == 0 && tempRarity[x] > 0) // chưa được scale
					needConvert = true;
			}
			else
			{
				tempRarity[x] = RARITY_NORMAL;
				isDefaultRarity = true;
				needConvert = true;
			}
		}

		/*LogAdd(LOG_BLUE, "[RarityAllInventory] LoadRarity: %d, Slot:%d Seri:%d RarityExl:%d,%d,%d,%d,%d,%d%s",
			pItem->m_LoadRarity, i, pItem->m_Serial,
			tempRarity[0], tempRarity[1], tempRarity[2],
			tempRarity[3], tempRarity[4], tempRarity[5],
			(isDefaultRarity ? " [Defaulted]" : ""));*/
	}
}

void CItemManager::RecalculateRarityOptions(LPOBJ lpObj)
{
	bool recalcOption = false;

	// Các slot đang mặc trên người (bao gồm cả Expanded Inventory nếu có)
	int inv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 237, 238, 239, 240, 241, 242, -1 };

	for (int i = 0; inv[i] != -1; ++i)
	{
		CItem* pItem = &lpObj->Inventory[inv[i]];

		if (pItem->IsItem() == 0)
			continue;

		// Nếu không có dòng exl nào → bỏ qua
		if ((pItem->m_NewOption & 0x3F) == 0)
			continue;

		BYTE tempRarity[MAX_SPECIAL];
		bool isDefaultRarity = false;

		for (int x = 0; x < MAX_SPECIAL; ++x)
		{
			if (pItem->m_RarityExl[x] >= 0 && pItem->m_RarityExl[x] < MAX_RARITY_TYPE)
			{
				tempRarity[x] = pItem->m_RarityExl[x];
			}
			else
			{
				tempRarity[x] = RARITY_NORMAL;
				isDefaultRarity = true;
			}
		}


		recalcOption = true;

		/*LogAdd(LOG_RED, "[RecalculateRarityOptions] LoadRarity: %d, Slot:%d Seri:%d Rarity:%d,%d,%d,%d,%d,%d%s",
			inv[i], pItem->m_LoadRarity, pItem->m_Serial,
			tempRarity[0], tempRarity[1], tempRarity[2],
			tempRarity[3], tempRarity[4], tempRarity[5],
			(isDefaultRarity ? " [Defaulted]" : ""));*/
	}

	if (recalcOption)
	{
		gItemOption.CalcItemCommonOption(lpObj, true); // tính lại tổng chỉ số
		gObjectManager.CharacterCalcAttribute(lpObj->Index);
	}
}

void CItemManager::ItemRaritySaveSend(int aIndex) // OK save char -> save luôn item
{
#if(GAMESERVER_UPDATE>=501)

	LPOBJ lpObj = &gObj[aIndex];
	BYTE send[4096];
	RARITY_ITEM_SAVE_SEND pMsg;

	pMsg.header.set(0xD7, 0x03, 0);
	int size = sizeof(pMsg);

	pMsg.index = aIndex;
	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));
	pMsg.count = 0;

	for (int n = 0; n < INVENTORY_SIZE; n++)
	{
		if (lpObj->Inventory[n].IsItem() == 0)
			continue;

		bool isNeedSave = false;

		// Check nếu có rarity thì cũng cần lưu
#if (XTRarityExl)
		for (int i = 0; i < MAX_EXC_OPTION; ++i)
		{
			if (lpObj->Inventory[n].m_RarityExl[i] >= RARITY_NORMAL)
			{
				isNeedSave = true;
				break;
			}
		}
#endif

		if (!isNeedSave && lpObj->Inventory[n].m_LoadRarity == 0)
			continue;

		if (lpObj->Inventory[n].m_Serial == 0)
		{
			//LogAdd(LOG_RED, "[ItemRaritySaveSend] BỎ QUA ITEM VÌ SERIAL = 0 (Slot: %d | Index: %d)", n, lpObj->Inventory[n].m_Index);
			continue;
		}


		RARITY_ITEM_SAVE info;

		info.serial = lpObj->Inventory[n].m_Serial;
		info.m_BaseRarityRate = lpObj->Inventory[n].m_BaseRarityRate;

#if (XTRarityExl)
		for (int i = 0; i < MAX_EXC_OPTION; ++i)
		{
			info.m_RarityExl[i] = lpObj->Inventory[n].m_RarityExl[i];
		}
#endif
		LogAdd(LOG_BLUE, "[ItemRaritySaveSend] Gửi item serial: %d | LoadRarity: %d| Rarity: [%d %d %d %d %d %d], Base: %d",
			info.serial, lpObj->Inventory[n].m_LoadRarity,
			info.m_RarityExl[0], info.m_RarityExl[1], info.m_RarityExl[2],
			info.m_RarityExl[3], info.m_RarityExl[4], info.m_RarityExl[5], info.m_BaseRarityRate);


		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.count++;
	}

	if (pMsg.count > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}


#endif
}

void CItemManager::ItemRarityRecv(RARITY_ITEM_RECV_DATA* lpMsg) // OK
{
#if(GAMESERVER_UPDATE>=501)

	if (gObjIsAccountValid(lpMsg->index, lpMsg->account) == 0)
	{
		LogAdd(LOG_RED, "[DGCashShopPeriodicItemRecv] Invalid Account [%d](%s)", lpMsg->index, lpMsg->account);
		CloseClient(lpMsg->index);
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->index];

	bool needRecalc = false;
	bool needRecalcWarehouse = false;



	if (lpMsg->Type == 0)
	{
		for (int n = 0; n < lpMsg->count; n++)
		{
			RARITY_ITEM_RECV_STUCT* lpInfo = (RARITY_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(RARITY_ITEM_RECV_DATA) + (sizeof(RARITY_ITEM_RECV_STUCT) * n));

			LogAdd(LOG_BLUE, "[ItemLockRecv Inventory] Trước khi gọi Convert LoadRarity: %d TYPE:%d SLOT:%d SERIAL:%d RARITY: [%d,%d,%d,%d,%d,%d], Base: %d",
				lpObj->Inventory[lpInfo->slot].m_LoadRarity, lpMsg->Type, lpInfo->slot, lpInfo->serial,
				lpInfo->m_RarityExl[0], lpInfo->m_RarityExl[1], lpInfo->m_RarityExl[2],
				lpInfo->m_RarityExl[3], lpInfo->m_RarityExl[4], lpInfo->m_RarityExl[5], lpInfo->m_BaseRarityRate);

			if (lpObj->Inventory[lpInfo->slot].m_Serial == 0)
			{
				LogAdd(LOG_RED, "[BUG Inventory] Trying to send ItemLock for item with serial 0 in slot %d", lpInfo->slot);
				return;
			}

			if (INVENTORY_RANGE(lpInfo->slot) == 0)
			{
				continue;
			}


			if (lpObj->Inventory[lpInfo->slot].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->Inventory[lpInfo->slot].m_Serial != lpInfo->serial)
			{
				continue;
			}

#if (XTRarityExl)
			// update base rarity item
			lpObj->Inventory[lpInfo->slot].m_BaseRarityRate = lpInfo->m_BaseRarityRate;

			for (int i = 0; i < MAX_SPECIAL; ++i)
			{
				int rarity = lpInfo->m_RarityExl[i];

				if (i < MAX_EXC_OPTION && rarity >= 0 && rarity < MAX_RARITY_TYPE)
				{
					lpObj->Inventory[lpInfo->slot].m_RarityExl[i] = rarity;
				}
				else
				{
					lpObj->Inventory[lpInfo->slot].m_RarityExl[i] = RARITY_NORMAL;
				}
			}

			lpObj->Inventory[lpInfo->slot].m_LoadRarity = 1;
			needRecalc = true;
#endif
		}
#if (XTRarityExl)
		if (needRecalc)
		{
			this->ReConvertAllInventory(lpObj);
			this->RecalculateRarityOptions(lpObj);

			// ✅ Gửi lại client sau khi đã có SpecialValue mới
			for (int n = 0; n < lpMsg->count; n++)
			{
				LOCK_ITEM_RECV_STUCT* lpInfo = (LOCK_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(LOCK_ITEM_RECV_DATA) + (sizeof(LOCK_ITEM_RECV_STUCT) * n));

				if (INVENTORY_RANGE(lpInfo->slot) == 0)
					continue;

				CItem* pItem = &lpObj->Inventory[lpInfo->slot];

				if (pItem->IsItem() == 0)
					continue;

				// ✅ Gọi lại Convert để áp dụng chỉ số SpecialValue theo Rarity
				this->SafeConvertWithRarity(pItem,
					pItem->m_Index,
					pItem->m_Option1,
					pItem->m_Option2,
					pItem->m_Option3,
					pItem->m_NewOption,
					pItem->m_SetOption,
					pItem->m_JewelOfHarmonyOption,
					pItem->m_ItemOptionEx,
					pItem->m_SocketOption,
					pItem->m_SocketOptionBonus
				);

				// Gửi lại client item đã convert
				SendStatusItemRarity(lpObj, lpObj->Index, lpInfo->slot, 0);

					LogAdd(LOG_BLUE, "[ItemLockRecv] [Inventory] sau khi convert LoadRarity: %d |Slot:%d |Index:%d |Serial:%d |Special:%d | Value:%d | -> Converted With Rarity: [%d,%d,%d,%d,%d,%d], Base: %d",
						pItem->m_LoadRarity, lpInfo->slot, pItem->m_Index, pItem->m_Serial, pItem->m_SpecialIndex[n], pItem->m_SpecialValue[n],
						pItem->m_RarityExl[0], pItem->m_RarityExl[1], pItem->m_RarityExl[2],
						pItem->m_RarityExl[3], pItem->m_RarityExl[4], pItem->m_RarityExl[5], pItem->m_BaseRarityRate);

			}


		}
#endif

	}
	if (lpMsg->Type == 1)
	{
		for (int n = 0; n < lpMsg->count; n++)
		{
			RARITY_ITEM_RECV_STUCT* lpInfo = (RARITY_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(RARITY_ITEM_RECV_DATA) + (sizeof(RARITY_ITEM_RECV_STUCT) * n));

			LogAdd(LOG_BLUE, "[ItemLockRecv Warehouse] Trước khi gọi Convert LoadRarity: %d TYPE:%d SLOT:%d SERIAL:%d RARITY: [%d,%d,%d,%d,%d,%d], Base: %d",
				lpObj->Warehouse[lpInfo->slot].m_LoadRarity, lpMsg->Type, lpInfo->slot, lpInfo->serial,
				lpInfo->m_RarityExl[0], lpInfo->m_RarityExl[1], lpInfo->m_RarityExl[2],
				lpInfo->m_RarityExl[3], lpInfo->m_RarityExl[4], lpInfo->m_RarityExl[5], lpInfo->m_BaseRarityRate);


			if (lpObj->Warehouse[lpInfo->slot].m_Serial == 0)
			{
				LogAdd(LOG_RED, "[BUG Warehouse] Trying to send ItemLock for item with serial 0 in slot %d", lpInfo->slot);
				return;
			}

			if (WAREHOUSE_RANGE(lpInfo->slot) == 0)
			{
				continue;
			}

			//if (lpInfo->Lock == 0)
			//{
			//	//LogAdd(LOG_RED, "[BUG Warehouse] Trying to send ItemLock Lock slot %d %d", lpInfo->slot, lpInfo->Lock);
			//	continue;
			//}

			if (lpObj->Warehouse[lpInfo->slot].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->Warehouse[lpInfo->slot].m_Serial != lpInfo->serial)
			{
				continue;
			}
#if (XTRarityExl)

			// update base rarity item
			lpObj->Warehouse[lpInfo->slot].m_BaseRarityRate = lpInfo->m_BaseRarityRate;

			for (int i = 0; i < MAX_SPECIAL; ++i)
			{
				int rarity = lpInfo->m_RarityExl[i];

				if (i < MAX_EXC_OPTION && rarity >= 0 && rarity < MAX_RARITY_TYPE)
				{
					lpObj->Warehouse[lpInfo->slot].m_RarityExl[i] = rarity;
				}
				else
				{
					lpObj->Warehouse[lpInfo->slot].m_RarityExl[i] = RARITY_NORMAL;
				}
			}

			lpObj->Warehouse[lpInfo->slot].m_LoadRarity = 1;

			needRecalcWarehouse = true;
#endif
		}
#if (XTRarityExl)
		if (needRecalcWarehouse)
		{
			this->ReConvertAllWareHouse(lpObj);

			// ✅ Gửi lại client sau khi đã có SpecialValue mới
			for (int n = 0; n < lpMsg->count; n++)
			{
				RARITY_ITEM_RECV_STUCT* lpInfo = (RARITY_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(RARITY_ITEM_RECV_DATA) + (sizeof(RARITY_ITEM_RECV_STUCT) * n));

				if (INVENTORY_RANGE(lpInfo->slot) == 0)
					continue;

				CItem* pItem = &lpObj->Warehouse[lpInfo->slot];

				if (pItem->IsItem() == 0)
					continue;

				// ✅ Gọi lại Convert để áp dụng chỉ số SpecialValue theo Rarity
				this->SafeConvertWithRarity(pItem,
					pItem->m_Index,
					pItem->m_Option1,
					pItem->m_Option2,
					pItem->m_Option3,
					pItem->m_NewOption,
					pItem->m_SetOption,
					pItem->m_JewelOfHarmonyOption,
					pItem->m_ItemOptionEx,
					pItem->m_SocketOption,
					pItem->m_SocketOptionBonus
				);

				// Gửi lại client item đã convert
				SendStatusItemRarity(lpObj, lpObj->Index, lpInfo->slot, 2);

				LogAdd(LOG_BLUE, "[ItemLockRecv] [Warehouse] sau khi convert Slot:%d Index:%d Serial:%d LoadRarity: %d -> Converted With Rarity: [%d,%d,%d,%d,%d,%d], Base: %d",
					lpInfo->slot, pItem->m_Index, pItem->m_Serial, pItem->m_LoadRarity,
					pItem->m_RarityExl[0], pItem->m_RarityExl[1], pItem->m_RarityExl[2],
					pItem->m_RarityExl[3], pItem->m_RarityExl[4], pItem->m_RarityExl[5], pItem->m_BaseRarityRate);
			}

		}
#endif
#endif

	}
}

void CItemManager::RarityItemSend(int aIndex, int Type) // load info char -> send yc lay status lock
{
#if(GAMESERVER_UPDATE>=501)

	if (gObjIsAccountValid(aIndex, gObj[aIndex].Account) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE send[4096];

	RARITY_ITEM_SAVE_SEND pMsg;

	pMsg.header.set(0xD7, 0x04, 0);

	int size = sizeof(pMsg);

	pMsg.index = aIndex;

	pMsg.Type = Type;

	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));

	pMsg.count = 0;

	RARITY_ITEM_SAVE2 info;
	if (Type == 0)
	{
		for (int n = 0; n < INVENTORY_SIZE; n++)
		{
			CItem* lpItem = &lpObj->Inventory[n];

			if (lpItem->m_RarityExl[0] != 0 || lpItem->m_RarityExl[1] != 0 || lpItem->m_RarityExl[2] != 0
				|| lpItem->m_RarityExl[3] != 0 || lpItem->m_RarityExl[4] != 0 || lpItem->m_RarityExl[5] != 0)
			{
				LogAdd(LOG_RED, "[RarityItemSend Inventory][WARN] Trước khi gửi đã bị mất Rarity: Seri %d", lpItem->m_Serial);
			}

			if (lpItem->m_BaseRarityRate != 0)
			{
				LogAdd(LOG_RED, "[RarityItemSend Warehouse][WARN] Trước khi gửi đã bị mất BaseRarityRate: Seri %d", lpItem->m_Serial);
			}

			if (lpItem->IsItem() == 0)
			{
				continue;
			}

			if (lpItem->m_Serial == 0)
			{
				continue;
			}

			info.slot = n;

			info.serial = lpItem->m_Serial;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);

			pMsg.count++;

#if XTRarityExl
			ITEM_LOCK_QUEUE data;
			data.aIndex = aIndex;
			data.slot = n;
			data.tick = GetTickCount();
			this->m_ItemLockQueue.push_back(data);
			//LogAdd(LOG_RED, "[ITEM_LOCK_QUEUE Inventory]");
#endif
		}

	}
	else if (Type == 1)
	{
		for (int n = 0; n < WAREHOUSE_SIZE; n++)
		{
			CItem* lpItem = &lpObj->Warehouse[n];

			if (lpItem->m_RarityExl[0] != 0 || lpItem->m_RarityExl[1] != 0 || lpItem->m_RarityExl[2] != 0
				|| lpItem->m_RarityExl[3] != 0 || lpItem->m_RarityExl[4] != 0 || lpItem->m_RarityExl[5] != 0 || lpItem->m_BaseRarityRate != 0)
			{
				LogAdd(LOG_RED, "[RarityItemSend Warehouse][WARN] Trước khi gửi đã bị mất Rarity: Seri %d", lpItem->m_Serial);
			}

			if (lpItem->m_BaseRarityRate != 0)
			{
				LogAdd(LOG_RED, "[RarityItemSend Warehouse][WARN] Trước khi gửi đã bị mất BaseRarityRate: Seri %d", lpItem->m_Serial);
			}

			if (lpItem->IsItem() == 0)
			{
				continue;
			}

			if (lpItem->m_Serial)
			{
				info.slot = n;
				info.serial = lpItem->m_Serial;

				memcpy(&send[size], &info, sizeof(info));
				size += sizeof(info);
				pMsg.count++;

#if XTRarityExl
				ITEM_LOCK_QUEUE data;
				data.aIndex = aIndex;
				data.slot = n;
				data.tick = GetTickCount();
				this->m_ItemLockQueue.push_back(data);

				//LogAdd(LOG_RED, "[ITEM_LOCK_QUEUE Warehouse]");
#endif
			}
		}
	}
	if (pMsg.count > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);

		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}
#endif
}

void CItemManager::SendStatusItemRarity(LPOBJ lpObj, int aIndex, int slot, BYTE type) // OK
{
	if (((type == 0 || type == 4) && lpObj->Inventory[slot].IsItem() == 0)
		|| ((type == 1 || type == 23) && lpObj->Trade[slot].IsItem() == 0)
		|| (type == 2 && lpObj->Warehouse[slot].IsItem() == 0)
		|| ((type == 3 || (type >= 5 && type <= 20)) && lpObj->ChaosBox[slot].IsItem() == 0))
	{
		return;
	}

	RARITY_ITEM_SEND_CLIENT pMsg;
	pMsg.header.set(0xD2, 0x18, sizeof(pMsg));
	pMsg.type = type;
	pMsg.slot = slot;

	if (type == 0 || type == 4)
	{
		CItem* pItem = &lpObj->Inventory[slot];

		
		//send client ItemRarity
		pMsg.m_BaseRarityRate = pItem->m_BaseRarityRate;

		for (int i = 0; i < MAX_SPECIAL; ++i)
		{
			// Exl dòng 0~5: có rarity
			if (i < MAX_EXC_OPTION)
			{
				int rarity = pItem->m_RarityExl[i];
				if (rarity < 0 || rarity >= MAX_RARITY_TYPE)
				{
					LogAdd(LOG_RED, "[SendStatusItemRarity][Inventory] Cảnh báo: rarity bất thường (%d) ở slot %d type %d", rarity, slot, type);
				}
				pMsg.m_RarityExl[i] = rarity;

				
			}
			else
			{
				pMsg.m_RarityExl[i] = 0;
			}

			pMsg.m_SpecialIndex[i] = pItem->m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
			pMsg.m_SpecialValue[i] = pItem->m_SpecialValue[SPECIAL_EXCELLENT1 + i];

			LogAdd(LOG_BLUE, "[SendStatusItemLock][%d] SpecialIndex: %d | SpecialValue: %d | Rarity: %d | ItemRarity: %d",
				i,
				pMsg.m_SpecialIndex[i],
				pMsg.m_SpecialValue[i],
				pMsg.m_RarityExl[i],
				pMsg.m_BaseRarityRate);
		}

		LogAdd(LOG_BLUE, "[SendStatusItemLock][Inventory][Inventory] Gửi đầy đủ [%d dòng] RarityExl cho Slot:%d Type:%d Serial:%d , ItemRarity: %d", MAX_SPECIAL, slot, type, pItem->m_Serial, pItem->m_BaseRarityRate);


	}
	else if (type == 1 || type == 23)
	{
		CItem* pItem = &lpObj->Trade[slot];

		//send client ItemRarity
		pMsg.m_BaseRarityRate = pItem->m_BaseRarityRate;

		for (int i = 0; i < MAX_SPECIAL; ++i)
		{
			// Exl dòng 0~5: có rarity
			if (i < MAX_EXC_OPTION)
			{
				int rarity = pItem->m_RarityExl[i];
				if (rarity < 0 || rarity >= MAX_RARITY_TYPE)
				{
					LogAdd(LOG_RED, "[SendStatusItemRarity][Trade] Cảnh báo: rarity bất thường (%d) ở slot %d type %d", rarity, slot, type);
				}
				pMsg.m_RarityExl[i] = rarity;
				

			}
			else
			{
				pMsg.m_RarityExl[i] = 0;
			}

			pMsg.m_SpecialIndex[i] = pItem->m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
			pMsg.m_SpecialValue[i] = pItem->m_SpecialValue[SPECIAL_EXCELLENT1 + i];
		}

		LogAdd(LOG_BLUE, "[SendStatusItemLock][Trade] Gửi đầy đủ [%d dòng] RarityExl cho Slot:%d Type:%d Serial:%d , ItemRarity: %d", MAX_SPECIAL, slot, type, pItem->m_Serial, pItem->m_BaseRarityRate);

	}
	else if (type == 2)
	{
		CItem* pItem = &lpObj->Warehouse[slot];

	
		//send client ItemRarity
		pMsg.m_BaseRarityRate = pItem->m_BaseRarityRate;

		for (int i = 0; i < MAX_SPECIAL; ++i)
		{
			// Exl dòng 0~5: có rarity
			if (i < MAX_EXC_OPTION)
			{
				int rarity = pItem->m_RarityExl[i];
				if (rarity < 0 || rarity >= MAX_RARITY_TYPE)
				{
					LogAdd(LOG_RED, "[SendStatusItemRarity][Warehouse] Cảnh báo: rarity bất thường (%d) ở slot %d type %d", rarity, slot, type);
				}
				pMsg.m_RarityExl[i] = rarity;

				
			}
			else
			{
				pMsg.m_RarityExl[i] = 0;
			}

			pMsg.m_SpecialIndex[i] = pItem->m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
			pMsg.m_SpecialValue[i] = pItem->m_SpecialValue[SPECIAL_EXCELLENT1 + i];
		}
		LogAdd(LOG_BLUE, "[SendStatusItemLock][Warehouse] Gửi đầy đủ [%d dòng] RarityExl cho Slot:%d Type:%d Serial:%d , ItemRarity: %d", MAX_SPECIAL, slot, type, pItem->m_Serial, pItem->m_BaseRarityRate);


	}
	else if (type == 3 || (type >= 5 && type <= 20))
	{
		CItem* pItem = &lpObj->ChaosBox[slot];

		//send client ItemRarity
		pMsg.m_BaseRarityRate = pItem->m_BaseRarityRate;

		for (int i = 0; i < MAX_SPECIAL; ++i)
		{
			// Exl dòng 0~5: có rarity
			if (i < MAX_EXC_OPTION)
			{
				int rarity = pItem->m_RarityExl[i];
				if (rarity < 0 || rarity >= MAX_RARITY_TYPE)
				{
					LogAdd(LOG_RED, "[SendStatusItemRarity][ChaosBox] Cảnh báo: rarity bất thường (%d) ở slot %d type %d", rarity, slot, type);
				}
				pMsg.m_RarityExl[i] = rarity;

				
			}
			else
			{
				pMsg.m_RarityExl[i] = 0;
			}

			pMsg.m_SpecialIndex[i] = pItem->m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
			pMsg.m_SpecialValue[i] = pItem->m_SpecialValue[SPECIAL_EXCELLENT1 + i];
		}
		LogAdd(LOG_BLUE, "[SendStatusItemLock][ChaosBox] Gửi đầy đủ [%d dòng] RarityExl cho Slot:%d Type:%d Serial:%d , ItemRarity: %d", MAX_SPECIAL, slot, type, pItem->m_Serial, pItem->m_BaseRarityRate);


	}
	else
	{
		pMsg.m_BaseRarityRate = 0;

		for (int i = 0; i < MAX_SPECIAL; ++i)
		{
			pMsg.m_RarityExl[i] = RARITY_NORMAL;
			pMsg.m_SpecialValue[i] = 0;
			pMsg.m_SpecialIndex[i] = 0;
		}
	}


	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::FillItemRarityClientData(CItem* lpItem, RARITY_ITEM_SEND_CLIENT* lpMsg)
{
	if (lpItem == NULL || lpMsg == NULL)
		return;

	memset(lpMsg, 0, sizeof(RARITY_ITEM_SEND_CLIENT));

	lpMsg->m_BaseRarityRate = lpItem->m_BaseRarityRate;

	for (int i = 0; i < MAX_SPECIAL; i++)
	{
		lpMsg->m_SpecialIndex[i] = lpItem->m_SpecialIndex[SPECIAL_EXCELLENT1 + i];
		lpMsg->m_SpecialValue[i] = lpItem->m_SpecialValue[SPECIAL_EXCELLENT1 + i];

		if (i < MAX_EXC_OPTION)
			lpMsg->m_RarityExl[i] = lpItem->m_RarityExl[i];

	}

	//LogAdd(LOG_BLUE, "[FillItemRarityClientData] Gửi đầy đủ [%d dòng] RarityExl cho Index:%d Serial:%d , ItemRarity: %d, RarityExl: %d", MAX_SPECIAL, lpItem->m_Index, lpItem->m_Serial, lpItem->m_BaseRarityRate, lpItem->m_RarityExl[0]);


}

#endif

#if LOCKITEM
void CItemManager::SendStatusItemLock(LPOBJ lpObj, int aIndex, int slot, BYTE type) // OK
{
	if (((type == 0 || type == 4) && lpObj->Inventory[slot].IsItem() == 0)
		|| ((type == 1 || type == 23) && lpObj->Trade[slot].IsItem() == 0)
		|| (type == 2 && lpObj->Warehouse[slot].IsItem() == 0)
		|| ((type == 3 || (type >= 5 && type <= 20)) && lpObj->ChaosBox[slot].IsItem() == 0))
	{
		return;
	}

	LOCK_ITEM_SEND_CLIENT pMsg;
	pMsg.header.set(0xD2, 0x17, sizeof(pMsg));
	pMsg.type = type;
	pMsg.slot = slot;

	if (type == 0 || type == 4)
	{
		pMsg.Lock = lpObj->Inventory[slot].m_IsLockItem;
		pMsg.RenderColor = lpObj->Inventory[slot].m_RenderColor;

	}
	else if (type == 1 || type == 23)
	{
		pMsg.Lock = lpObj->Trade[slot].m_IsLockItem;
		pMsg.RenderColor = lpObj->Trade[slot].m_RenderColor;

	}
	else if (type == 2)
	{
		pMsg.Lock = lpObj->Warehouse[slot].m_IsLockItem;
		pMsg.RenderColor = lpObj->Warehouse[slot].m_RenderColor;

	}
	else if (type == 3 || (type >= 5 && type <= 20))
	{
		pMsg.Lock = lpObj->ChaosBox[slot].m_IsLockItem;
		pMsg.RenderColor = lpObj->ChaosBox[slot].m_RenderColor;

	}
	else
	{
		pMsg.Lock = 0;
		pMsg.RenderColor = 0xFFFFFFFF;
	}

	
	DataSend(aIndex, (BYTE*)&pMsg, pMsg.header.size);
}

void CItemManager::ItemLockRecv(LOCK_ITEM_RECV_DATA* lpMsg) // OK
{
#if(GAMESERVER_UPDATE>=501)

	if (gObjIsAccountValid(lpMsg->index, lpMsg->account) == 0)
	{
		LogAdd(LOG_RED, "[DGCashShopPeriodicItemRecv] Invalid Account [%d](%s)", lpMsg->index, lpMsg->account);
		CloseClient(lpMsg->index);
		return;
	}

	LPOBJ lpObj = &gObj[lpMsg->index];


	if (lpMsg->Type == 0)
	{
		for (int n = 0; n < lpMsg->count; n++)
		{
			LOCK_ITEM_RECV_STUCT* lpInfo = (LOCK_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(LOCK_ITEM_RECV_DATA) + (sizeof(LOCK_ITEM_RECV_STUCT) * n));


			if (lpObj->Inventory[lpInfo->slot].m_Serial == 0)
			{
				LogAdd(LOG_RED, "[BUG Inventory] Trying to send ItemLock for item with serial 0 in slot %d", lpInfo->slot);
				return;
			}

			if (INVENTORY_RANGE(lpInfo->slot) == 0)
			{
				continue;
			}


			if (lpObj->Inventory[lpInfo->slot].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->Inventory[lpInfo->slot].m_Serial != lpInfo->serial)
			{
				continue;
			}

			lpObj->Inventory[lpInfo->slot].m_LoadLockItem = 1;

			lpObj->Inventory[lpInfo->slot].m_IsLockItem = lpInfo->Lock;

			lpObj->Inventory[lpInfo->slot].m_RenderColor = lpInfo->RenderColor;

			SendStatusItemLock(lpObj, lpObj->Index, lpInfo->slot, 0);
		}

		
	}
	if (lpMsg->Type == 1)
	{
		for (int n = 0; n < lpMsg->count; n++)
		{
			LOCK_ITEM_RECV_STUCT* lpInfo = (LOCK_ITEM_RECV_STUCT*)(((BYTE*)lpMsg) + sizeof(LOCK_ITEM_RECV_DATA) + (sizeof(LOCK_ITEM_RECV_STUCT) * n));


			if (lpObj->Warehouse[lpInfo->slot].m_Serial == 0)
			{
				LogAdd(LOG_RED, "[BUG Warehouse] Trying to send ItemLock for item with serial 0 in slot %d", lpInfo->slot);
				return;
			}

			if (WAREHOUSE_RANGE(lpInfo->slot) == 0)
			{
				continue;
			}

			if (lpInfo->Lock == 0)
			{
				//LogAdd(LOG_RED, "[BUG Warehouse] Trying to send ItemLock Lock slot %d %d", lpInfo->slot, lpInfo->Lock);
				continue;
			}

			if (lpObj->Warehouse[lpInfo->slot].IsItem() == 0)
			{
				continue;
			}

			if (lpObj->Warehouse[lpInfo->slot].m_Serial != lpInfo->serial)
			{
				continue;
			}

			lpObj->Warehouse[lpInfo->slot].m_LoadLockItem = 1;

			lpObj->Warehouse[lpInfo->slot].m_IsLockItem = lpInfo->Lock;

			lpObj->Warehouse[lpInfo->slot].m_RenderColor = lpInfo->RenderColor;

			SendStatusItemLock(lpObj, lpObj->Index, lpInfo->slot, 2);
		}
	}
#endif
}

void CItemManager::LockItemSaveSend(int aIndex) // OK save char -> save luôn item
{
#if(GAMESERVER_UPDATE>=501)

	LPOBJ lpObj = &gObj[aIndex];
	BYTE send[4096];
	LOCK_ITEM_SAVE_SEND pMsg;

	pMsg.header.set(0xD7, 0x01, 0);
	int size = sizeof(pMsg);

	pMsg.index = aIndex;
	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));
	pMsg.count = 0;

	for (int n = 0; n < INVENTORY_SIZE; n++)
	{
		if (lpObj->Inventory[n].IsItem() == 0)
			continue;

		if (lpObj->Inventory[n].m_Serial == 0)
		{
			//LogAdd(LOG_RED, "[LockItemSaveSend] BỎ QUA ITEM VÌ SERIAL = 0 (Slot: %d | Index: %d)", n, lpObj->Inventory[n].m_Index);
			continue;
		}

		if (lpObj->Inventory[n].m_LoadLockItem == 0)
		{
			continue;
		}

		LOCK_ITEM_SAVE info;

		info.serial = lpObj->Inventory[n].m_Serial;
		info.Lock = lpObj->Inventory[n].m_IsLockItem;
		info.RenderColor = lpObj->Inventory[n].m_RenderColor;

		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
		pMsg.count++;
	}

	if (pMsg.count > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);
		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}


#endif
}

void CItemManager::LockItemSend(int aIndex, int Type) // load info char -> send yc lay status lock
{
#if(GAMESERVER_UPDATE>=501)

	if (gObjIsAccountValid(aIndex, gObj[aIndex].Account) == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	BYTE send[4096];

	LOCK_ITEM_SAVE_SEND pMsg;

	pMsg.header.set(0xD7, 0x02, 0);

	int size = sizeof(pMsg);

	pMsg.index = aIndex;

	pMsg.Type = Type;

	memcpy(pMsg.account, lpObj->Account, sizeof(pMsg.account));

	pMsg.count = 0;

	LOCK_ITEM_SAVE2 info;
	if (Type == 0)
	{
		for (int n = 0; n < INVENTORY_SIZE; n++)
		{
			CItem* lpItem = &lpObj->Inventory[n];

			if (lpItem->IsItem() == 0)
			{
				continue;
			}

			if (lpItem->m_Serial == 0)
			{
				continue;
			}

			info.slot = n;

			info.serial = lpItem->m_Serial;

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);

			pMsg.count++;

		}
	}
	else if (Type == 1)
	{
		for (int n = 0; n < WAREHOUSE_SIZE; n++)
		{
			CItem* lpItem = &lpObj->Warehouse[n];

			if (lpItem->IsItem() == 0)
			{
				continue;
			}

			if (lpItem->m_Serial)
			{
				info.slot = n;
				info.serial = lpItem->m_Serial;

				memcpy(&send[size], &info, sizeof(info));
				size += sizeof(info);
				pMsg.count++;
			}
		}
	}
	if (pMsg.count > 0)
	{
		pMsg.header.size[0] = SET_NUMBERHB(size);
		pMsg.header.size[1] = SET_NUMBERLB(size);

		memcpy(send, &pMsg, sizeof(pMsg));

		gDataServerConnection.DataSend(send, size);
	}
#endif
}
#endif
int CItemManager::GetItemCountInInventory(int aIndex, int ItemID, int ItemLevel, int ExlOpt, int Skill, int Luck, int Option)
{

	LPOBJ lpObj = &gObj[aIndex];

	int Count = 0;
	for (int i = INVENTORY_WEAR_SIZE; i < INVENTORY_SIZE; i++)
	{

		if (lpObj->Inventory[i].m_Index != ItemID)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Level != ItemLevel)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_NewOption != ExlOpt && ExlOpt != -1)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option1 != Skill && Skill != -1)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option2 != Luck && Luck != -1)
		{

			continue;
		}
		if (lpObj->Inventory[i].m_Option3 != Option && Option != -1)
		{

			continue;
		}

		Count++;

	}
	return Count;
}

int CItemManager::DeleteItemsCount(int aIndex, short Type, short Level, int dCount, int ExlOpt, int Skill, int Luck, int Option)
{
	if (dCount <= 0)
	{
		return 0;
	}


	LPOBJ lpObj = &gObj[aIndex];

	int count = 0;
	for (int i = INVENTORY_WEAR_SIZE; i < INVENTORY_SIZE; i++)
	{
		if (lpObj->Inventory[i].m_Index != Type)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Level != Level)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_NewOption != ExlOpt && ExlOpt != -1)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Option1 != Skill && Skill != -1)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Option2 != Luck && Luck != -1)
		{
			continue;
		}
		if (lpObj->Inventory[i].m_Option3 != Option && Option != -1)
		{
			continue;
		}

		gItemManager.InventoryDelItem(lpObj->Index, i);
		gItemManager.GCItemDeleteSend(lpObj->Index, i, 1);

		//gObjInventoryDeleteItem(aIndex, i);
		//GCInventoryItemDeleteSend(aIndex, i, 1);
		count++;

		if (dCount == count)
			break;

	}
	return count;
}

int CItemManager::GetInventoryItemSlotBySerial(LPOBJ lpObj, int index, int level, DWORD serial) // OK
{
	int MaxValue = this->GetInventoryMaxValue(lpObj);

	for (int n = 0; n < MaxValue; n++)
	{
		if (lpObj->Inventory[n].IsItem() != 0)
		{
			if (lpObj->Inventory[n].m_Index == index &&
				(level == -1 || lpObj->Inventory[n].m_Level == level) &&
				lpObj->Inventory[n].m_Serial == serial)
			{
				return n;
			}
		}
	}

	return -1;
}

int CItemManager::GetItemSlotByIndex(int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return -1;
	}
	else {
		return ItemInfo.Slot;
	}
}

bool CItemManager::CheckItemRequireClassUnick2(WORD Class, int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return false;
	}

	if (CHECK_RANGE(Class, MAX_CLASS) == 0)
	{
		return false;
	}
	int isClass = 0;
	int classes = 0;

	if (ItemInfo.RequireClass[Class] != 0)
	{

		isClass++;
	}

	for (int i = 0; i < MAX_CLASS; i++)
	{

		if (ItemInfo.RequireClass[i] != 0 && i != Class)
		{
			classes++;
		}
	}


	if (isClass != 0)
	{

		return true;
	}
	else
	{

		return false;
	}
}

int CItemManager::CheckItemInventorySpaceCount(LPOBJ lpObj, int index) // OK
{
	ITEM_INFO ItemInfo;

	if (this->GetInfo(index, &ItemInfo) == 0)
	{
		return 0;
	}

	int MaxY = (this->GetInventoryMaxValue(lpObj) - INVENTORY_WEAR_SIZE) / 8;
	int count = 0;
	for (int y = 0; y < MaxY; y++)
	{
		for (int x = 0; x < 8; x++)
		{
			if (lpObj->InventoryMap[((y * 8) + x)] == 0xFF)
			{
				if (this->InventoryRectCheck(lpObj->Index, x, y, ItemInfo.Width, ItemInfo.Height) != 0xFF)
				{
					count++;
				}
			}
		}
	}

	return count;
}