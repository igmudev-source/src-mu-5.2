// Helper.cpp: implementation of the CHelper class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "Helper.h"
#include "CastleSiege.h"
#include "GameMain.h"
#include "Map.h"
#include "MapManager.h"
#include "Message.h"
#include "Notice.h"
#include "ServerInfo.h"
#include "Util.h"
#include "SkillManager.h"
#include "CustomAttack.h"
#include "Attack.h"
#include "Gate.h"
#include "UserPanel.h"

CHelper gHelper;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CHelper::CHelper() // OK
{

}

CHelper::~CHelper() // OK
{

}

void CHelper::MainProc() // OK
{
	#if(GAMESERVER_UPDATE>=603)

	for(int n=OBJECT_START_USER;n < MAX_OBJECT;n++)
	{
		if(gObjIsConnected(n) == 0)
		{
			continue;
		}

		LPOBJ lpObj = &gObj[n];

#if(CB_AddOnMuHelper)
		if (lpObj->HelperDelayTime != 0 || lpObj->ActionMuHelper > eNONE)
#else
		if (lpObj->HelperDelayTime != 0)
#endif
		{
			int HelperStage = 0;

#if(CB_AddOnMuHelper)
			//===Auto Train
			if (this->CheckActiveAutoHelper(n))
			{
				continue;
			}

#endif
			if(gMapManager.GetMapHelperEnable(lpObj->Map) == 0)
			{
				this->DisableHelper(lpObj);
				continue;
			}

			if(gMap[lpObj->Map].CheckAttr(lpObj->X,lpObj->Y,1) != 0)
			{
				this->DisableHelper(lpObj);
				continue;
			}

			if((HelperStage=((GetTickCount()-lpObj->HelperTotalTime)/12000000)) >= MAX_HELPER_STAGE)
			{
				this->DisableHelper(lpObj);
				continue;
			}

			if((GetTickCount()-lpObj->HelperDelayTime) >= ((DWORD)(gServerInfo.m_HelperActiveDelay*60000)))
			{
				if(lpObj->Money < ((DWORD)((lpObj->Level+lpObj->MasterLevel)*gServerInfo.m_HelperActiveMoney[HelperStage])))
				{
					this->DisableHelper(lpObj);
					continue;
				}

				lpObj->HelperDelayTime = GetTickCount();

				lpObj->Money -= (lpObj->Level+lpObj->MasterLevel)*gServerInfo.m_HelperActiveMoney[HelperStage];

				GCMoneySend(lpObj->Index,lpObj->Money);

				this->GCHelperStartSend(lpObj->Index,((GetTickCount()-lpObj->HelperTotalTime)/60000),((lpObj->Level+lpObj->MasterLevel)*gServerInfo.m_HelperActiveMoney[HelperStage]),0);
			}
		}
	}

	#endif
}

void CHelper::DisableHelper(LPOBJ lpObj) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	if(lpObj->HelperDelayTime == 0)
	{
		return;
	}

	lpObj->HelperDelayTime = 0;

	lpObj->HelperTotalTime = 0;

	this->GCHelperStartSend(lpObj->Index,0,0,1);

	#endif
}

void CHelper::CGHelperDataRecv(PMSG_HELPER_DATA_RECV* lpMsg,int aIndex) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	LPOBJ lpObj = &gObj[aIndex];

	if(gObjIsConnected(aIndex) == 0)
	{
		return;
	}

	this->GDHelperDataSaveSend(aIndex,lpMsg->data);

	#endif
}

void CHelper::CGHelperStartRecv(PMSG_HELPER_START_RECV* lpMsg, int aIndex) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	if(gServerInfo.m_HelperSwitch == 0)
	{
		return;
	}

	LPOBJ lpObj = &gObj[aIndex];

	if(gObjIsConnectedGP(aIndex) == 0)
	{
		return;
	}

	if(lpObj->Level < gServerInfo.m_HelperActiveLevel)
	{
		return;
	}

	if(gMapManager.GetMapHelperEnable(lpObj->Map) == 0)
	{
		return;
	}

	if(gMap[lpObj->Map].CheckAttr(lpObj->X,lpObj->Y,1) != 0)
	{
		return;
	}

	//Fix helper + custom attack
	if(lpObj->AttackCustom == 1)
	{
		gNotice.GCNoticeSend(lpObj->Index,1,0,0,0,0,0,gMessage.GlobalText(764));
		return;
	}

	if(lpMsg->type == 0)
	{
		lpObj->HelperDelayTime = GetTickCount();

		lpObj->HelperTotalTime = GetTickCount();

		this->GCHelperStartSend(aIndex,0,0,0);

#if (CB_AddOnMuHelper)
		if (gUserPanel.plugin_active_[0] != 0) // Bật: kiểm tra VIP
		{
			lpObj->ActionMuHelper = (lpObj->AccountLevel > 0) ? eActiveAuto : eNONE;
		}
		else // Tắt: bỏ qua kiểm tra VIP, cho phép luôn
		{
			lpObj->ActionMuHelper = eActiveAuto;
		}
#endif

	}
	else
	{
		lpObj->HelperDelayTime = 0;

		lpObj->HelperTotalTime = 0;

		this->GCHelperStartSend(aIndex,0,0,1);
#if(CB_AddOnMuHelper)
		lpObj->ActionMuHelper = eNONE;
#endif
	}

	#endif
}

