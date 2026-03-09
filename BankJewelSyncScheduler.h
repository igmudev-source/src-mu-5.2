#if (CUSTOM_BRANKINGNEW)
#define BANKJEWEL_SYNCSCHEDULER_H

#include "stdafx.h"
#include "User.h"
#include <vector>

struct SYNC_TASK
{
    int aIndex;
    DWORD dwExecuteTime;
};

class CBankJewelSyncScheduler
{
public:
    void Init();
    void AddTask(int aIndex, DWORD delayMs);
    void Process();

private:
    std::vector<SYNC_TASK> m_Tasks;
};

extern CBankJewelSyncScheduler gBankJewelSyncScheduler;

#endif
