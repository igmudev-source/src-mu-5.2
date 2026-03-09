// ItemDrop.cpp: XML Item Drop System (with limits + persist state)
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "ItemDrop.h"
#include "ItemMove.h"
#include "BonusManager.h"
#include "CrywolfSync.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "ItemOptionRate.h"
#include "Monster.h"
#include "RandomManager.h"
#include "Util.h"
#include "MapManager.h"
#include "Log.h"
#include "pugixml.hpp"

#include <ctime>
#include <string>
#include <vector>
#include <unordered_map>

CItemDrop gItemDrop;

//////////////////////////////////////////////////////////////////////
// ===== Helpers: time keys =====
//////////////////////////////////////////////////////////////////////

static int MakeDayKey(const tm& t)
{
	return (t.tm_year + 1900) * 10000 + (t.tm_mon + 1) * 100 + t.tm_mday; // YYYYMMDD
}

static int MakeMonthKey(const tm& t)
{
	return (t.tm_year + 1900) * 100 + (t.tm_mon + 1); // YYYYMM
}

// Monday-based week key
static int MakeWeekKey(const tm& t)
{
	int y = t.tm_year + 1900;
	int wday = t.tm_wday;                       // 0=Sun..6=Sat
	int mondayBased = (wday == 0) ? 6 : (wday - 1); // Mon=0..Sun=6
	int week = (t.tm_yday + 7 - mondayBased) / 7;
	if (week < 1) week = 1;
	return y * 100 + week; // YYYYWW
}

//////////////////////////////////////////////////////////////////////
// ===== Persist state (keep limits after reload/restart) =====
//////////////////////////////////////////////////////////////////////

struct ITEM_DROP_RULE_STATE
{
	int DropCountDay;
	int DropCountWeek;
	int DropCountMonth;

	int DayKey;
	int WeekKey;
	int MonthKey;

	ITEM_DROP_RULE_STATE()
	{
		DropCountDay = 0;
		DropCountWeek = 0;
		DropCountMonth = 0;
		DayKey = 0;
		WeekKey = 0;
		MonthKey = 0;
	}
};

static std::unordered_map<std::string, ITEM_DROP_RULE_STATE> g_ItemDropStateCache;
static std::string g_ItemDropStatePath;

static std::string MakeStatePathFromConfigPath(const char* xmlPath)
{
	std::string p = (xmlPath ? xmlPath : "");
	size_t pos = p.find_last_of('.');
	if (pos == std::string::npos) return p + ".state.xml";
	return p.substr(0, pos) + ".state.xml";
}

