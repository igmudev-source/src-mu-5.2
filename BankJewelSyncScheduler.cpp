#include "stdafx.h"
#include "BankJewelSyncScheduler.h"
#include "IGMU_CustomItemBank.h"
#include "Log.h"
#if (CUSTOM_BRANKINGNEW)
CBankJewelSyncScheduler gBankJewelSyncScheduler;

void CBankJewelSyncScheduler::Init()
{
    this->m_Tasks.clear();
}

void CBankJewelSyncScheduler::AddTask(int aIndex, DWORD delayMs)
{
    SYNC_TASK task;
    task.aIndex = aIndex;
    task.dwExecuteTime = GetTickCount() + delayMs;
    this->m_Tasks.push_back(task);
}

void CBankJewelSyncScheduler::Process()
{
    DWORD now = GetTickCount();
    for (int i = 0; i < this->m_Tasks.size(); )
    {
        if (now >= this->m_Tasks[i].dwExecuteTime)
        {
            int index = this->m_Tasks[i].aIndex;

            if (gObjIsConnected(index) == TRUE)
            {
                gLog.Output(LOG_BANK_JEWEL, "[SafeSync] Auto Sync Bank for user [%s][%s]", gObj[index].Account, gObj[index].Name);
                gBCustomItemBank.GSSendDSSaveDataUser(index);
            }

            this->m_Tasks.erase(this->m_Tasks.begin() + i);
        }
        else
        {
            i++;
        }
    }
}
#endif