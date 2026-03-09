#include "stdafx.h"
#if (Doigioitinh)
#include "IGMU_ChangeClass.h"
#include "Notice.h"
#include "MasterSkillTree.h"
#include "ObjectManager.h"
#include "ServerInfo.h"
#include "DSProtocol.h"
#include "Util.h"
#include "CashShop.h"
#include "Message.h"
#include "Log.h"
#include "Quest.h"
#include "UserPanel.h"
#include "ResetTableVIP.h"
#include "ResetTable.h"
#include "IGMU_Relifes.h"

cChangeClass gChangeClass;

cChangeClass::cChangeClass()
{
	this->Init();
}

cChangeClass::~cChangeClass()
{

}

void cChangeClass::Init()
{

	this->m_WCoinC = 0;
	this->m_GiamLv = 0;
}

void cChangeClass::Load(const char* path)
{
	pugi::xml_document doc;
	pugi::xml_parse_result result = doc.load_file(path);

	if (!result) {
		ErrorMessageBox("Failed to load config file: %s", path);
		return;
	}

	pugi::xml_node common = doc.child("config").child("Common");
	if (common) {
		this->m_WCoinC = common.child("WCoinC").text().as_int();
		this->m_GiamLv = common.child("GiamLv").text().as_int();
	}
	else {
		ErrorMessageBox("Missing <Common> section in config file: %s", path);
	}
}
//void cChangeClass::Load(char* path)
//{
//	this->m_WCoinC = GetPrivateProfileInt("Common", "WCoinC", 0, path);
//	this->m_GiamLv = GetPrivateProfileInt("Common", "GiamLv", 0, path);
//}

void cChangeClass::SendData(int aIndex)
{
	PMSG_CHANGECLASS_DATA pRequest;
	pRequest.Head.set(0xFB, 0x08, sizeof(pRequest));

	pRequest.m_WCoinC = this->m_WCoinC;
	pRequest.DGT_GIAMLV = this->m_GiamLv;

	DataSend(aIndex, (LPBYTE)&pRequest, sizeof(pRequest));
}

void cChangeClass::RecvChangeClass(CG_CHANGECLASS_RECV* Data, int aIndex)
{
#if (FIXBUGCOIN)
	LPOBJ lpObj = &gObj[aIndex];

	DWORD now = GetTickCount();

	if ((now - lpObj->ClickClientSend) < 1000)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2422));
		return;
	}

	lpObj->ClickClientSend = now;
	//=====
#endif
	gCashShop.GDCashShopRecievePointSend(aIndex, (DWORD)&cChangeClass::ChangeClassCallback, (DWORD)Data->Type, 0);
}

void cChangeClass::ChangeClassCallback(LPOBJ lpObj, int Class, DWORD null, DWORD WCoinC, DWORD WCoinP, DWORD GoblinPoint)
{
	
	if (lpObj->Coin1 < gChangeClass.m_WCoinC)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2021), gChangeClass.m_WCoinC);
		return;
	}
	// ----
	lpObj->ChaosLock = 1; // Khóa nhân vật tránh disconnect khi kiểm tra
	for (int i = 0; i < 12; i++)
	{
		if (lpObj->Inventory[i].IsItem())
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2022));
			lpObj->ChaosLock = 0; // Mở khóa nếu không thể đổi class
			return;
		}
	}

	gChangeClass.ChangeClass(lpObj, Class);
}