static std::string MakeRuleKey(const ITEM_DROP_RATE_INFO& r)
{
	char buf[512];

#if defined(_WIN32)
	sprintf_s(buf,
#else
	snprintf(buf, sizeof(buf),
#endif
		"Min=%d|Max=%d|Map=%d|Mob=%d|LvMin=%d|LvMax=%d|Rate=%d|Time=%d|L0=%d|S=%d|L=%d|Life=%d|Exc=%d|Anc=%d|Sock=%d|D=%d|W=%d|M=%d",
		r.ItemIDMin, r.ItemIDMax,
		r.Map, r.MonsterClass,
		r.MonsterLevelMin, r.MonsterLevelMax,
		r.RateDrop, r.Time,
		r.LevelOpRate, r.SkillOpRate, r.LuckOpRate, r.LifeOpRate,
		r.ExcOpRate, r.AncOpRate, r.SocketOpRate,
		r.MaxDropDay, r.MaxDropWeek, r.MaxDropMonth
	);

	return std::string(buf);
}

static void LoadStateFile()
{
	g_ItemDropStateCache.clear();

	if (g_ItemDropStatePath.empty()) return;

	pugi::xml_document doc;
	if (doc.load_file(g_ItemDropStatePath.c_str()) == false) return;

	pugi::xml_node root = doc.child("ItemDropRateState");
	if (!root) return;

	for (pugi::xml_node n = root.child("Rule"); n; n = n.next_sibling("Rule"))
	{
		std::string key = n.attribute("Key").as_string();
		if (key.empty()) continue;

		ITEM_DROP_RULE_STATE st;
		st.DropCountDay = n.attribute("DropCountDay").as_int(0);
		st.DropCountWeek = n.attribute("DropCountWeek").as_int(0);
		st.DropCountMonth = n.attribute("DropCountMonth").as_int(0);

		st.DayKey = n.attribute("DayKey").as_int(0);
		st.WeekKey = n.attribute("WeekKey").as_int(0);
		st.MonthKey = n.attribute("MonthKey").as_int(0);

		g_ItemDropStateCache[key] = st;
	}
}

static void SaveStateFile()
{
	if (g_ItemDropStatePath.empty()) return;

	pugi::xml_document doc;
	pugi::xml_node root = doc.append_child("ItemDropRateState");

	for (std::unordered_map<std::string, ITEM_DROP_RULE_STATE>::iterator it = g_ItemDropStateCache.begin();
		it != g_ItemDropStateCache.end(); ++it)
	{
		pugi::xml_node n = root.append_child("Rule");
		n.append_attribute("Key").set_value(it->first.c_str());

		n.append_attribute("DropCountDay").set_value(it->second.DropCountDay);
		n.append_attribute("DropCountWeek").set_value(it->second.DropCountWeek);
		n.append_attribute("DropCountMonth").set_value(it->second.DropCountMonth);

		n.append_attribute("DayKey").set_value(it->second.DayKey);
		n.append_attribute("WeekKey").set_value(it->second.WeekKey);
		n.append_attribute("MonthKey").set_value(it->second.MonthKey);
	}

	doc.save_file(g_ItemDropStatePath.c_str());
}

static void ApplyStateToRule(ITEM_DROP_RATE_INFO& rule)
{
	std::string key = MakeRuleKey(rule);
	std::unordered_map<std::string, ITEM_DROP_RULE_STATE>::iterator it = g_ItemDropStateCache.find(key);
	if (it == g_ItemDropStateCache.end()) return;

	rule.DropCountDay = it->second.DropCountDay;
	rule.DropCountWeek = it->second.DropCountWeek;
	rule.DropCountMonth = it->second.DropCountMonth;

	rule.DayKey = it->second.DayKey;
	rule.WeekKey = it->second.WeekKey;
	rule.MonthKey = it->second.MonthKey;
}

static void UpdateStateFromRule(const ITEM_DROP_RATE_INFO& rule)
{
	std::string key = MakeRuleKey(rule);
	ITEM_DROP_RULE_STATE& st = g_ItemDropStateCache[key];

	st.DropCountDay = rule.DropCountDay;
	st.DropCountWeek = rule.DropCountWeek;
	st.DropCountMonth = rule.DropCountMonth;

	st.DayKey = rule.DayKey;
	st.WeekKey = rule.WeekKey;
	st.MonthKey = rule.MonthKey;
}

//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CItemDrop::CItemDrop()
{
	m_ItemDropRateInfo.clear();
}

CItemDrop::~CItemDrop()
{
}

//////////////////////////////////////////////////////////////////////
// Period reset + limit consume
//////////////////////////////////////////////////////////////////////

void CItemDrop::UpdatePeriodKeys(ITEM_DROP_RATE_INFO& info)
{
	time_t now = time(0);
	struct tm lt;
	memset(&lt, 0, sizeof(lt));

#if defined(_WIN32)
	localtime_s(&lt, &now);
#else
	struct tm* tmp = localtime(&now);
	if (tmp != 0) lt = *tmp;
#endif

	int dayKey = MakeDayKey(lt);
	int weekKey = MakeWeekKey(lt);
	int monthKey = MakeMonthKey(lt);

	if (info.DayKey != dayKey)
	{
		info.DayKey = dayKey;
		info.DropCountDay = 0;
	}

	if (info.WeekKey != weekKey)
	{
		info.WeekKey = weekKey;
		info.DropCountWeek = 0;
	}

	if (info.MonthKey != monthKey)
	{
		info.MonthKey = monthKey;
		info.DropCountMonth = 0;
	}
}

bool CItemDrop::CheckAndConsumeLimit(ITEM_DROP_RATE_INFO& info)
{
	UpdatePeriodKeys(info);

	if (info.MaxDropDay != -1 && info.DropCountDay >= info.MaxDropDay) return false;
	if (info.MaxDropWeek != -1 && info.DropCountWeek >= info.MaxDropWeek) return false;
	if (info.MaxDropMonth != -1 && info.DropCountMonth >= info.MaxDropMonth) return false;

	if (info.MaxDropDay != -1)   info.DropCountDay++;
	if (info.MaxDropWeek != -1)  info.DropCountWeek++;
	if (info.MaxDropMonth != -1) info.DropCountMonth++;

	return true;
}

void CItemDrop::BuildValidItemList(ITEM_DROP_RATE_INFO& info)
{
	info.ValidItemIndexList.clear();

	int minId = info.ItemIDMin;
	int maxId = info.ItemIDMax;
	if (minId > maxId) std::swap(minId, maxId);

	for (int id = minId; id <= maxId; ++id)
	{
		ITEM_INFO itemInfo;
		if (gItemManager.GetInfo(id, &itemInfo) != 0)
		{
			info.ValidItemIndexList.push_back(id);
		}
	}
}

//////////////////////////////////////////////////////////////////////
// Load XML
//////////////////////////////////////////////////////////////////////

void CItemDrop::Load(char* path)
{
	pugi::xml_document doc;

	if (doc.load_file(path) == false)
	{
		ErrorMessageBox("ItemDropRate XML load failed: %s", path);
		return;
	}

	g_ItemDropStatePath = MakeStatePathFromConfigPath(path);
	LoadStateFile();

	m_ItemDropRateInfo.clear();

	pugi::xml_node root = doc.child("ItemDropRate");
	for (pugi::xml_node node = root.child("List"); node; node = node.next_sibling("List"))
	{
		ITEM_DROP_RATE_INFO info;

		info.ItemIDMin = node.attribute("ItemIDMin").as_int(0);
		info.ItemIDMax = node.attribute("ItemIDMax").as_int(0);
		info.LevelFix = node.attribute("Level").as_int(0); // ✅ NEW
		info.LevelOpRate = node.attribute("LevelOpRate").as_int(-1);
		info.SkillOpRate = node.attribute("SkillOpRate").as_int(-1);
		info.LuckOpRate = node.attribute("LuckOpRate").as_int(-1);
		info.LifeOpRate = node.attribute("LifeOpRate").as_int(-1);
		info.ExcOpRate = node.attribute("ExcOpRate").as_int(-1);
		info.AncOpRate = node.attribute("AncOpRate").as_int(-1);
		info.SocketOpRate = node.attribute("SocketOpRate").as_int(-1);

		info.Time = node.attribute("Time").as_int(0);

		info.Map = node.attribute("Map").as_int(-1);
		info.MonsterClass = node.attribute("MonterClass").as_int(-1);

		info.MonsterLevelMin = node.attribute("LevelMin").as_int(-1);
		info.MonsterLevelMax = node.attribute("LevelMax").as_int(-1);

		info.RateDrop = node.attribute("RateDrop").as_int(-1);

		info.MaxDropDay = node.attribute("MaxDropDay").as_int(-1);
		info.MaxDropWeek = node.attribute("MaxDropWeek").as_int(-1);
		info.MaxDropMonth = node.attribute("MaxDropMonth").as_int(-1);

		BuildValidItemList(info);
		UpdatePeriodKeys(info);

		ApplyStateToRule(info);
		UpdatePeriodKeys(info); // nếu đã qua ngày/tuần/tháng thì reset đúng

		m_ItemDropRateInfo.push_back(info);
	}

	LogAdd(LOG_BLUE, "[ItemDrop] Loaded %d rules from %s (state=%s)",
		(int)m_ItemDropRateInfo.size(), path, g_ItemDropStatePath.c_str());
}

//////////////////////////////////////////////////////////////////////
// Drop Item (XML only)
//////////////////////////////////////////////////////////////////////

int CItemDrop::DropItem(LPOBJ lpObj, LPOBJ lpTarget)
{
	if (gMapManager.GetMapItemDropRate(lpTarget->Map) == 0)
		return 0;

	for (size_t i = 0; i < m_ItemDropRateInfo.size(); ++i)
	{
		ITEM_DROP_RATE_INFO& rule = m_ItemDropRateInfo[i];

		if (rule.ValidItemIndexList.empty())
			continue;

		if (rule.Map != -1 && rule.Map != lpObj->Map)
			continue;

		if (rule.MonsterClass != -1 && rule.MonsterClass != lpObj->Class)
			continue;

		if (rule.MonsterLevelMin != -1 && lpObj->Level < rule.MonsterLevelMin)
			continue;

		if (rule.MonsterLevelMax != -1 && lpObj->Level > rule.MonsterLevelMax)
			continue;

		if (rule.RateDrop != -1 && (GetLargeRand() % 1000000) >= rule.RateDrop)
			continue;

		if (CheckAndConsumeLimit(rule) == false)
			continue;

		int ItemIndex = rule.ValidItemIndexList[GetLargeRand() % rule.ValidItemIndexList.size()];

		//-------------------------------------------------
		// LEVEL
		//-------------------------------------------------
		BYTE ItemLevel = 0;

		if (rule.LevelFix >= 0)
		{
			// Set cố định
			ItemLevel = (BYTE)rule.LevelFix;
		}
		else if (rule.LevelOpRate >= 0)
		{
			// Random theo OptionRate
			gItemOptionRate.GetItemOption0(rule.LevelOpRate, &ItemLevel);
		}
		else
		{
			ItemLevel = 0;
		}

		//-------------------------------------------------
		// OPTION1 (Skill)
		//-------------------------------------------------
		BYTE ItemOption1 = 0;
		if (rule.SkillOpRate >= 0)
		{
			gItemOptionRate.GetItemOption1(rule.SkillOpRate, &ItemOption1);
		}

		//-------------------------------------------------
		// OPTION2 (Luck)
		//-------------------------------------------------
		BYTE ItemOption2 = 0;
		if (rule.LuckOpRate >= 0)
		{
			gItemOptionRate.GetItemOption2(rule.LuckOpRate, &ItemOption2);
		}

		//-------------------------------------------------
		// OPTION3 (+4~+28)
		//-------------------------------------------------
		BYTE ItemOption3 = 0;
		if (rule.LifeOpRate >= 0)
		{
			gItemOptionRate.GetItemOption3(rule.LifeOpRate, &ItemOption3);
		}

		//-------------------------------------------------
		// EXCELLENT
		//-------------------------------------------------
		BYTE ItemNewOption = 0;

		if (rule.ExcOpRate >= 0)
		{
			BYTE count = 0;

			if (gItemOptionRate.GetItemOption4(rule.ExcOpRate, &count))
			{
				gItemOptionRate.MakeNewOption(ItemIndex, count, &ItemNewOption);
			}
		}
		//-------------------------------------------------
		// ANCIENT
		//-------------------------------------------------
		BYTE ItemSetOption = 0;
		if (rule.AncOpRate >= 0)
		{
			gItemOptionRate.GetItemOption5(rule.AncOpRate, &ItemSetOption);
			gItemOptionRate.MakeSetOption(ItemIndex, ItemSetOption, &ItemSetOption);
		}

		//-------------------------------------------------
		// SOCKET
		//-------------------------------------------------
		BYTE ItemSocketOption[MAX_SOCKET_OPTION] = { 0xFF,0xFF,0xFF,0xFF,0xFF };

		if (rule.SocketOpRate >= 0)
		{
			gItemOptionRate.GetItemOption6(rule.SocketOpRate, &ItemSocketOption[0]);
			gItemOptionRate.MakeSocketOption(ItemIndex, ItemSocketOption[0], &ItemSocketOption[0]);
		}


		GDCreateItemSendLock(
			lpTarget->Index,
			lpObj->Map,
			(BYTE)lpObj->X,
			(BYTE)lpObj->Y,
			ItemIndex,
			ItemLevel,
			0,
			ItemOption1,
			ItemOption2,
			ItemOption3,
			lpTarget->Index,
			ItemNewOption,
			ItemSetOption,
			0,
			0,
			ItemSocketOption,
			0xFF,
			(rule.Time > 0) ? ((DWORD)time(0) + rule.Time) : 0
		);

		UpdateStateFromRule(rule);
		SaveStateFile();

		gLog.Output(LOG_DROP,
			"[XMLDrop] Dropped [%s] Index:%d Map:%d X:%d Y:%d Rate:%d Limit(D/W/M)=%d/%d/%d Used=%d/%d/%d",
			gItemManager.GetItemName(ItemIndex),
			ItemIndex,
			lpObj->Map,
			lpObj->X,
			lpObj->Y,
			rule.RateDrop,
			rule.MaxDropDay, rule.MaxDropWeek, rule.MaxDropMonth,
			rule.DropCountDay, rule.DropCountWeek, rule.DropCountMonth
		);

		return 1;
	}

	return 0;
}