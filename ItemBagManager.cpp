#include "stdafx.h"
#include "ItemBagManager.h"
#include "Path.h"
#include "Util.h"

#include "pugixml.hpp"

CItemBagManager gItemBagManager;

//////////////////////////////////////////////////////////////////////

CItemBagManager::CItemBagManager()
{
	this->m_ItemBagManagerInfo.clear();
	this->m_InternalId = 0;
}

CItemBagManager::~CItemBagManager()
{
}

static void FixSlash(char* s)
{
	for (int i = 0; s[i]; i++)
		if (s[i] == '/') s[i] = '\\';
}

//////////////////////////////////////////////////////////////////////
// BUILD PATH THEO LOGIC MỚI
//////////////////////////////////////////////////////////////////////

static void BuildItemBagPath(int Index, const char* FileName, char* out)
{
	// ✔ Nếu có FileName → dùng FileName (ưu tiên)
	if (FileName != 0 && FileName[0] != 0)
	{
		wsprintf(out, "ItemBag\\Config\\%s", FileName);

		// sửa slash
		for (int i = 0; out[i]; i++)
			if (out[i] == '/') out[i] = '\\';

		return;
	}

	// ✔ Nếu không có FileName → auto theo Index
	if (Index != -1)
	{
		wsprintf(out, "ItemBag\\Config\\%d.txt", Index);
		return;
	}

	out[0] = 0;
}

//////////////////////////////////////////////////////////////////////
// LOAD XML
//////////////////////////////////////////////////////////////////////

void CItemBagManager::Load(char* path)
{
	this->m_ItemBagManagerInfo.clear();
	this->m_InternalId = 0;

	pugi::xml_document doc;

	if (!doc.load_file(path))
	{
		ErrorMessageBox("ItemBagManager XML load failed: %s", path);
		return;
	}

	pugi::xml_node root = doc.child("ItemBagManager");

	if (!root)
	{
		ErrorMessageBox("ItemBagManager XML missing root: %s", path);
		return;
	}

	for (pugi::xml_node n = root.child("Bag"); n; n = n.next_sibling("Bag"))
	{
		ITEM_BAG_MANAGER_INFO info;

		info.Index = n.attribute("Index").as_int(-1);
		info.ItemIndex = n.attribute("ItemIndex").as_int(-1);
		info.ItemLevel = n.attribute("ItemLevel").as_int(-1);
		info.MonsterClass = n.attribute("MonsterClass").as_int(-1);
		info.SpecialValue = n.attribute("SpecialValue").as_int(-1);
		info.DropType = n.attribute("DropInventory").as_int(0);

		const char* fname = n.attribute("FileName").as_string("");

		memset(info.FileName, 0, sizeof(info.FileName));
		strncpy_s(info.FileName, sizeof(info.FileName), fname, _TRUNCATE);

		// ===== BUILD PATH =====

		char relPath[260] = { 0 };

		BuildItemBagPath(info.Index, fname, relPath);

		if (relPath[0] == 0)
		{
			LogAdd(LOG_RED, "[ItemBagManager] Missing FileName and Index = -1");
			continue;
		}

		// ===== LOAD BAG TXT =====

		info.ItemBag.Load(gPath.GetFullPath(relPath));

		LogAdd(LOG_BLUE,
			"[ItemBagManager] Loaded Bag: Index=%d ItemIndex=%d Level=%d File=%s",
			info.Index,
			info.ItemIndex,
			info.ItemLevel,
			relPath);

		this->m_ItemBagManagerInfo.insert(
			std::pair<int, ITEM_BAG_MANAGER_INFO>(this->m_InternalId++, info));
	}
}

//////////////////////////////////////////////////////////////////////
// CÁC HÀM DROP — GIỮ NGUYÊN
//////////////////////////////////////////////////////////////////////

bool CItemBagManager::GetItemByItemIndex(int ItemIndex, int ItemLevel, LPOBJ lpObj, CItem* lpItem)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin(); it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.ItemIndex != -1 &&
			it->second.ItemIndex == ItemIndex &&
			(it->second.ItemLevel == -1 || it->second.ItemLevel == ItemLevel))
		{
			return it->second.ItemBag.GetItem(lpObj, lpItem);
		}
	}
	return 0;
}

int CItemBagManager::DropItemByItemIndex(int ItemIndex, int ItemLevel, LPOBJ lpObj, int map, int x, int y)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin(); it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.ItemIndex != -1 &&
			it->second.ItemIndex == ItemIndex &&
			(it->second.ItemLevel == -1 || it->second.ItemLevel == ItemLevel))
		{
			if (it->second.DropType == 1)
			{
				return (it->second.ItemBag.DropInventoryItem(lpObj, map, x, y)) ? 1 : 2;
			}
			else
			{
				return (it->second.ItemBag.DropItem(lpObj, map, x, y)) ? 1 : 0;
			}
		}
	}
	return 0;
}

bool CItemBagManager::DropItemByIndexItemBag(int IndexItemBag, LPOBJ lpObj)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin(); it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.Index == IndexItemBag)
		{
			if (it->second.DropType == 1)
			{
				return (it->second.ItemBag.DropInventoryItem(lpObj, lpObj->Map, lpObj->X, lpObj->Y)) ? 1 : 2;
			}
			else
			{
				return it->second.ItemBag.DropItem(lpObj, lpObj->Map, lpObj->X, lpObj->Y);
			}
		}
	}
	return 0;
}

bool CItemBagManager::GetItemBySpecialValue(int SpecialValue, LPOBJ lpObj, CItem* lpItem)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin();
		it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.SpecialValue != -1 &&
			it->second.SpecialValue == SpecialValue)
		{
			return it->second.ItemBag.GetItem(lpObj, lpItem);
		}
	}

	return 0;
}

bool CItemBagManager::DropItemBySpecialValue(int SpecialValue, LPOBJ lpObj, int map, int x, int y)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin();
		it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.SpecialValue != -1 &&
			it->second.SpecialValue == SpecialValue)
		{
			if (it->second.DropType == 1)
			{
				return it->second.ItemBag.DropInventoryItem(lpObj, map, x, y);
			}
			else
			{
				return it->second.ItemBag.DropItem(lpObj, map, x, y);
			}
		}
	}

	return 0;
}

int CItemBagManager::DropItemByItemIndex2(int ItemIndex, int ItemLevel, LPOBJ lpObj, int map, int x, int y)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin();
		it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.ItemIndex != -1 &&
			it->second.ItemIndex == ItemIndex &&
			(it->second.ItemLevel == -1 || it->second.ItemLevel == ItemLevel))
		{
			return (it->second.ItemBag.DropInventoryItem(lpObj, map, x, y)) ? 1 : 2;
		}
	}

	return 0;
}

bool CItemBagManager::DropItemByMonsterClass(int MonsterClass, LPOBJ lpObj, int map, int x, int y)
{
	for (std::map<int, ITEM_BAG_MANAGER_INFO>::iterator it = this->m_ItemBagManagerInfo.begin();
		it != this->m_ItemBagManagerInfo.end(); it++)
	{
		if (it->second.MonsterClass != -1 &&
			it->second.MonsterClass == MonsterClass)
		{
			if (it->second.DropType == 1)
			{
				return it->second.ItemBag.DropInventoryItem(lpObj, map, x, y);
			}
			else
			{
				return it->second.ItemBag.DropItem(lpObj, map, x, y);
			}
		}
	}

	return 0;
}