void cChangeClass::ChangeClass(LPOBJ lpObj, int Class)
{

	if (lpObj->Interface.use != 0)
	{
		return;
	}

	if (lpObj->TradeDuel != 0)
	{
		return;
	}

	int NextClass = 0;
	switch (Class)
	{
	case 0:
		NextClass = CLASS_DW;
		break;
	case 16:
		NextClass = CLASS_DK;
		break;
	case 32:
		NextClass = CLASS_FE;
		break;
	case 48:
		NextClass = CLASS_MG;
		break;
	case 64:
		NextClass = CLASS_DL;
		break;
	case 80:
		NextClass = CLASS_SU;
		break;
	case 96:
		NextClass = CLASS_RF;
		break;
	default: NextClass = -1; break; // Nếu Class không hợp lệ
	}

	if (NextClass == -1)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, "Class không hợp lệ!");
		return;
	}

	if (lpObj->Level < gChangeClass.m_GiamLv)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2185), gChangeClass.m_GiamLv);
		return;
	}

	if (gChangeClass.m_GiamLv > 0)
	{
		lpObj->Level = (lpObj->Level - gChangeClass.m_GiamLv);
		if (lpObj->Level < 0)
		{
			lpObj->Level = 1;
		}
	}

	GDSetCoinSend(lpObj->Index, -gChangeClass.m_WCoinC, 0, 0, "Change class"); // 

	lpObj->Experience = 0;
	lpObj->MasterLevel = lpObj->MasterLevel; //Done
	lpObj->MasterExperience = 0;
	lpObj->MasterPoint = lpObj->MasterPoint;

	for (int n = 0; n < MAX_SKILL_LIST; n++) //Clear SKill
	{
		lpObj->Skill[n].Clear();
	}

	for (int n = 0; n < MAX_MASTER_SKILL_LIST; n++) //Clear Master SKill
	{
		lpObj->MasterSkill[n].Clear();
	}

	gMasterSkillTree.GCMasterSkillListSend(lpObj->Index);
	gSkillManager.GCSkillListSend(lpObj, 0);
	gMasterSkillTree.GCMasterInfoSend(lpObj);

	
	//gCashShop.CGCashShopPointRecv(lpObj->Index);

	lpObj->DBClass = Class;
	lpObj->Class = NextClass;

	memset(lpObj->Quest, (BYTE)-1, sizeof(lpObj->Quest));

	if (lpObj->PartyNumber >= 0)
	{
		gParty.DelMember(lpObj->PartyNumber, lpObj->Index);
		lpObj->PartyTargetUser = -1;
	}
	//----------------------------------------------------------------------
	int point = 0;
	int pointDL = 0;

	if (gServerInfo.NONRS != 1)
	{
		if (lpObj->ResetType != 1) //Rs VIP
		{
			point = gResetTableVip.GetResetPoint(lpObj);
			pointDL = gResetTableVip.GetResetPointDL(lpObj);

			//LogAdd(LOG_RED, "[ResetType 2][%s][%s] Point: %d / pointDL %d", lpObj->Account, lpObj->Name, point, pointDL);
		}
		else
		{
			point = gResetTable.GetResetPoint(lpObj);
			pointDL = gResetTable.GetResetPointDL(lpObj);

			//LogAdd(LOG_RED, "[ResetType 1][%s][%s] Point: %d / pointDL %d", lpObj->Account, lpObj->Name, point, pointDL);
		}

		bool questFinished = gQuest.CheckQuestListState(lpObj, 2, QUEST_FINISH);
		point += lpObj->Level * gServerInfo.m_LevelUpPoint[lpObj->Class];
		point += (questFinished && lpObj->Level > 220) ? ((lpObj->Level - 220) * gServerInfo.m_PlusStatPoint) : 0;
		point += lpObj->FruitAddPoint;
		point += lpObj->PointQuest;
		point += gUserPanel.Config_active_[0];

		/*point += lpObj->Level * gServerInfo.m_LevelUpPoint[lpObj->Class];

		point += ((gQuest.CheckQuestListState(lpObj, 2, QUEST_FINISH) == 0) ? 0 : ((lpObj->Level > 220) ? ((lpObj->Level - 220) * gServerInfo.m_PlusStatPoint) : 0));

		point += lpObj->FruitAddPoint;

		point += lpObj->PointQuest;*/

		point += gRelifes.GetResetPoint(lpObj);

		lpObj->LevelUpPoint = point;

		if (lpObj->Class == CLASS_DL)
		{
			lpObj->Leadership = (pointDL + gCharacterManager.m_DefaultClassInfo[lpObj->Class].Leadership);
		}
		else
		{
			lpObj->Leadership = gCharacterManager.m_DefaultClassInfo[lpObj->Class].Leadership;
		}

	}
	else
	{
		bool questFinished = gQuest.CheckQuestListState(lpObj, 2, QUEST_FINISH);
		point += lpObj->Level * gServerInfo.m_LevelUpPoint[lpObj->Class];
		point += (questFinished && lpObj->Level > 220) ? ((lpObj->Level - 220) * gServerInfo.m_PlusStatPoint) : 0;
		point += lpObj->FruitAddPoint;
		point += lpObj->PointQuest;
		point += gUserPanel.Config_active_[0];

		lpObj->LevelUpPoint = point;

		if (lpObj->Class == CLASS_DL)
		{
			lpObj->Leadership = gCharacterManager.m_DefaultClassInfo[lpObj->Class].Leadership;
		}

	}
	
	DEFAULT_CLASS_INFO& classInfo = gCharacterManager.m_DefaultClassInfo[lpObj->Class];
	lpObj->Strength = classInfo.Strength;
	lpObj->Dexterity = classInfo.Dexterity;
	lpObj->Energy = classInfo.Energy;
	lpObj->Vitality = classInfo.Vitality;

	/*lpObj->Strength = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Strength;
	lpObj->Dexterity = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Dexterity;
	lpObj->Energy = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Energy;
	lpObj->Vitality = gDefaultClassInfo.m_DefaultClassInfo[lpObj->Class].Vitality;*/
	//----------------------------------------------------------------------

	gObjectManager.CharacterCalcAttribute(lpObj->Index);

	GCNewCharacterInfoSend(lpObj);

	GDCharacterInfoSaveSend(lpObj->Index);


	// ----
	switch (Class)
	{
	case CLASS_DW:
		gObjMoveGate(lpObj->Index, 17);
		break;
	case CLASS_DK:
		gObjMoveGate(lpObj->Index, 17);
		break;
	case CLASS_FE:
		gObjMoveGate(lpObj->Index, 27);
		break;
	case CLASS_MG:
		gObjMoveGate(lpObj->Index, 17);
		break;
	case CLASS_DL:
		gObjMoveGate(lpObj->Index, 17);
		break;
	case CLASS_SU:
		gObjMoveGate(lpObj->Index, 267);
		break;
	case CLASS_RF:
		gObjMoveGate(lpObj->Index, 17);
		break;
	}

	gObjectManager.CharacterGameCloseSet(lpObj->Index, 1);

	gLog.Output(LOG_COMMAND, "[ChangeClass][%s][%s] - (Level: %d, Reset: %d), Đổi Class -> %d , Point %d", lpObj->Account, lpObj->Name, lpObj->Level, lpObj->Reset, lpObj->DBClass, point);
}
#endif