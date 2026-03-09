#include "stdafx.h"
#include "IGMU_EventTime.h"
#include "MemScript.h"
#include "Util.h"
#include "Notice.h"
#include "DSProtocol.h"
#include "EffectManager.h"
#include "Map.h"
#include "MemScript.h"
#include "Notice.h"
#include "Util.h"
#include "ItemOptionRate.h"
#include "ObjectManager.h"
#include "Guild.h"
#include "Move.h"
#include "Monster.h"
#include "ItemBagManager.h"
#include "Party.h"
#include "CashShop.h"
#include "MapServerManager.h"
#include "ServerInfo.h"
#include "CustomMonster.h"

CIGMUEventTime gIGMU_EventTime;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CIGMUEventTime::CIGMUEventTime()
{
	this->Init();
}


CIGMUEventTime::~CIGMUEventTime()
{
}

void CIGMUEventTime::Init()
{

}

void CIGMUEventTime::LoadFileXML(char* FilePath)
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}

	pugi::xml_node oEventTime = file.child("EventTime");
	if (!oEventTime) {
		ErrorMessageBox("File %s is missing EventTime node.", FilePath);
		return;
	}

	this->Enable = oEventTime.attribute("Enable").as_int();

	this->m_DataXTEvent.clear();
	pugi::xml_node ConfigEvent = oEventTime.child("TimeEventConfig");
	if (!ConfigEvent) {
		ErrorMessageBox("File %s is missing TimeEventConfig node.", FilePath);
		return;
	}

	int IndexMocNap = 1;
	for (pugi::xml_node Event = ConfigEvent.child("Event"); Event; Event = Event.next_sibling("Event"))
	{
		XT_EVENT_TIME infoData = { 0 };
		infoData.IndexEvent = IndexMocNap++;

		infoData.TypeEvent = Event.attribute("TypeEvent").as_int();
		infoData.TimeSlot = Event.attribute("TimeSlot").as_int();
		infoData.IndexBoss = Event.attribute("IndexBoss").as_int();
		infoData.IndexItemBag = Event.attribute("IndexItemBag").as_int();
		infoData.GateMove[0] = Event.attribute("GateMove1").as_int();
		infoData.GateMove[1] = Event.attribute("GateMove2").as_int();
		infoData.GateMove[2] = Event.attribute("GateMove3").as_int();
		infoData.SizeBoss = Event.attribute("SizeBoss").as_float();

		strncpy_s(infoData.NameEvent, Event.attribute("Name").as_string(), sizeof(infoData.NameEvent) - 1);
		infoData.NameEvent[sizeof(infoData.NameEvent) - 1] = '\0'; // Ensure null-termination

		this->m_DataXTEvent.insert(std::make_pair(infoData.IndexEvent, infoData));
		//LogAdd(LOG_RED, "[EventTime] [%s] Size %d ", infoData.NameEvent, this->m_DataXTEvent.size());
	}

	LogAdd(LOG_BLUE, "[EventTime] [%d] Size %d ", this->Enable, this->m_DataXTEvent.size());
}


