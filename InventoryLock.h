//==================== InventoryLock.h ======================//
//  Chuẩn hóa Inventory Lock Protection System
//  Chống Dupe, Race Condition toàn bộ hệ thống Inventory
//============================================================

#pragma once

#include "StdAfx.h"
#include "User.h"

struct INV_LOCK_INFO {
    int   locked;          // 0/1 (đang giữ hay không)
    DWORD acquiredTick;    // thời điểm acquire
    char  tag[16];         // nhãn: "TRADE", "WAREHOUSE", "AUTO", ...
};

class CInventoryLock
{
public:

    CInventoryLock();
    virtual ~CInventoryLock();

    void Lock(int aIndex);
    void Unlock(int aIndex, const char* tag);

    // MỚI — tiện debug & vá kẹt
    bool TryLock(int aIndex, const char* tag);
    void LockTagged(int aIndex, const char* tag);
    void ForceUnlock(int aIndex, const char* reason);
    bool IsLocked(int aIndex) const;
    const INV_LOCK_INFO& GetInfo(int aIndex) const;

private:

    CRITICAL_SECTION InventorySection[MAX_OBJECT];
    INV_LOCK_INFO    Info[MAX_OBJECT];
};

//---------------------------------------------
// Khai báo đối tượng toàn cục:
extern CInventoryLock gInventoryLock;