void CHelper::GCHelperStartSend(int aIndex,int time,int money,int result) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	PMSG_HELPER_START_SEND pMsg;

	pMsg.header.set(0xBF,0x51,sizeof(pMsg));

	pMsg.time = time;

	pMsg.money = money;

	pMsg.result = result;

	DataSend(aIndex,(BYTE*)&pMsg,pMsg.header.size);

	#endif
}

void CHelper::DGHelperDataRecv(SDHP_HELPER_DATA_RECV* lpMsg) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	if(gObjIsAccountValid(lpMsg->index,lpMsg->account) == 0)
	{
		LogAdd(LOG_RED,"[DGHelperDataRecv] Invalid Account [%d](%s)",lpMsg->index,lpMsg->account);
		CloseClient(lpMsg->index);
		return;
	}

	PMSG_HELPER_DATA_SEND pMsg;

	pMsg.header.set(0xAE,sizeof(pMsg));

	pMsg.result = lpMsg->result;

	memcpy(pMsg.data,lpMsg->data,sizeof(pMsg.data));

	DataSend(lpMsg->index,(BYTE*)&pMsg,sizeof(pMsg));
#if(CB_AddOnMuHelper)
	gHelper.CBAddOnHelperGetData(lpMsg->index);
#endif
	#endif
}

void CHelper::GDHelperDataSend(int aIndex) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	if(gObjIsAccountValid(aIndex,gObj[aIndex].Account) == 0)
	{
		return;
	}

	SDHP_HELPER_DATA_SEND pMsg;

	pMsg.header.set(0x17,0x00,sizeof(pMsg));

	pMsg.index = aIndex;

	memcpy(pMsg.account,gObj[aIndex].Account,sizeof(pMsg.account));

	memcpy(pMsg.name,gObj[aIndex].Name,sizeof(pMsg.name));

	gDataServerConnection.DataSend((BYTE*)&pMsg,pMsg.header.size);

	#endif
}

void CHelper::GDHelperDataSaveSend(int aIndex,BYTE* data) // OK
{
	#if(GAMESERVER_UPDATE>=603)

	SDHP_HELPER_DATA_SAVE_SEND pMsg;

	pMsg.header.set(0x17,0x30,sizeof(pMsg));

	pMsg.index = aIndex;

	memcpy(pMsg.account,gObj[aIndex].Account,sizeof(pMsg.account));

	memcpy(pMsg.name,gObj[aIndex].Name,sizeof(pMsg.name));

	memcpy(pMsg.data,data,sizeof(pMsg.data));

	gDataServerConnection.DataSend((BYTE*)&pMsg,sizeof(pMsg));

	#endif
}
#if(CB_AddOnMuHelper)

