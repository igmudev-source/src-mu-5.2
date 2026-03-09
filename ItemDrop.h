#pragma once

#include "User.h"
#include <vector>
#include <string>

//////////////////////////////////////////////////////////////
// ITEM DROP RULE (XML)
//////////////////////////////////////////////////////////////

struct ITEM_DROP_RATE_INFO
{
    int ItemIDMin;
    int ItemIDMax;
    
    int LevelFix; // ✅ Level cố định (Level="x" trong XML)

    int LevelOpRate;
    int SkillOpRate;
    int LuckOpRate;
    int LifeOpRate;
    int ExcOpRate;
    int AncOpRate;
    int SocketOpRate;

    int Time;          // thời gian tồn tại item

    int Map;           // -1 = all
    int MonsterClass;  // -1 = all

    int MonsterLevelMin;
    int MonsterLevelMax;

    int RateDrop;      // max 1,000,000 ; -1 = always

    int MaxDropDay;
    int MaxDropWeek;
    int MaxDropMonth;

    //////////////////////////////////////////////////////////
    // Runtime data
    //////////////////////////////////////////////////////////

    std::vector<int> ValidItemIndexList;

    int DropCountDay;
    int DropCountWeek;
    int DropCountMonth;
    int DayKey;
    int WeekKey;
    int MonthKey;
};

//////////////////////////////////////////////////////////////
// CLASS
//////////////////////////////////////////////////////////////

class CItemDrop
{
public:
    CItemDrop();
    virtual ~CItemDrop();

    void Load(char* path);
    int DropItem(LPOBJ lpObj, LPOBJ lpTarget);

private:

    void BuildValidItemList(ITEM_DROP_RATE_INFO& info);
    void UpdatePeriodKeys(ITEM_DROP_RATE_INFO& info);
    bool CheckAndConsumeLimit(ITEM_DROP_RATE_INFO& info);

    //////////////////////////////////////////////////////////
    // Persist state (save / load)
    //////////////////////////////////////////////////////////
    void SaveState();
    void LoadState();

private:
    std::vector<ITEM_DROP_RATE_INFO> m_ItemDropRateInfo;
};

extern CItemDrop gItemDrop;