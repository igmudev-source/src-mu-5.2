// ItemBag.cpp (XML ADVANCED VERSION 2)
#include "stdafx.h"
#include "ItemBag.h"
#include "DSProtocol.h"
#include "ItemOptionRate.h"
#include "ItemManager.h"
#include "JewelOfHarmonyOption.h"
#include "Map.h"
#include "Protocol.h"
#include "ServerInfo.h"
#include "SetItemType.h"
#include "SocketItemOption.h"
#include "SocketItemType.h"
#include "Util.h"
#include "RandomManager.h"
#include "Log.h"
#include "MapManager.h"
#include "pugixml.hpp"
#include <ctime>

CItemBag gItemBag;

CItemBag::CItemBag()
{
	this->Init();
}

CItemBag::~CItemBag()
{
}

void CItemBag::Init()
{
	memset(this->m_EventName, 0, sizeof(this->m_EventName));
	this->m_ItemRate = 0;
	this->m_MoneyDrop = 0;
	this->m_BagUseEffect = 0;

	memset(&this->m_Reward, 0, sizeof(this->m_Reward));
	this->m_Allows.clear();
}

static int XmlAttrInt(const pugi::xml_node& n, const char* name, int def)
{
	pugi::xml_attribute a = n.attribute(name);
	return (a ? a.as_int(def) : def);
}

static void XmlAttrStr(const pugi::xml_node& n, const char* name, char* out, int outSize, const char* def)
{
	pugi::xml_attribute a = n.attribute(name);
	const char* s = (a ? a.as_string(def) : def);
	strcpy_s(out, outSize, s);
}

void CItemBag::Load(char* path)
{
	this->Init();

	pugi::xml_document doc;
	pugi::xml_parse_result res = doc.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("ItemBag XML load failed: %s (error: %s)", path, res.description());
		return;
	}

	pugi::xml_node root = doc.child("ItemBag");
	if (!root)
	{
		ErrorMessageBox("ItemBag XML missing <ItemBag> root: %s", path);
		return;
	}

	// BagConfig
	{
		pugi::xml_node cfg = root.child("BagConfig");
		if (!cfg)
		{
			ErrorMessageBox("ItemBag XML missing <BagConfig>: %s", path);
			return;
		}

		XmlAttrStr(cfg, "Name", this->m_EventName, sizeof(this->m_EventName), "noname");
		this->m_ItemRate = XmlAttrInt(cfg, "ItemRate", 100);
		this->m_MoneyDrop = XmlAttrInt(cfg, "MoneyDrop", 0);
		this->m_BagUseEffect = XmlAttrInt(cfg, "BagUseEffect", 0);

		if (this->m_ItemRate < 0) this->m_ItemRate = 0;
		if (this->m_ItemRate > 100) this->m_ItemRate = 100;
	}

	// Reward (parse + store)
	{
		pugi::xml_node rw = root.child("Reward");
		if (rw)
		{
			this->m_Reward.Type = XmlAttrInt(rw, "Type", 0);
			this->m_Reward.WCoinC = XmlAttrInt(rw, "WCoinC", 0);
			this->m_Reward.WCoinP = XmlAttrInt(rw, "WCoinP", 0);
			this->m_Reward.GoblinPoint = XmlAttrInt(rw, "GoblinPoint", 0);
		}
	}

	// DropAllow groups
	for (pugi::xml_node a = root.child("DropAllow"); a; a = a.next_sibling("DropAllow"))
	{
		ITEM_BAG_XML_ALLOW allow;
		memset(&allow, 0, sizeof(allow));

		allow.BagUseRate = XmlAttrInt(a, "BagUseRate", 10000);
		allow.MapNumber = XmlAttrInt(a, "MapNumber", -1);

		allow.DW = XmlAttrInt(a, "DW", 1);
		allow.DK = XmlAttrInt(a, "DK", 1);
		allow.FE = XmlAttrInt(a, "FE", 1);
		allow.MG = XmlAttrInt(a, "MG", 1);
		allow.DL = XmlAttrInt(a, "DL", 1);
		allow.SUM = XmlAttrInt(a, "SUM", 1);
		allow.RF = XmlAttrInt(a, "RF", 1);

		if (allow.BagUseRate < 0) allow.BagUseRate = 0;
		if (allow.BagUseRate > 10000) allow.BagUseRate = 10000;

		for (pugi::xml_node d = a.child("Drop"); d; d = d.next_sibling("Drop"))
		{
			ITEM_BAG_XML_DROP_GROUP dg;
			dg.Rate = XmlAttrInt(d, "Rate", 0);
			dg.Count = XmlAttrInt(d, "Count", 1);

			if (dg.Rate < 0) dg.Rate = 0;
			if (dg.Rate > 10000) dg.Rate = 10000;
			if (dg.Count < 1) dg.Count = 1;

			for (pugi::xml_node it = d.child("Item"); it; it = it.next_sibling("Item"))
			{
				ITEM_BAG_XML_ITEM xi;
				memset(&xi, 0, sizeof(xi));

				// bạn dùng Group/Index (không dùng Cat)
				xi.Group = XmlAttrInt(it, "Group", 0);
				xi.Index = XmlAttrInt(it, "Index", 0);
				xi.ExcOp = XmlAttrInt(it, "ExcOp", -1);

				xi.Level = XmlAttrInt(it, "Level", 0);
				xi.Duration = XmlAttrInt(it, "Duration", -1);

				xi.LevelOption = XmlAttrInt(it, "LevelOption", -1);
				xi.SkillOption = XmlAttrInt(it, "SkillOption", -1);
				xi.LuckOption = XmlAttrInt(it, "LuckOption", -1);
				xi.JoLOption = XmlAttrInt(it, "JoLOption", -1);
				xi.ExcOption = XmlAttrInt(it, "ExcOption", -1);
				xi.SetOption = XmlAttrInt(it, "SetOption", -1);
				xi.SocketOption = XmlAttrInt(it, "SocketOption", -1);

				xi.Time = XmlAttrInt(it, "Time", 0);
				xi.Lock = XmlAttrInt(it, "Lock", 0);
				xi.Class[0] = XmlAttrInt(it, "DW", 1);
				xi.Class[1] = XmlAttrInt(it, "DK", 1);
				xi.Class[2] = XmlAttrInt(it, "ELF", 1);
				xi.Class[3] = XmlAttrInt(it, "MG", 1);
				xi.Class[4] = XmlAttrInt(it, "DL", 1);
				xi.Class[5] = XmlAttrInt(it, "SUM", 1);
				xi.Class[6] = XmlAttrInt(it, "RF", 1);

				dg.Items.push_back(xi);
			}

			allow.Drops.push_back(dg);
		}

		this->m_Allows.push_back(allow);
	}

	// log
	gLog.Output(LOG_GENERAL, "[ItemBag-XML] Loaded: %s | Allows=%d", this->m_EventName, (int)this->m_Allows.size());
}