bool CHelper::CheckActiveAutoHelper(int aIndex) // OK
{
	if (OBJECT_RANGE(aIndex) == 0)
	{
		return 0;
	}
	LPOBJ lpObj = &gObj[aIndex];


	if (gObj[aIndex].RegenOk > 0 || gObj[aIndex].Teleport != 0)
	{
		return 0;
	}
	if (lpObj->ActionMuHelper == eNONE) return 0;

	if (lpObj->DataAddOnMuHelper->ActiveAutoTrain)
	{

		for (int n = 0; n < 5; n++)
		{
			if (!lpObj->DataAddOnMuHelper->Rule_Active[n]) continue;

			if (lpObj->Level < lpObj->DataAddOnMuHelper->Rule_LvMin[n] || lpObj->Level >lpObj->DataAddOnMuHelper->Rule_LvMax[n]) continue;

			if (lpObj->DataAddOnMuHelper->Rule_TimeTick[n] > GetTickCount()) return 1;

			if (lpObj->DataAddOnMuHelper->Rule_Map[n] != lpObj->Map)
			{
				this->DisableHelper(lpObj);
				lpObj->ActionMuHelper = eStateMove;
				lpObj->DataAddOnMuHelper->Rule_TimeTick[n] = GetTickCount() + (3 * 1000);
				//gMove.Move(&gObj[aIndex], lpObj->DataAddOnMuHelper->Rule_Gate[n]);
				gObjMoveGate(aIndex, lpObj->DataAddOnMuHelper->Rule_Gate[n]);
				//LogAdd(LOG_RED, "[%s]Move Map Auto %d Gate %d", lpObj->Name, n, lpObj->DataAddOnMuHelper->Rule_Gate[n]);
				return 1;
			}
			int view = 8;
			if (lpObj->X < (lpObj->DataAddOnMuHelper->Rule_X[n] - view) || lpObj->X >(lpObj->DataAddOnMuHelper->Rule_X[n] + view) || lpObj->Y < (lpObj->DataAddOnMuHelper->Rule_Y[n] - view) || lpObj->Y >(lpObj->DataAddOnMuHelper->Rule_Y[n] + view))
			{
				this->DisableHelper(lpObj);
				lpObj->ActionMuHelper = eStateMove;
				lpObj->DataAddOnMuHelper->Rule_TimeTick[n] = GetTickCount() + (2 * 1000);
				//====
				MuHelperFindPos pMsg;
				pMsg.header.set(0xD7, 0x3B, sizeof(pMsg));
				pMsg.X = lpObj->DataAddOnMuHelper->Rule_X[n];
				pMsg.Y = lpObj->DataAddOnMuHelper->Rule_Y[n];
				DataSend(aIndex, (BYTE*)&pMsg, sizeof(pMsg));
				//===
				//LogAdd(LOG_RED, "[%s] (%d)Can di chuyen toi %d/%d", lpObj->Name, n, lpObj->DataAddOnMuHelper->Rule_X[n], lpObj->DataAddOnMuHelper->Rule_Y[n]);
				return 1;
			}
		}

	}

	if (lpObj->DataAddOnMuHelper->ActiveAutoPK && GetTickCount() > lpObj->DataAddOnMuHelper->TimeAttackPK)
	{
		if (lpObj->DataAddOnMuHelper->aIndexPK != -1)
		{
			if (!OBJECT_RANGE(lpObj->DataAddOnMuHelper->aIndexPK))
			{
				lpObj->DataAddOnMuHelper->aIndexPK = -1;
				if (lpObj->ActionMuHelper == eStatePK) lpObj->ActionMuHelper = eStateMove;
				return 1;
			}
			if (gObj[lpObj->DataAddOnMuHelper->aIndexPK].Type != OBJECT_USER)
			{
				lpObj->DataAddOnMuHelper->aIndexPK = -1;
				if (lpObj->ActionMuHelper == eStatePK) lpObj->ActionMuHelper = eStateMove;
				return 1;
			}
			if (gObj[lpObj->DataAddOnMuHelper->aIndexPK].Map != lpObj->Map || gObjCalcDistance(lpObj, &gObj[lpObj->DataAddOnMuHelper->aIndexPK]) > 3)
			{
				lpObj->DataAddOnMuHelper->aIndexPK = -1;
				if (lpObj->ActionMuHelper == eStatePK) lpObj->ActionMuHelper = eStateMove;
				return 1;
			}


			int SkillNumber = SKILL_NONE;

			if (gCustomAttack.GetAttackSkill(lpObj, &SkillNumber, SKILL_NONE) == 0)
			{
				return 0;
			}
			CSkill* lpSkill;

			if ((lpSkill = gSkillManager.GetSkill(lpObj, SkillNumber)) == 0)
			{
				return 0;
			}

			this->DisableHelper(lpObj);
			lpObj->ActionMuHelper = eStatePK;
			int caminar = 0;
			int KillUser = lpObj->DataAddOnMuHelper->aIndexPK;


			//if (atacar != 0)
			{
				if (lpObj->Mana < gSkillManager.GetSkillMana(lpSkill->m_index))
				{
					//-- AUTO POTION MP PRIMERO VALIDA QUE NO ESTE MUERTO
					PMSG_ITEM_USE_RECV pMsgMP;

					pMsgMP.header.set(0x26, sizeof(pMsgMP));

					pMsgMP.SourceSlot = 0xFF;

					pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 6), -1) : pMsgMP.SourceSlot);

					pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 5), -1) : pMsgMP.SourceSlot);

					pMsgMP.SourceSlot = ((pMsgMP.SourceSlot == 0xFF) ? gItemManager.GetInventoryItemSlot(lpObj, GET_ITEM(14, 4), -1) : pMsgMP.SourceSlot);

					pMsgMP.TargetSlot = 0xFF;

					pMsgMP.type = 0;

					if (INVENTORY_FULL_RANGE(pMsgMP.SourceSlot) != 0)
					{
						gItemManager.CGItemUseRecv(&pMsgMP, lpObj->Index);
					}
					else
					{
						return 1;
					}
				}

				int MultiPlicador = (lpObj->Class == CLASS_RF) ? 1 : 5;

				if ((GetTickCount() - ((DWORD)lpObj->DataAddOnMuHelper->TimeAttackPK)) >= (((((DWORD)lpObj->PhysiSpeed) * MultiPlicador) > 1500) ? 0 : (1500 - (((DWORD)lpObj->PhysiSpeed) * MultiPlicador))))
				{
					// check trạng thái di chuyển
					if (lpObj->PathCount > 0) // đang chạy
					{
						//LogAdd(LOG_RED, "PathCount > 0 stop skill");

						return 1;
					}

					lpObj->DataAddOnMuHelper->TimeAttackPK = GetTickCount();

					if (lpSkill->m_skill != SKILL_FLAME
						&& lpSkill->m_skill != SKILL_TWISTER
						&& lpSkill->m_skill != SKILL_EVIL_SPIRIT
						&& lpSkill->m_skill != SKILL_HELL_FIRE
						&& lpSkill->m_skill != SKILL_AQUA_BEAM
						&& lpSkill->m_skill != SKILL_BLAST
						&& lpSkill->m_skill != SKILL_INFERNO
						&& lpSkill->m_skill != SKILL_TRIPLE_SHOT
						&& lpSkill->m_skill != SKILL_IMPALE
						&& lpSkill->m_skill != SKILL_MONSTER_AREA_ATTACK
						&& lpSkill->m_skill != SKILL_PENETRATION
						&& lpSkill->m_skill != SKILL_FIRE_SLASH
						&& lpSkill->m_skill != SKILL_FIRE_SCREAM)
					{
						if (lpSkill->m_skill != SKILL_DARK_SIDE)
						{

							PMSG_DURATION_SKILL_ATTACK_RECV pMsg;

							pMsg.header.set(0x1E, sizeof(pMsg));

#if(GAMESERVER_UPDATE>=701)

							pMsg.skillH = SET_NUMBERHB(0);

							pMsg.skillL = SET_NUMBERLB((((GetLargeRand() % 100) >= 25) ? 1 : 0));

#else

							pMsg.skill[0] = SET_NUMBERHB(lpSkill->m_index);

							pMsg.skill[1] = SET_NUMBERLB(lpSkill->m_index);

#endif

							pMsg.x = (BYTE)gObj[KillUser].X;

							pMsg.y = (BYTE)gObj[KillUser].Y;

							pMsg.dir = (gSkillManager.GetSkillAngle(gObj[KillUser].X, gObj[KillUser].Y, lpObj->X, lpObj->Y) * 255) / 360;

							pMsg.dis = 0;

							pMsg.angle = (gSkillManager.GetSkillAngle(lpObj->X, lpObj->Y, gObj[KillUser].X, gObj[KillUser].Y) * 255) / 360;

#if(GAMESERVER_UPDATE>=803)

							pMsg.indexH = SET_NUMBERHB(lpObj->TargetNumber);

							pMsg.indexL = SET_NUMBERLB(lpObj->TargetNumber);

#else

							pMsg.index[0] = SET_NUMBERHB(KillUser);

							pMsg.index[1] = SET_NUMBERLB(KillUser);

#endif

							pMsg.MagicKey = 0;

							gSkillManager.CGDurationSkillAttackRecv(&pMsg, lpObj->Index);
							gAttack.Attack(lpObj, &gObj[KillUser], lpSkill, FALSE, 1, 0, FALSE, 0);
						}
#if USE_FAKE_ONLINE == TRUE
						else
						{
							s_FakeOnline.SendRFSkillAttack(lpObj, KillUser, lpSkill->m_index);
						}
#endif
					}
#if USE_FAKE_ONLINE == TRUE
					else
					{
						s_FakeOnline.SendMultiSkillAttack(lpObj, KillUser, lpSkill->m_index);
					}
#endif
				}
			}
			//LogAdd(LOG_RED, "[%s] ActiveAutoPK [%s] Skill %d", lpObj->Name, gObj[lpObj->DataAddOnMuHelper->aIndexPK].Name, lpSkill->m_index);
			return 1;
		}
	}
	if (lpObj->ActionMuHelper == eStateMove && (GetTickCount() - lpObj->LastMoveTime) > 1500)
	{
		lpObj->ActionMuHelper = eActiveAuto;
		lpObj->HelperDelayTime = GetTickCount();
		lpObj->HelperTotalTime = GetTickCount();
		this->GCHelperStartSend(aIndex, 0, 0, 0);
		//LogAdd(LOG_RED, "Kich Hoat Lai MuHelper");
		return 1;
	}
	return 0;
}
bool ConvertBytesToDataMuHelperTrain(const BYTE* lpMsg, DataMuHelperTrain* pData)
{

	pData->ActiveAutoPK = (lpMsg[0] != 0);
	pData->ActiveAutoTrain = (lpMsg[1] != 0);

	for (int i = 0; i < 5; i++)
	{
		pData->Rule_Active[i] = (lpMsg[2 + i] != 0);

		pData->Rule_Gate[i] = static_cast<WORD>(lpMsg[7 + 2 * i]) + (static_cast<WORD>(lpMsg[8 + 2 * i]) << 8);

		if (pData->Rule_Gate[i] != 0)
		{
			pData->Rule_Map[i] = gGate.GetGateMap(pData->Rule_Gate[i]);
			//LogAdd(LOG_RED, "GetData Gate %d Map %d", pData->Rule_Gate[i], pData->Rule_Map[i]);
		}

		pData->Rule_X[i] = static_cast<WORD>(lpMsg[17 + 2 * i]) + (static_cast<WORD>(lpMsg[18 + 2 * i]) << 8);

		pData->Rule_Y[i] = static_cast<WORD>(lpMsg[27 + 2 * i]) + (static_cast<WORD>(lpMsg[28 + 2 * i]) << 8);

		pData->Rule_LvMin[i] = static_cast<WORD>(lpMsg[37 + 2 * i]) + (static_cast<WORD>(lpMsg[38 + 2 * i]) << 8);

		pData->Rule_LvMax[i] = static_cast<WORD>(lpMsg[47 + 2 * i]) + (static_cast<WORD>(lpMsg[48 + 2 * i]) << 8);
	}

	return 1;
}

