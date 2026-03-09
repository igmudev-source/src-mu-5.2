// InventoryLock.cpp
#include "stdafx.h"
#include "InventoryLock.h"
#include "Log.h"
#include "Util.h"

CInventoryLock gInventoryLock;

CInventoryLock::CInventoryLock()
{
    for (int i = 0; i < MAX_OBJECT; i++)
    {
        InitializeCriticalSection(&this->InventorySection[i]);
        this->Info[i].locked = 0;
        this->Info[i].acquiredTick = 0;
        this->Info[i].tag[0] = 0;
    }
}

CInventoryLock::~CInventoryLock()
{
    for (int i = 0; i < MAX_OBJECT; i++)
    {
        DeleteCriticalSection(&this->InventorySection[i]);
    }
}

void CInventoryLock::Lock(int aIndex)
{
    if (OBJMAX_RANGE(aIndex) == 0) return;
    EnterCriticalSection(&this->InventorySection[aIndex]);
    this->Info[aIndex].locked = 1;
    this->Info[aIndex].acquiredTick = GetTickCount();
    lstrcpyn(this->Info[aIndex].tag, "GEN", sizeof(this->Info[aIndex].tag) - 1);
}

void CInventoryLock::Unlock(int aIndex, const char* tag)
{
    if (OBJMAX_RANGE(aIndex) == 0) return;

    LPOBJ lpObj = &gObj[aIndex];

    this->Info[aIndex].locked = 0;
    this->Info[aIndex].acquiredTick = 0;
    lstrcpyn(this->Info[aIndex].tag, (tag ? tag : "TRY"), sizeof(this->Info[aIndex].tag) - 1);
    LogAdd(LOG_RED, "[InvLock] Unlock Account: %s Name: %s tag:%s",
        lpObj->Account, lpObj->Name, this->Info[aIndex].tag);
    this->Info[aIndex].tag[0] = 0;
    LeaveCriticalSection(&this->InventorySection[aIndex]);
  
}

bool CInventoryLock::TryLock(int aIndex, const char* tag)
{
    if (OBJMAX_RANGE(aIndex) == 0) return false;

    LPOBJ lpObj = &gObj[aIndex];

    if (TryEnterCriticalSection(&this->InventorySection[aIndex]))
    {
        this->Info[aIndex].locked = 1;
        this->Info[aIndex].acquiredTick = GetTickCount();
        lstrcpyn(this->Info[aIndex].tag, (tag ? tag : "TRY"), sizeof(this->Info[aIndex].tag) - 1);

        LogAdd(LOG_RED, "[InvLock] TryLock Account: %s Name: %s tag:%s",
            lpObj->Account, lpObj->Name, this->Info[aIndex].tag);

        return true;
    }
    return false;
}

void CInventoryLock::LockTagged(int aIndex, const char* tag)
{
    if (OBJMAX_RANGE(aIndex) == 0) return;

    LPOBJ lpObj = &gObj[aIndex];

    EnterCriticalSection(&this->InventorySection[aIndex]);
    this->Info[aIndex].locked = 1;
    this->Info[aIndex].acquiredTick = GetTickCount();
    lstrcpyn(this->Info[aIndex].tag, (tag ? tag : "GEN"), sizeof(this->Info[aIndex].tag) - 1);

    LogAdd(LOG_RED, "[InvLock] LockTagged Account: %s Name: %s tag:%s",
        lpObj->Account, lpObj->Name, this->Info[aIndex].tag);
}

void CInventoryLock::ForceUnlock(int aIndex, const char* reason)
{
    if (OBJMAX_RANGE(aIndex) == 0) return;

    LPOBJ lpObj = &gObj[aIndex];

    if (this->Info[aIndex].locked)
    {
        LogAdd(LOG_RED, "[InvLock] ForceUnlock Account: %s Name: %s tag:%s held:%u ms reason:%s",
            lpObj->Account, lpObj->Name, this->Info[aIndex].tag,
            (GetTickCount() - this->Info[aIndex].acquiredTick),
            (reason ? reason : ""));
        this->Info[aIndex].locked = 0;
        this->Info[aIndex].acquiredTick = 0;
        this->Info[aIndex].tag[0] = 0;
    }
    // Dù thông tin meta đã reset, vẫn phải Leave để cân bằng Enter
    LeaveCriticalSection(&this->InventorySection[aIndex]);
}

bool CInventoryLock::IsLocked(int aIndex) const
{
    if (OBJMAX_RANGE(aIndex) == 0) return false;
    return this->Info[aIndex].locked ? true : false;
}

const INV_LOCK_INFO& CInventoryLock::GetInfo(int aIndex) const
{
    static INV_LOCK_INFO dummy = { 0,0,{0} };
    if (OBJMAX_RANGE(aIndex) == 0) return dummy;
    return this->Info[aIndex];
}