bool CItemBag::RollRate10000(int rate) const
{
	if (rate <= 0) return false;
	if (rate >= 10000) return true;
	return ((GetLargeRand() % 10000) < rate);
}

int CItemBag::RandRange(int minv, int maxv) const
{
	if (minv >= maxv) return minv;
	return minv + (GetLargeRand() % ((maxv - minv) + 1));
}

bool CItemBag::CheckAllowForObj(const ITEM_BAG_XML_ALLOW& a, LPOBJ lpObj, int map) const
{
	if (a.MapNumber != -1 && a.MapNumber != map)
		return false;

	// BagUseRate roll
	if (!this->RollRate10000(a.BagUseRate))
		return false;

	// Class allow:
	// NOTE: tuỳ source, Class mapping có thể khác.
	// Thông dụng: lpObj->Class: 0 DW, 1 DK, 2 FE, 3 MG, 4 DL, 5 SUM, 6 RF
	// Change nếu source bạn khác.
	int cls = lpObj->Class;

	int rule = 0;
	switch (cls)
	{
	case 0: rule = a.DW; break;
	case 1: rule = a.DK; break;
	case 2: rule = a.FE; break;
	case 3: rule = a.MG; break;
	case 4: rule = a.DL; break;
	case 5: rule = a.SUM; break;
	case 6: rule = a.RF; break;
	default:
		return false;
	}

	// (*) nếu config cấp 1 thì cấp cao hơn tự nhận
	// -> cách làm đơn giản: chỉ cần rule != 0 là cho phép
	return (rule != 0);
}

int CItemBag::MakeExcellentOption_ByCount(int excCount)
{
	if (excCount <= 0) return 0;

	int count = 0;
	int NewOption = 0;

	while (true)
	{
		if (count >= excCount || count >= MAX_EXC_OPTION)
		{
			break;
		}

		int value = 1 << (GetLargeRand() % MAX_EXC_OPTION);

		if ((NewOption & value) == 0)
		{
			NewOption |= value;
			count++;
		}
	}
	return NewOption;
}