void CIGMUEventTime::UserSendClientInfo(int aIndex)
{

	if (gObj[aIndex].Type != OBJECT_USER)
	{
		return;
	}

	if (gObjIsConnected(aIndex) == false)
	{
		return;
	}
	if (gObj[aIndex].IsBot >= 1)
	{
		return;
	}
	BYTE send[4096];
	PMSG_XTEVENT_SEND pMsg = { 0 };
	// ---
	pMsg.header.set(0xD7, 0x41, 0);

	int size = sizeof(pMsg);

	pMsg.count = 0;


	for (std::map<int, XT_EVENT_TIME>::iterator it = this->m_DataXTEvent.begin(); it != this->m_DataXTEvent.end(); it++)
	{
		if (it == this->m_DataXTEvent.end())
		{
			break;
		}
		SendEventTime info;
		info.IndexEvent = it->second.IndexEvent;;
		memset(info.EventName, 0, sizeof(info.EventName));
		memcpy(info.EventName, it->second.NameEvent, sizeof(info.EventName));

		//if (it->second.TypeEvent == 0)
		//{
		//	// Mảng ánh xạ giữa TimeSlot và các chỉ số tương ứng
		//	int timeSlot = it->second.TimeSlot;

		//	// Kiểm tra xem timeSlot có hợp lệ không (0, 1, 2)
		//	if (timeSlot >= 0 && timeSlot <= 20)
		//	{
		//		info.TimeBoss = gEventName.GlobalRemainTime(timeSlot);
		//	}
		//	else
		//	{
		//		info.TimeBoss = -1;
		//	}
		//}

		
		if (it->second.TypeEvent == 0)
		{
			info.TimeBoss = gEventName.GlobalRemainTime(it->second.TimeSlot);
		}
		else if (it->second.TypeEvent == 1)
		{
			info.TimeBoss = gEventName.InvasionRemainTime(it->second.TimeSlot);
		}
		else if (it->second.TypeEvent == 2)
		{
			info.TimeBoss = gEventName.ArenaRemainTime(it->second.TimeSlot);
		}
		info.MoveGate[0] = it->second.GateMove[0];
		info.MoveGate[1] = it->second.GateMove[1];
		info.MoveGate[2] = it->second.GateMove[2];
		info.IndexBag = it->second.IndexItemBag;
		info.IndexBoss = it->second.IndexBoss;
		info.Coin[0] = gCustomMonster.GetCoin(0, it->second.IndexBoss);
		info.Coin[1] = gCustomMonster.GetCoin(1, it->second.IndexBoss);
		info.Coin[2] = gCustomMonster.GetCoin(2, it->second.IndexBoss);

		if (it->second.SizeBoss == 0)
		{
			info.SizeBoss = 0.9;
		}
		else
		{
			info.SizeBoss = it->second.SizeBoss;
		}
		if ((size + sizeof(info) >= 4096))
		{
			break;
		}
		pMsg.count++;
		memcpy(&send[size], &info, sizeof(info));
		size += sizeof(info);
	}
	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);
	// ---
	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}


void CIGMUEventTime::SendInfoItemBag(int aIndex, int BagId)
{
	if (gObj[aIndex].Type != OBJECT_USER)
		return;

	if (gObjIsConnected(aIndex) == false)
		return;

	if (gObj[aIndex].IsBot >= 1)
		return;

	BYTE send[4096];
	PMSG_XTEVENT_SEND pMsg = { 0 };
	pMsg.header.set(0xD7, 0x42, 0);

	int size = sizeof(pMsg);
	pMsg.count = 0;

	for (auto it = gItemBagManager.m_ItemBagManagerInfo.begin();
		it != gItemBagManager.m_ItemBagManagerInfo.end(); ++it)
	{
		if (it->second.Index != -1 && it->second.Index == BagId)
		{
			// ===== XML BAG VERSION (NO auto / NO range-for) =====
			for (size_t a = 0; a < it->second.ItemBag.m_Allows.size(); a++)
			{
				ITEM_BAG_XML_ALLOW& allow = it->second.ItemBag.m_Allows[a];

				for (size_t d = 0; d < allow.Drops.size(); d++)
				{
					ITEM_BAG_XML_DROP_GROUP& dg = allow.Drops[d];

					for (size_t x2 = 0; x2 < dg.Items.size(); x2++)
					{
						ITEM_BAG_XML_ITEM& xi = dg.Items[x2];

						ITEM_BAG_INFO_SEND info;

						info.Index = GET_ITEM(xi.Group, xi.Index);
						info.MinLevel = xi.Level;
						info.MaxLevel = xi.Level;

						info.Option1 = xi.SkillOption;
						info.Option2 = xi.LuckOption;
						info.Option3 = xi.LevelOption;

						info.NewOption = xi.ExcOption;
						info.SetOption = xi.SetOption;
						info.SocketOption = xi.SocketOption;

						if ((size + sizeof(info) >= sizeof(send)))
							break;

						pMsg.count++;
						memcpy(&send[size], &info, sizeof(info));
						size += sizeof(info);
					}
				}
			}
		}
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);
	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));

	DataSend(aIndex, send, size);
}