void CHelper::CBAddOnHelperDataRecv(SDHP_HELPER_DATA_RECV* lpMsg) // OK
{
#if(GAMESERVER_UPDATE>=603)

	if (gObjIsAccountValid(lpMsg->index, lpMsg->account) == 0)
	{
		//LogAdd(LOG_RED, "[DGHelperDataRecv] Invalid Account [%d](%s)", lpMsg->index, lpMsg->account);
		CloseClient(lpMsg->index);
		return;
	}

	AddOnMuHelperDataSend pMsg;
	pMsg.header.set(0xD7, 0x3A, sizeof(pMsg));

	memcpy(pMsg.data, lpMsg->data, sizeof(pMsg.data));

	DataSend(lpMsg->index, (BYTE*)&pMsg, sizeof(pMsg));
	//==Get Data
	int aIndex = lpMsg->index;
	ConvertBytesToDataMuHelperTrain(pMsg.data, gObj[aIndex].DataAddOnMuHelper);
//	LogAdd(LOG_RED, "[CBAddOnHelperDataRecv]  Account [%d](%s)", lpMsg->index, lpMsg->account);
#endif
}

void CHelper::CBAddOnHelperGetData(int aIndex) // OK
{
#if(GAMESERVER_UPDATE>=603)

	if (gObjIsAccountValid(aIndex, gObj[aIndex].Account) == 0)
	{
		return;
	}

	SDHP_HELPER_DATA_SEND pMsg;

	pMsg.header.set(0x17, 0x2A, sizeof(pMsg));

	pMsg.index = aIndex;

	memcpy(pMsg.account, gObj[aIndex].Account, sizeof(pMsg.account));

	memcpy(pMsg.name, gObj[aIndex].Name, sizeof(pMsg.name));

	gDataServerConnection.DataSend((BYTE*)&pMsg, pMsg.header.size);

#endif
}


void CHelper::CBAddOnHelperSaveData(int aIndex, BYTE* data) // OK
{
#if(GAMESERVER_UPDATE>=603)

	SDHP_HELPER_DATA_SAVE_SEND pMsg;

	pMsg.header.set(0x17, 0x2B, sizeof(pMsg));

	pMsg.index = aIndex;

	memcpy(pMsg.account, gObj[aIndex].Account, sizeof(pMsg.account));

	memcpy(pMsg.name, gObj[aIndex].Name, sizeof(pMsg.name));

	memcpy(pMsg.data, data, sizeof(pMsg.data));

	gDataServerConnection.DataSend((BYTE*)&pMsg, sizeof(pMsg));
	//==Get Data
	ConvertBytesToDataMuHelperTrain(data, gObj[aIndex].DataAddOnMuHelper);
#endif
}

#endif