int CItemBag::MakeSetOption_LogicOld(int itemIndex, int setMode)
{
	// setMode:
	//  -1: random theo logic set cũ (nếu item thuộc set)
	//   0: off
	//   1: force "bật set" (nhưng vẫn cần item thuộc set)
	if (setMode == 0)
		return 0;

	// nếu force hoặc random: dùng logic cũ giống GetItemSetOption
	int SetOption = 0;

	for (int n = 0; n < MAX_SET_ITEM_OPTION_INDEX; n++)
	{
		if (gSetItemType.GetSetItemOptionIndex(itemIndex, n) <= 0)
			continue;

		SetOption = ((SetOption == 0) ? (n + 1) : (((GetLargeRand() % 2) == 0) ? (n + 1) : SetOption));
	}

	if (SetOption == 0)
		return 0;

	// bật level set
	if ((GetLargeRand() % 100) < 80)
	{
		SetOption |= 4;
	}
	else
	{
		SetOption |= 8;
	}

	return SetOption;
}

void CItemBag::MakeSocketOptions(int itemIndex, int socketCount, BYTE SocketOption[MAX_SOCKET_OPTION])
{
	for (int i = 0; i < MAX_SOCKET_OPTION; i++)
	{
		SocketOption[i] = SOCKET_ITEM_OPTION_NONE;
	}

	if (gSocketItemType.CheckSocketItemType(itemIndex) == 0)
		return;

	// socketCount:
	// -1: random theo ItemOptionRate (HOOK) -> ở đây ta fallback giống logic cũ "auto 1 socket"
	//  0: none
	//  1..5: force bấy nhiêu socket (0xFE)
	if (socketCount < 0)
	{
		// Fallback safe: tạo socket option tự động như code cũ khi SocketOption==0
		gItemOptionRate.GetItemOption6(0, &SocketOption[0]);
		gItemOptionRate.MakeSocketOption(itemIndex, SocketOption[0], &SocketOption[0]);
		return;
	}

	if (socketCount == 0)
		return;

	if (socketCount > MAX_SOCKET_OPTION)
		socketCount = MAX_SOCKET_OPTION;

	for (int n = 0; n < socketCount; n++)
	{
		SocketOption[n] = 0xFE;
	}
}


