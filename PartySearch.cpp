#include "stdafx.h"
#include "PartySearch.h"
#include "Util.h"
#include "Party.h"
#include "DefaultClassInfo.h"
#include "Notice.h"
#include "Guild.h"
#include "MapManager.h"
#include "Message.h"
#include "ServerInfo.h"

CPartySearch gPartySearch;

CPartySearch::CPartySearch()
{
	this->m_Registered.clear();
}

CPartySearch::~CPartySearch()
{

}

void CPartySearch::Load(char* section, char* path)
{
	
	//this->DelAfterRelog = GetPrivateProfileInt(section, "DelAfterRelog", 0, path);
}


void CPartySearch::PartySearchAddToList(PMSG_RECV_PARTYSEARCH_ADD* lpMsg, int aIndex)
{
	REGISTERED_INFO info;

	memcpy(info.Name, gObj[aIndex].Name, sizeof(info.Name));
	info.aIndex = aIndex;
	info.DarkKnight = lpMsg->DarkKnight;
	info.DarkWizard = lpMsg->DarkWizard;
	info.Elf = lpMsg->Elf;
	info.MagicGladiator = lpMsg->MagicGladiator;
	info.DarkLord = lpMsg->DarkLord;
	info.Summoner = lpMsg->Summoner;
	info.RageFighter = lpMsg->RageFighter;
	info.OnlyGuild = lpMsg->OnlyGuild;
	info.OnlyAlliance = lpMsg->OnlyAlliance;
	info.OneClass = lpMsg->OneClass;
	info.LevelMin = lpMsg->LevelMin;
	info.LevelMax = lpMsg->LevelMax;
	info.ResetMin = lpMsg->ResetMin;
	info.ResetMax = lpMsg->ResetMax;
	info.RequirePassword = lpMsg->RequirePassword;
	memcpy(info.Password, lpMsg->Password, sizeof(info.Password));
	LPOBJ lpObj = &gObj[aIndex];
	if (lpMsg->SystemActive == true)
	{
		
		

		if (lpObj->PartyNumber >= 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2072));
			return;
		}


		std::string nme(info.Name);

		std::transform(nme.begin(), nme.end(), nme.begin(), tolower);

		std::map<std::string, REGISTERED_INFO>::iterator it = this->m_Registered.find(nme);

		info.IsOnline = true;

		if (it == this->m_Registered.end())
		{
			this->m_Registered.insert(std::pair<std::string, REGISTERED_INFO>(nme, info));
			if (info.RequirePassword)
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2000), gObj[aIndex].Name, gMapManager.GetMapName(gObj[aIndex].Map), gObj[aIndex].X, gObj[aIndex].Y);
			else
				gNotice.GCNoticeSendToAll(0, 0, 0, 0, 0, 0, gMessage.GlobalText(2000), gObj[aIndex].Name, gMapManager.GetMapName(gObj[aIndex].Map), gObj[aIndex].X, gObj[aIndex].Y);
		}
		else
		{
			it->second = info;
			gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(1190));
		}
	}
	else
	{
		
		std::string nme(info.Name);

		std::transform(nme.begin(), nme.end(), nme.begin(), tolower);

		std::map<std::string, REGISTERED_INFO>::iterator it = this->m_Registered.find(nme);

		if (it != this->m_Registered.end())
		{
			this->m_Registered.erase(it);
		}

		gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(1191));
	}
}

void CPartySearch::PartySearchDelFromList(char* Name)
{
	if (!gServerInfo.DelAfterRelog)
	{
		return;
	}
	std::string nme(Name);

	std::transform(nme.begin(), nme.end(), nme.begin(), tolower);

	std::map<std::string, REGISTERED_INFO>::iterator it = this->m_Registered.find(nme);

	if (it != this->m_Registered.end())
	{
		this->m_Registered.erase(it);
	}
}


