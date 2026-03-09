#include "stdafx.h"
#include "IGMU_ChangeReset.h"
#include "BonusManager.h"
#include "CrywolfSync.h"
#include "DSProtocol.h"
#include "ItemManager.h"
#include "ItemOptionRate.h"
#include "MemScript.h"
#include "Monster.h"
#include "RandomManager.h"
#include "Util.h"
#include "MapManager.h"
#include "ItemBagManager.h"
#include "CommandManager.h"
#include "ObjectManager.h"
#include "Notice.h"

CXTChangeReset gIGMUChangeReset;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CXTChangeReset::CXTChangeReset() // OK
{
}

CXTChangeReset::~CXTChangeReset() // OK
{

}

void CXTChangeReset::Load(char* path) // OK
{
	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(path);

	if (res.status != pugi::status_ok)
	{
		ErrorMessageBox("File %s load fail. Error: %s", path, res.description());
		return;
	}



	this->m_XTResetChangeInfo.clear();

	pugi::xml_node XTChangeReset = file.child("ResetChange");
	this->Enable = XTChangeReset.attribute("Enable").as_int();
	//= Mess Load
	pugi::xml_node Message = XTChangeReset.child("MessageInfo");
	for (pugi::xml_node msg = Message.child("Message"); msg; msg = msg.next_sibling())
	{
		RESET_MSG info;

		info.Index = msg.attribute("Index").as_int();

		strncpy_s(info.Message, msg.attribute("Text").as_string(), sizeof(info.Message));

		this->m_MessageInfoBP.insert(std::pair<int, RESET_MSG>(info.Index, info));
	}


	for (pugi::xml_node RuleDrop = XTChangeReset.child("Config"); RuleDrop; RuleDrop = RuleDrop.next_sibling())
	{
		for (pugi::xml_node Item = RuleDrop.child("ResetConfig"); Item; Item = Item.next_sibling())
		{
			CHANGE_RESTINFO info;
			info.Reset = Item.attribute("Reset").as_int();
			info.ReqFreePoint = Item.attribute("ReqFreePoint").as_int();
			info.RewardWC = Item.attribute("RewardWC").as_int();
			info.RewardWP = Item.attribute("RewardWP").as_int();
			info.RewardGP = Item.attribute("RewardGP").as_int();
			info.RewradBag = Item.attribute("RewradBag").as_int();
			strcpy_s(info.Command, Item.attribute("Command").as_string());
			this->m_XTResetChangeInfo.push_back(info);
		}
	}
	if (this->Enable == 1)
	{
		LogAdd(LOG_RED, "Change RS Active Size %d", this->m_XTResetChangeInfo.size());
	}
}


char* CXTChangeReset::GetMessage(int index) // OK
{
	std::map<int, RESET_MSG>::iterator it = this->m_MessageInfoBP.find(index);

	if (it == this->m_MessageInfoBP.end())
	{
		char Error[256];
		wsprintf(Error, "Could not find message %d!", index);
		return Error;
	}
	else
	{
		return it->second.Message;
	}
}

void CXTChangeReset::CommandChangeReset(LPOBJ lpObj, char* arg) // OK
{
	if (this->Enable == 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(0)); //
		//LogAdd(LOG_RED, "[CHECK ERRRO] Check 34");
		return;
	}

	char mode[32] = { 0 };

	gCommandManager.GetString(arg, mode, sizeof(mode), 0);

	bool commandFound = false;

	for (std::vector<CHANGE_RESTINFO>::iterator it = this->m_XTResetChangeInfo.begin(); it != this->m_XTResetChangeInfo.end(); it++)
	{
		if (strcmp(mode, it->Command) == 0)
		{
			commandFound = true;

			if (it->Reset > lpObj->Reset)
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->Reset, "Reset");
				return;
			}

			if (it->ReqFreePoint > lpObj->LevelUpPoint)
			{
				gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(1), it->ReqFreePoint, "Point");
				return;
			}

			lpObj->Reset -= it->Reset;
			lpObj->LevelUpPoint -= it->ReqFreePoint;

			gObjectManager.CharacterCalcAttribute(lpObj->Index);

			GCNewCharacterInfoSend(lpObj);

			GDCharacterInfoSaveSend(lpObj->Index);

			GDResetInfoSaveSend(lpObj->Index, 0, 0, 0);

			if (it->RewardWC > 0 || it->RewardWP > 0 || it->RewardGP > 0)
			{
				GDSetCoinSend(lpObj->Index, (it->RewardWC > 0) ? (it->RewardWC) : 0, (it->RewardWP > 0) ? (it->RewardWP) : 0, (it->RewardGP > 0) ? (it->RewardGP) : 0, "Coin Reward");
			}

			if (it->RewradBag != -1)
			{
				gItemBagManager.DropItemByIndexItemBag(it->RewradBag, lpObj); // Drop item for the character
			}

			gNotice.GCNoticeSend(lpObj->Index, 0, 0, 0, 0, 0, 0, this->GetMessage(2)); //
			return;
		}
	}

	if (!commandFound)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetMessage(3)); // Notify that the command was not found
	}
}