bool CItemBag::MakeItemFromXml(LPOBJ lpObj, const ITEM_BAG_XML_ITEM& xi, CItem& outItem)
{
	int itemIndex = SafeGetItem(GET_ITEM(xi.Group, xi.Index));
	if (itemIndex < 0)
		return false;

	//------------------------------------
	// 1️⃣ LEVEL (+0~+15)
	//------------------------------------
	int level = 0;

	if (xi.Level >= 0)
	{
		// Set cố định
		level = xi.Level;
	}
	else
	{
		// Random theo OptionRate Option0
		if (xi.LevelOption >= 0)
		{
			BYTE randLevel = 0;

			if (gItemOptionRate.GetItemOption0(xi.LevelOption, &randLevel))
			{
				level = randLevel;   // 0~15
			}
			else
			{
				level = 0;
			}
		}
		else
		{
			level = 0;
		}
	}

	//------------------------------------
	// 2️⃣ OPTION3 (+4~+28)
	//------------------------------------
	int Option3 = 0;

	if (xi.JoLOption >= 0)
	{
		BYTE randOpt = 0;

		if (gItemOptionRate.GetItemOption3(xi.JoLOption, &randOpt))
		{
			Option3 = randOpt;
		}
	}

//------------------------------------
// 3️⃣ SKILL
//------------------------------------
int Option1 = 0;

if (xi.SkillOption >= 0)
{
    BYTE op = 0;

    gItemOptionRate.GetItemOption1(xi.SkillOption, &op);

    Option1 = op;
}

	//------------------------------------
	// 4️⃣ LUCK
	//------------------------------------
	int Option2 = 0;

	if (xi.LuckOption >= 0)
	{
		BYTE op = 0;

		if (gItemOptionRate.GetItemOption2(xi.LuckOption, &op))
		{
			Option2 = op;
		}
	}


	//------------------------------------
// 5️⃣ EXCELLENT
//------------------------------------
	int NewOption = 0;

	// Nếu ExcOp > 0 → dùng cố định
	if (xi.ExcOp > 0)
	{
		NewOption = xi.ExcOp;

		if (NewOption != 0)
		{
			Option1 = 1; // exc có skill
		}
	}
	else
	{
		// Nếu ExcOp = 0 hoặc -1 → dùng random
		if (xi.ExcOption >= 0)
		{
			BYTE count = 0;

			if (gItemOptionRate.GetItemOption4(xi.ExcOption, &count))
			{
				gItemOptionRate.MakeNewOption(itemIndex, count, (BYTE*)&NewOption);

				if (NewOption != 0)
				{
					Option1 = 1;
				}
			}
		}
	}


	//------------------------------------
	// 6️⃣ SET
	//------------------------------------
	int SetOption = 0;

	if (xi.SetOption >= 0)
	{
		BYTE setValue = 0;

		if (gItemOptionRate.GetItemOption5(xi.SetOption, &setValue))
		{
			gItemOptionRate.MakeSetOption(itemIndex, setValue, (BYTE*)&SetOption);
		}
	}

	//------------------------------------
	// 7️⃣ SOCKET
	//------------------------------------
	BYTE SocketOption[MAX_SOCKET_OPTION];
	memset(SocketOption, 0xFF, sizeof(SocketOption));

	if (xi.SocketOption >= 0)
	{
		BYTE socketCount = 0;

		if (gItemOptionRate.GetItemOption6(xi.SocketOption, &socketCount))
		{
			gItemOptionRate.MakeSocketOption(itemIndex, socketCount, SocketOption);
		}
	}

	//------------------------------------
	// Convert
	//------------------------------------
	outItem.Convert(
		itemIndex,
		Option1,
		Option2,
		Option3,
		NewOption,
		SetOption,
		0,                  // JoH (không dùng)
		0,
		SocketOption,
		0xFF);

	// Set level sau convert
	outItem.m_Level = level;

	//------------------------------------
	// Durability
	//------------------------------------
	if (xi.Duration >= 0)
	{
		outItem.m_Durability = (float)xi.Duration;
	}

	//------------------------------------
	// Period Time
	//------------------------------------
	if (xi.Time > 0)
	{
		outItem.m_IsPeriodicItem = true;
		outItem.m_PeriodicItemTime = xi.Time;
		outItem.m_LoadPeriodicItem = 1;
	}
	else
	{
		outItem.m_IsPeriodicItem = false;
		outItem.m_PeriodicItemTime = 0;
		outItem.m_LoadPeriodicItem = 0;
	}

	return true;
}


void CItemBag::SendCreateItem(LPOBJ lpObj, int map, int x, int y, CItem& item, int timeSeconds, int lock)
{
	DWORD expireTime = (timeSeconds > 0) ? ((DWORD)time(0) + (DWORD)timeSeconds) : 0;

	// ⭐ THÊM DÒNG NÀY
	item.m_IsLockItem = lock;

	GDCreateItemSendLock(
		lpObj->Index, map, x, y,
		item.m_Index, (BYTE)item.m_Level, 0,
		item.m_Option1, item.m_Option2, item.m_Option3,
		lpObj->Index,
		item.m_NewOption, item.m_SetOption,
		item.m_JewelOfHarmonyOption,
		item.m_ItemOptionEx,
		item.m_SocketOption,
		item.m_SocketOptionBonus,
		expireTime,
		lock
	);
}

bool CItemBag::GiveRewardCoins(LPOBJ lpObj)
{
	if (lpObj == 0) return false;

	int wc = this->m_Reward.WCoinC;
	int wp = this->m_Reward.WCoinP;
	int gp = this->m_Reward.GoblinPoint;

	if (wc <= 0 && wp <= 0 && gp <= 0)
		return false;

	// Hàm này bạn đã search thấy đang dùng ở nhiều event -> chuẩn hệ của bạn
	GDSetCoinSend(lpObj->Index, wc, wp, gp, "ItemBagReward");

	// (tuỳ source có cần gửi lại info coin cho client hay không)
	// Nếu bạn có hàm send coin riêng thì gọi thêm ở đây.

	return true;
}