void CPartySearch::GCPartyListSend(int aIndex)
{
	BYTE send[4096];

	PMSG_SEND_PARTYLIST pMsg;
	pMsg.header.set(0xD7, 0x20, sizeof(pMsg));

	int size = sizeof(pMsg);

	pMsg.Count = 0;

	PMSG_PARTYLIST info;

	for (std::map<std::string, REGISTERED_INFO>::iterator it = this->m_Registered.begin(); it != this->m_Registered.end(); ++it)
	{
		LPOBJ lpObj = gObjFind(it->second.Name);

		if (lpObj == 0)
		{
			it->second.IsOnline = false;
		}
		else
		{
			std::string name(it->second.Name);

			std::transform(name.begin(), name.end(), name.begin(), tolower);

			std::map<std::string, REGISTERED_INFO>::iterator iter = this->m_Registered.find(name);

			iter->second.aIndex = lpObj->Index;

			iter->second.IsOnline = true;
		}

		if (it->second.IsOnline == true)
		{
			memcpy(info.Name, it->second.Name, sizeof(info.Name));
			info.Map = lpObj->Map;
			info.X = lpObj->X;
			info.Y = lpObj->Y;

			info.LevelMin = it->second.LevelMin;
			info.LevelMax = it->second.LevelMax;
			info.ResetMin = it->second.ResetMin;
			info.ResetMax = it->second.ResetMax;

			info.OnlyGuild = it->second.OnlyGuild;

			info.OnlyAlliance = it->second.OnlyAlliance;

			info.RequirePassword = it->second.RequirePassword;

			info.IsSameGuild = false;
			info.IsSameAlliance = false;

			if (info.OnlyGuild == true && (lpObj->GuildNumber == gObj[aIndex].GuildNumber))
			{
				info.IsSameGuild = true;
			}

			if (info.OnlyAlliance == true)
			{
				if ((lpObj->Guild != 0 && lpObj->Guild->GuildUnion != 0) && (gObj[aIndex].Guild != 0 && gObj[aIndex].Guild->GuildUnion != 0))
				{
					if (lpObj->Guild->GuildUnion == gObj[aIndex].Guild->GuildUnion)
					{
						info.IsSameAlliance = true;
					}
				}
			}

			info.Count = 1;

			if (OBJECT_RANGE(lpObj->PartyNumber) != 0)
			{
				info.Count = gParty.GetMemberCount(lpObj->PartyNumber);
			}

			bool HaveDW = true;
			bool HaveDK = true;
			bool HaveFE = true;
			bool HaveMG = true;
			bool HaveDL = true;
			bool HaveSU = true;
			bool HaveRF = true;

			if (it->second.OneClass == true)
			{
				if (info.Count != 1)
				{
					for (int i = 0; i<info.Count; i++)
					{
						LPOBJ lpTarget = &gObj[gParty.m_PartyInfo[lpObj->PartyNumber].Index[i]];

						if (lpTarget->Class == CLASS_DW)
						{
							HaveDW = false;
						}
						else if (lpTarget->Class == CLASS_DK)
						{
							HaveDK = false;
						}
						else if (lpTarget->Class == CLASS_FE)
						{
							HaveFE = false;
						}
						else if (lpTarget->Class == CLASS_MG)
						{
							HaveMG = false;
						}
						else if (lpTarget->Class == CLASS_DL)
						{
							HaveDL = false;
						}
						else if (lpTarget->Class == CLASS_SU)
						{
							HaveSU = false;
						}
						else if (lpTarget->Class == CLASS_RF)
						{
							HaveRF = false;
						}
					}
				}
				else
				{
					if (lpObj->Class == CLASS_DW)
					{
						HaveDW = false;
					}
					else if (lpObj->Class == CLASS_DK)
					{
						HaveDK = false;
					}
					else if (lpObj->Class == CLASS_FE)
					{
						HaveFE = false;
					}
					else if (lpObj->Class == CLASS_MG)
					{
						HaveMG = false;
					}
					else if (lpObj->Class == CLASS_DL)
					{
						HaveDL = false;
					}
					else if (lpObj->Class == CLASS_SU)
					{
						HaveSU = false;
					}
					else if (lpObj->Class == CLASS_RF)
					{
						HaveRF = false;
					}
				}

				info.DarkWizard = HaveDW;
				info.DarkKnight = HaveDK;
				info.Elf = HaveFE;
				info.MagicGladiator = HaveMG;
				info.DarkLord = HaveDL;
				info.Summoner = HaveSU;
				info.RageFighter = HaveRF;
			}
			else
			{
				info.DarkWizard = it->second.DarkWizard;
				info.DarkKnight = it->second.DarkKnight;
				info.Elf = it->second.Elf;
				info.MagicGladiator = it->second.MagicGladiator;
				info.DarkLord = it->second.DarkLord;
				info.Summoner = it->second.Summoner;
				info.RageFighter = it->second.RageFighter;
			}

			memcpy(&send[size], &info, sizeof(info));
			size += sizeof(info);

			pMsg.Count++;
		}
	}

	pMsg.header.size[0] = SET_NUMBERHB(size);

	pMsg.header.size[1] = SET_NUMBERLB(size);

	memcpy(send, &pMsg, sizeof(pMsg));
	DataSend(aIndex, send, size);
}



