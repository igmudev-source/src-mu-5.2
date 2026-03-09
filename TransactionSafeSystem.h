#ifndef __TRANSACTION_SAFE_SYSTEM__
#define __TRANSACTION_SAFE_SYSTEM__
#include "User.h"

struct TransactionScope
{
    volatile bool TradeProcessing;
    volatile bool BankProcessing;
    volatile bool ShopProcessing;
    volatile bool AutoPickProcessing;
    volatile bool WithdrawAll;

    void Reset()
    {
        TradeProcessing = false;
        BankProcessing = false;
        ShopProcessing = false;
        AutoPickProcessing = false;
        WithdrawAll = false;
    }
};

extern TransactionScope gTransaction[MAX_OBJECT];

#endif