bool CItemBag::DropByAllow(LPOBJ lpObj, const ITEM_BAG_XML_ALLOW& allow, int map, int x, int y)
{
	if (allow.Drops.empty())
		return false;

	// Reward type
	// 0: item only
	// 1: coin only
	// 2: coin + item
	// 3: drop đủ set theo class (HOOK)
	if (this->m_Reward.Type == 1)
	{
		this->GiveRewardCoins(lpObj);
		return true;
	}
	else if (this->m_Reward.Type == 2)
	{
		this->GiveRewardCoins(lpObj);
		// tiếp tục drop item
	}
	else if (this->m_Reward.Type == 3)
	{
		// HOOK: drop full set theo class
		// Bạn muốn kiểu nào (set list theo class / auto set item type) thì mình nối.
		// Tạm thời fallback: drop item như bình thường.
	}

	// Chọn Drop group theo Rate (weighted)
	int total = 0;
	for (size_t i = 0; i < allow.Drops.size(); i++)
		total += allow.Drops[i].Rate;

	if (total <= 0)
		return false;

	int roll = GetLargeRand() % total;
	size_t pick = 0;

	for (size_t i = 0; i < allow.Drops.size(); i++)
	{
		if (roll < allow.Drops[i].Rate)
		{
			pick = i;
			break;
		}
		roll -= allow.Drops[i].Rate;
	}

	const ITEM_BAG_XML_DROP_GROUP& dg = allow.Drops[pick];
	if (dg.Items.empty())
		return false;

	for (int n = 0; n < dg.Count; n++)
	{
		int px = x;
		int py = y;

		if (dg.Count > 1 || (gMap[map].CheckAttr(px, py, 4) != 0 || gMap[map].CheckAttr(px, py, 8) != 0))
		{
			if (this->GetRandomItemDropLocation(map, &px, &py, 2, 2, 10) == 0)
			{
				px = lpObj->X;
				py = lpObj->Y;
			}
		}

		// Giữ logic cũ: ItemRate quyết định drop item hay zen
		if ((GetLargeRand() % 100) >= this->m_ItemRate)
		{
			if (this->m_MoneyDrop > 0)
			{
				gMap[map].MoneyItemDrop(this->m_MoneyDrop, px, py);
			}
			continue;
		}

		// Lọc item theo class giống Mốc Nạp
		std::vector<int> itemCandidates;

		int cls = lpObj->Class % 16;

		for (int i = 0; i < (int)dg.Items.size(); i++)
		{
			if (dg.Items[i].Class[cls] != 0)
			{
				itemCandidates.push_back(i);
			}
		}

		if (itemCandidates.empty())
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
				"Class nay khong co item trong box");

			return false;
		}
		const ITEM_BAG_XML_ITEM& xi =
			dg.Items[itemCandidates[GetLargeRand() % itemCandidates.size()]];


		CItem item;
		if (this->MakeItemFromXml(lpObj, xi, item))
		{
			this->SendCreateItem(lpObj, map, px, py, item, xi.Time, xi.Lock);


#if LOCKITEM
			if (xi.Lock != 0)
			{
				// tìm item vừa drop trên map để set flag
				for (int i = 0; i < MAX_MAP_ITEM; i++)
				{
					CMapItem* pMapItem = &gMap[map].m_Item[i];

					if (pMapItem->IsItem() &&
						pMapItem->m_UserIndex == lpObj->Index &&
						pMapItem->m_Index == item.m_Index &&
						pMapItem->m_Level == item.m_Level)
					{
						pMapItem->m_BagLock = 1;
						break;
					}
				}
			}
#endif

			gLog.Output(LOG_ITEMBAG,
				"[ItemBag-XML][%s][%s][%s] %s +%d dur[%.0f] opt[%d,%d,%d] exc[%d] set[%d] joH[%d] sk[%03d,%03d,%03d,%03d,%03d] Lock[%d] Time[%d]",
				gMapManager.GetMapName(gMap[map].m_MapNumber),
				lpObj->Account,
				lpObj->Name,
				gItemManager.GetItemName(item.m_Index),
				item.m_Level,
				item.m_Durability,
				item.m_Option1,
				item.m_Option2,
				item.m_Option3,
				item.m_NewOption,
				item.m_SetOption,
				item.m_JewelOfHarmonyOption,
				item.m_SocketOption[0],
				item.m_SocketOption[1],
				item.m_SocketOption[2],
				item.m_SocketOption[3],
				item.m_SocketOption[4],
				item.m_IsLockItem,
				xi.Time);
		}
	}

	return true;
}