void CPartySearch::RequestParty(PMSG_PARTY_REQ_REQ* lpMsg, int aIndex)
{
	LPOBJ lpObj = &gObj[aIndex];
	LPOBJ lpTarget = gObjFind(lpMsg->Name);

	if (lpTarget == 0)
	{
		return;
	}

	std::string name(lpTarget->Name);

	std::transform(name.begin(), name.end(), name.begin(), tolower);

	std::map<std::string, REGISTERED_INFO>::iterator info = this->m_Registered.find(name);

	if (info->second.RequirePassword)
	{
		if (!lpMsg->needPassword)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2379));
			return;
		}

		if (strcmp(info->second.Password, lpMsg->Password) != 0)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2380));
			return;
		}
	}

	/*if (lpObj->Map >= 82 || THANMA_MAP(lpObj->Map) != 0 || THANMA_MAP(lpTarget->Map != 0 || GVG_MAP(lpObj->Map) != 0 || GVG_MAP(lpTarget->Map) != 0 || LOANCHIEN_MAP(lpObj->Map) != 0 || LOANCHIEN_MAP(lpTarget->Map) != 0
		||  BATTLE_ROYALE(lpObj->Map) != 0 || BATTLE_ROYALE(lpTarget->Map) != 0 || CA_MAP_RANGE(lpObj->Map) != 0 || CA_MAP_RANGE(lpTarget->Map) != 0 || PEGA_VUAPK(lpObj->Map) != 0 || DAUTRUONG_CLASS(lpObj->Map) != 0))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 2, 0, gMessage.GlobalText(2381));
		return;
	}*/

	if (lpObj->PartyNumber >= 0)
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2167));
		return;
	}

	if (!strcmp(lpObj->Name, lpTarget->Name))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2858));
		return;
	}

	if (lpTarget->PartyNumber >= 0)
	{
		if (lpObj->PartyNumber == lpTarget->PartyNumber)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2858));
			return;
		}
	}

	if (info->second.OnlyGuild == true && (lpObj->GuildNumber != lpTarget->GuildNumber))
	{
		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2860));
		return;
	}

	if (info->second.OneClass == true)
	{
		int Count = 1;

		if (OBJECT_RANGE(lpTarget->PartyNumber) != 0)
		{
			Count = gParty.GetMemberCount(lpTarget->PartyNumber);
		}

		if (Count != 1)
		{
			for (int i = 0; i < Count; i++)
			{
				LPOBJ lpTarget2 = &gObj[gParty.m_PartyInfo[lpTarget->PartyNumber].Index[i]];

				if (lpTarget2->Class == lpObj->Class)
				{
					gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(2859));
					return;
				}
				
			}
		}
	}
	if (info->second.ResetMin != 0)
	{
		if (lpObj->Reset <= info->second.ResetMin)
		{
			gNotice.GCNoticeSend(lpObj->Index, 255, 0, 0, 0, 0, 0, gMessage.GlobalText(2861));
			return;
		}
		
	}
	if (info->second.ResetMax != 0)
	{
		if (lpObj->Reset >= info->second.ResetMax)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2862));
			return;
		}
	}

	if (info->second.LevelMin != 0)
	{
		if (lpObj->Level <= info->second.LevelMin)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2863));
			return;
		}

	}
	if (info->second.LevelMax != 0)
	{
		if (lpObj->Level >= info->second.LevelMax)
		{
			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GlobalText(2864));
			return;
		}
	}

	if (gParty.Create(lpTarget->Index) == 0)
	{
		if (gParty.AddMember(lpTarget->PartyNumber, lpObj->Index) == 0)
		{
			gParty.GCPartyResultSend(lpObj->Index, 2);
			gParty.GCPartyResultSend(lpTarget->Index, 2);
		}
	}
	else
	{
		if (gParty.AddMember(lpTarget->PartyNumber, lpObj->Index) == 0)
		{
			gParty.GCPartyResultSend(lpObj->Index, 2);
			gParty.GCPartyResultSend(lpTarget->Index, 2);
			gParty.Destroy(lpTarget->PartyNumber);
		}
	}
	this->GCPartyListSend(lpObj->Index);
}

void CPartySearch::SendPartySettings(LPOBJ lpObj)
{
	std::string nme(lpObj->Name);

	std::transform(nme.begin(), nme.end(), nme.begin(), tolower);

	std::map<std::string, REGISTERED_INFO>::iterator it = this->m_Registered.find(nme);

	if (it == this->m_Registered.end())
	{
		return;
	}

	PMSG_PARTYSETTINGS_SEND pMsg;

	pMsg.header.set(0xD7, 0x23, sizeof(pMsg));

	pMsg.SystemActive = true;

	pMsg.OnlyGuild = it->second.OnlyGuild;

	pMsg.OnlyAlliance = it->second.OnlyAlliance;

	pMsg.OneClass = it->second.OneClass;

	pMsg.LevelMin = it->second.LevelMin;
	pMsg.LevelMax = it->second.LevelMax;
	pMsg.ResetMin = it->second.ResetMin;
	pMsg.ResetMax = it->second.ResetMax;

	pMsg.DarkWizard = it->second.DarkWizard;

	pMsg.DarkKnight = it->second.DarkKnight;

	pMsg.Elf = it->second.Elf;

	pMsg.MagicGladiator = it->second.MagicGladiator;

	pMsg.DarkLord = it->second.DarkLord;

	pMsg.Summoner = it->second.Summoner;

	pMsg.RageFighter = it->second.RageFighter;

	pMsg.RequiredPassword = it->second.RequirePassword;

	memcpy(pMsg.Password, it->second.Password, sizeof(pMsg.Password));

	DataSend(lpObj->Index, (LPBYTE)&pMsg, sizeof(pMsg));
}
