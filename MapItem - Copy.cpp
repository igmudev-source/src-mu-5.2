// MapItem.cpp: implementation of the CMapItem class.
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "MapItem.h"
#include "BloodCastle.h"
#include "ServerInfo.h"
#include "Util.h"

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CMapItem::CMapItem() // OK
{
	this->Init();
}

CMapItem::~CMapItem() // OK
{

}

void CMapItem::Init() // OK
{
	this->m_State = OBJECT_EMPTY;
	this->m_BagLock = 0;   // ⭐ luôn reset để tránh random lock

	// nếu source bạn có các field khác, giữ nguyên như code gốc của bạn
	// (m_Index, m_Level... thường được set ở CreateItem/DropCreateItem)
}

// ⭐ Nếu source bạn ĐÃ có Clear() ở nơi khác thì sửa Clear() đó và đảm bảo có m_BagLock=0.
// Nếu source bạn CHƯA có Clear() thì thêm function này và khai báo trong MapItem.h.
void CMapItem::Clear() // OK
{
	this->m_State = OBJECT_EMPTY;

	this->m_Live = 0;
	this->m_Give = 0;
	this->m_UserIndex = -1;

	this->m_Time = 0;
	this->m_LootTime = 0;

	this->m_BagLock = 0;   // ⭐ QUAN TRỌNG NHẤT
}

void CMapItem::CreateItem(int index, int level, int x, int y, float dur,
	BYTE Option1, BYTE Option2, BYTE Option3,
	BYTE NewOption, BYTE SetOption, DWORD serial,
	BYTE JewelOfHarmonyOption, BYTE ItemOptionEx,
	BYTE SocketOption[MAX_SOCKET_OPTION],
	BYTE SocketOptionBonus, DWORD duration) // OK
{
	// ⚠️ Init sẽ reset m_BagLock=0 -> lock phải set ở ItemBag sau khi drop ra map slot
	this->Init();

	this->m_Level = level;
	this->m_Durability = dur;

	Option1 = ((Option1 != 0) ? gItemManager.CheckItemSkill(index) : Option1);
	this->m_Serial = serial;

	// ❌ KHÔNG được sửa ItemOptionEx để nhét flag lock

	this->Convert(index, Option1, Option2, Option3,
		NewOption, SetOption,
		JewelOfHarmonyOption,
		ItemOptionEx,
		SocketOption,
		SocketOptionBonus);

	this->m_IsPeriodicItem = ((duration > 0) ? 1 : 0);
	this->m_LoadPeriodicItem = ((duration > 0) ? 1 : 0);
	this->m_PeriodicItemTime = ((duration > 0) ? duration : 0);

	this->m_X = x;
	this->m_Y = y;

	this->m_Live = 1;
	this->m_Give = 0;
	this->m_State = OBJECT_CREATE;

	this->m_Time = GetTickCount() + (gServerInfo.m_ItemDropTime * 1000);
	this->m_LootTime = GetTickCount() + (gServerInfo.m_ItemDropTime * 500);
}

void CMapItem::DropCreateItem(int index, int level, int x, int y, float dur,
	BYTE Option1, BYTE Option2, BYTE Option3,
	BYTE NewOption, BYTE SetOption, DWORD serial,
	int PetLevel, int PetExp,
	BYTE JewelOfHarmonyOption, BYTE ItemOptionEx,
	BYTE SocketOption[MAX_SOCKET_OPTION],
	BYTE SocketOptionBonus, DWORD duration) // OK
{
	// ⚠️ Init sẽ reset m_BagLock=0 -> lock phải set ở ItemBag sau khi drop ra map slot
	this->Init();

	this->m_Level = level;
	this->m_Durability = dur;

	Option1 = ((Option1 != 0) ? gItemManager.CheckItemSkill(index) : Option1);
	this->m_Serial = serial;

	// ❌ KHÔNG được sửa ItemOptionEx để nhét flag lock

	this->Convert(index, Option1, Option2, Option3,
		NewOption, SetOption,
		JewelOfHarmonyOption,
		ItemOptionEx,
		SocketOption,
		SocketOptionBonus);

	this->SetPetItemInfo(PetLevel, PetExp);

	this->m_IsPeriodicItem = ((duration > 0) ? 1 : 0);
	this->m_LoadPeriodicItem = ((duration > 0) ? 1 : 0);
	this->m_PeriodicItemTime = ((duration > 0) ? duration : 0);

	this->m_X = x;
	this->m_Y = y;

	this->m_Live = 1;
	this->m_Give = 0;
	this->m_State = OBJECT_CREATE;

	this->m_Time = GetTickCount() + (gServerInfo.m_ItemDropTime * 1000);
	this->m_LootTime = GetTickCount() + (gServerInfo.m_ItemDropTime * 500);
}