bool CItemBag::DropItem(LPOBJ lpObj, int map, int x, int y)
{
	if (this->m_Allows.empty())
		return false;

	// Tìm các allow hợp lệ rồi chọn ngẫu nhiên 1 allow trong số allow pass
	std::vector<int> candidates;
	candidates.reserve(this->m_Allows.size());

	for (int i = 0; i < (int)this->m_Allows.size(); i++)
	{
		if (this->CheckAllowForObj(this->m_Allows[i], lpObj, map))
		{
			candidates.push_back(i);
		}
	}

	if (candidates.empty())
		return false;

	const ITEM_BAG_XML_ALLOW& allow = this->m_Allows[candidates[GetLargeRand() % candidates.size()]];

	bool ok = this->DropByAllow(lpObj, allow, map, x, y);

	// BagUseEffect -> firework giống logic cũ
	if (ok && this->m_BagUseEffect != 0)
	{
		GCFireworksSend(lpObj, lpObj->X, lpObj->Y);
	}

	return ok;
}


bool CItemBag::DropInventoryItem(LPOBJ lpObj, int map, int x, int y)
{
	if (lpObj == 0)
		return false;

	if (this->m_Allows.empty())
		return false;

	// Tìm allow hợp lệ
	ITEM_BAG_XML_ALLOW* pAllow = NULL;

	for (int i = 0; i < (int)this->m_Allows.size(); i++)
	{
		if (this->CheckAllowForObj(this->m_Allows[i], lpObj, map))
		{
			pAllow = &this->m_Allows[i];
			break;
		}
	}

	// Không có allow phù hợp
	if (pAllow == NULL)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
			"Class nay khong co item trong box");
		return false;
	}

	if (pAllow->Drops.empty())
		return false;

	ITEM_BAG_XML_DROP_GROUP& dg = pAllow->Drops[0];

	if (dg.Items.empty())
		return false;

	int cls = lpObj->Class % 16;

	// ===== FIX RANDOM =====
	std::vector<int> candidates;

	for (int i = 0; i < (int)dg.Items.size(); i++)
	{
		int allow = 0;

		switch (cls)
		{
		case 0: allow = dg.Items[i].Class[0]; break; // DW
		case 1: allow = dg.Items[i].Class[1]; break; // DK
		case 2: allow = dg.Items[i].Class[2]; break; // ELF
		case 3: allow = dg.Items[i].Class[3]; break; // MG
		case 4: allow = dg.Items[i].Class[4]; break; // DL
		case 5: allow = dg.Items[i].Class[5]; break; // SUM
		case 6: allow = dg.Items[i].Class[6]; break; // RF
		default: allow = 0; break;
		}

		if (allow == 1)
		{
			candidates.push_back(i);
		}
	}

	// Không có item hợp class
	if (candidates.empty())
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
			"Class nay khong co item trong box");
		return false;
	}

	// Random 1 item trong danh sách hợp lệ
	ITEM_BAG_XML_ITEM& xi =
		dg.Items[candidates[GetLargeRand() % candidates.size()]];

	// Tạo item
	CItem item;

	if (!this->MakeItemFromXml(lpObj, xi, item))
		return false;

	BYTE slot = gItemManager.InventoryInsertItem(lpObj->Index, item);

	if (slot != 0xFF)
	{
		gItemManager.GCItemModifySend(lpObj->Index, slot);
	}
	else
	{
		this->SendCreateItem(lpObj, map, lpObj->X, lpObj->Y,
			item, xi.Time, xi.Lock);

		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
			"Thung do day - vui long sap xep lai !");
	}

	return true;
}

bool CItemBag::GetRandomItemDropLocation(int map, int* ox, int* oy, int tx, int ty, int count)
{
	int x = (*ox);
	int y = (*oy);

	tx = ((tx < 1) ? 1 : tx);
	ty = ((ty < 1) ? 1 : ty);

	for (int n = 0; n < count; n++)
	{
		(*ox) = ((GetLargeRand() % (tx + 1)) * ((GetLargeRand() % 2 == 0) ? -1 : 1)) + x;
		(*oy) = ((GetLargeRand() % (ty + 1)) * ((GetLargeRand() % 2 == 0) ? -1 : 1)) + y;

		if (gMap[map].CheckAttr((*ox), (*oy), 4) == 0 && gMap[map].CheckAttr((*ox), (*oy), 8) == 0)
		{
			return true;
		}
	}

	return false;
}

// =======================================
// LEGACY FUNCTIONS FOR OLD SYSTEM
// =======================================

int CItemBag::GetItemNewOption_Mix(int value)
{
	// XML system không dùng mix exc kiểu cũ
	return value;
}

bool CItemBag::GetItem(LPOBJ lpObj, CItem* lpItem)
{
	// Không dùng — tránh crash linker
	return false;
}