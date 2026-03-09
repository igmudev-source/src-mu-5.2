// IpManager.cpp: implementation of the CIpManager class.
//
//////////////////////////////////////////////////////////////////////

#include "stdafx.h"
#include "IpManager.h"
#include "ServerInfo.h"
#include "Log.h"
#include "Util.h"
#include "MemScript.h"

CIpManager gIpManager;
//////////////////////////////////////////////////////////////////////
// Construction/Destruction
//////////////////////////////////////////////////////////////////////

CIpManager::CIpManager() // OK
{

}

CIpManager::~CIpManager() // OK
{

}

//void CIpManager::Load(char* path)
//{
//	CMemScript* lpMemScript = new CMemScript;
//
//	if (lpMemScript == 0)
//	{
//		ErrorMessageBox(MEM_SCRIPT_ALLOC_ERROR, path);
//		return;
//	}
//
//	if (lpMemScript->SetBuffer(path) == 0)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//		delete lpMemScript;
//		return;
//	}
//
//	this->m_IPQuanNet.clear();
//	try
//	{
//		while (true)
//		{
//			if (lpMemScript->GetToken() == TOKEN_END)
//			{
//				break;
//			}
//
//			int section = lpMemScript->GetNumber();
//
//			while (true)
//			{
//				if (section == 0)
//				{
//					if (strcmp("end", lpMemScript->GetAsString()) == 0)
//					{
//						break;
//					}
//
//					LIST_IP_QUAN_NET Items;
//
//					Items.Stt = lpMemScript->GetNumber();
//
//					strncpy_s(Items.IpAddress, lpMemScript->GetAsString(), sizeof(Items.IpAddress));
//
//					Items.Count = lpMemScript->GetAsNumber();
//
//					this->m_IPQuanNet.push_back(Items);
//				}
//
//				else
//				{
//					break;
//				}
//			}
//		}
//	}
//	catch (...)
//	{
//		ErrorMessageBox(lpMemScript->GetLastError());
//	}
//
//	delete lpMemScript;
//}

void CIpManager::Load(char* path)
{
	pugi::xml_document file;
	pugi::xml_parse_result result = file.load_file(path);

	if (result.status != pugi::status_ok)
	{
		ErrorMessageBox("IpManager XML load fail: %s", result.description());
		return;
	}

	this->m_IPQuanNet.clear();

	pugi::xml_node root = file.child("IpManager");
	if (!root)
	{
		ErrorMessageBox("IpManager XML: missing <IpManager>");
		return;
	}

	pugi::xml_node list = root.child("IpList");
	if (!list)
	{
		LogAdd(LOG_RED, "[IpManager] No <IpQuanNet> section");
		return;
	}

	for (pugi::xml_node ip = list.child("Ip"); ip; ip = ip.next_sibling("Ip"))
	{
		LIST_IP_QUAN_NET item;
		memset(&item, 0, sizeof(item));

		item.Stt = ip.attribute("Stt").as_int();
		item.Count = ip.attribute("Count").as_int();

		const char* addr = ip.attribute("Address").as_string();
		if (addr == 0 || addr[0] == 0)
		{
			LogAdd(LOG_RED, "[IpManager] Invalid IP Address (empty)");
			continue;
		}

		strncpy(item.IpAddress, addr, sizeof(item.IpAddress) - 1);

		this->m_IPQuanNet.push_back(item);

		LogAdd(LOG_BLUE,
			"[IpManager] Load IPQuanNet: STT=%d IP=%s Count=%d",
			item.Stt, item.IpAddress, item.Count);
	}

	LogAdd(LOG_GREEN,
		"[IpManager] Loaded %d IPQuanNet entries",
		(int)this->m_IPQuanNet.size());
}


int CIpManager::CheckIPQuanNet(char* IpAddress, int CurrentCount)
{
	for (std::vector<LIST_IP_QUAN_NET>::iterator it = m_IPQuanNet.begin();
		it != m_IPQuanNet.end(); ++it)
	{
		if (strcmp(it->IpAddress, IpAddress) == 0)
		{
			if (CurrentCount < it->Count)
				return 1;   // còn slot
			else
				return 0;   // FULL
		}
	}
	return -1; // không phải quán net
}


bool CIpManager::CheckIpAddress(char* IpAddress) // FIXED + SAFE
{
	DWORD now = GetTickCount();

	std::map<std::string, IP_ADDRESS_INFO>::iterator it =
		this->m_IpAddressInfo.find(std::string(IpAddress));

	// =============================
	// AntiFlood MODE
	// =============================
	if (gServerInfo.m_AntiFlood_Active == 1)
	{
		// --- IP chưa tồn tại ---
		if (it == this->m_IpAddressInfo.end())
		{
			// 0 = UNLIMITED
			if (gServerInfo.m_MaxIpConnection == 0)
			{
				return true;
			}
			return true;
		}

		// --- IP đang bị block ---
		if (it->second.IpBlocked != 0)
		{
			// Real user hoặc hết thời gian ban → mở ban
			if (it->second.IpRealUser == 1 ||
				(now - it->second.IpBlockedTime) > gServerInfo.m_IpConnectionBlockedTime)
			{
				it->second.IpBlocked = 0;
				it->second.IpBlockedTime = 0;

				LogAdd(LOG_RED, "IP UNBAN: %s", IpAddress);
			}
			else
			{
				return false;
			}
		}

		// --- Flood tick (spam connect < 1s) ---
		if (it->second.IpRealUser == 0 &&
			it->second.IpTick != 0 &&
			(now - it->second.IpTick) < 1000)
		{
			it->second.IpBlocked = 1;
			it->second.IpBlockedTime = now;

			LogAdd(LOG_RED, "FLOOD BAN IP: %s", IpAddress);
			return false;
		}

		it->second.IpTick = now;

		// --- Check giới hạn kết nối ---
		if (gServerInfo.m_MaxIpConnection > 0 &&
			it->second.IpAddressCount >= gServerInfo.m_MaxIpConnection)
		{
			if (it->second.IpRealUser == 0)
			{
				it->second.IpBlocked = 1;
				it->second.IpBlockedTime = now;

				LogAdd(LOG_RED, "MAX CONNECTION BAN IP: %s", IpAddress);
			}
			return false;
		}

		return true;
	}

	// =============================
	// AntiFlood OFF MODE
	// =============================

	int currentCount = 0;

	if (it != this->m_IpAddressInfo.end())
	{
		currentCount = it->second.IpAddressCount;
	}

	// ===== CHECK IP QUÁN NET =====
	int qn = this->CheckIPQuanNet(IpAddress, currentCount);

	if (qn == 1)
	{
		// IP quán net, còn slot
		return true;
	}
	else if (qn == 0)
	{
		// IP quán net nhưng FULL
		LogAdd(LOG_RED, "[IPQuanNet] FULL: %s (%d)", IpAddress, currentCount);
		return false;
	}
	// qn == -1 → IP thường

	// ===== IP THƯỜNG =====

	// 0 = UNLIMITED
	if (gServerInfo.m_MaxIpConnection == 0)
	{
		return true;
	}

	if (it == this->m_IpAddressInfo.end())
	{
		return true;
	}

	if (it->second.IpAddressCount >= gServerInfo.m_MaxIpConnection)
	{
		return false;
	}

	return true;

}


void CIpManager::InsertIpAddress(char* IpAddress) // OK
{
	IP_ADDRESS_INFO info;

	strcpy_s(info.IpAddress, IpAddress);

	info.IpAddressCount = 1;
	info.IpTick = GetTickCount();
	info.IpBlocked = 0;
	info.IpBlockedTime = 0;
	info.IpRealUser = 0;

	std::map<std::string, IP_ADDRESS_INFO>::iterator it = this->m_IpAddressInfo.find(std::string(IpAddress));

	if (it == this->m_IpAddressInfo.end())
	{
		this->m_IpAddressInfo.insert(std::pair<std::string, IP_ADDRESS_INFO>(std::string(IpAddress), info));
	}
	else
	{
		it->second.IpAddressCount++;
	}
}

void CIpManager::RemoveIpAddress(char* IpAddress) // OK
{
	std::map<std::string, IP_ADDRESS_INFO>::iterator it = this->m_IpAddressInfo.find(std::string(IpAddress));

	if (it != this->m_IpAddressInfo.end())
	{
		if (it->second.IpBlocked == 0 && (--it->second.IpAddressCount) == 0)
		{
			this->m_IpAddressInfo.erase(it);
		}
	}
}

void CIpManager::InsertRealUser(char* IpAddress) // OK
{
	std::map<std::string, IP_ADDRESS_INFO>::iterator it = this->m_IpAddressInfo.find(std::string(IpAddress));

	if (it != this->m_IpAddressInfo.end())
	{
		if (it->second.IpRealUser == 0)
		{
			it->second.IpRealUser = 1;
		}
	}
}
void CIpManager::BlockIpByAntiDupe(const char* IpAddress, DWORD BlockTimeMs, const char* Reason)
{
	DWORD now = GetTickCount();

	std::map<std::string, IP_ADDRESS_INFO>::iterator it =
		this->m_IpAddressInfo.find(std::string(IpAddress));

	if (it == this->m_IpAddressInfo.end())
	{
		IP_ADDRESS_INFO info;
		memset(&info, 0, sizeof(info));

		strcpy_s(info.IpAddress, IpAddress);
		info.IpAddressCount = 0;
		info.IpTick = now;
		info.IpBlocked = 1;
		info.IpBlockedTime = now;
		info.IpRealUser = 0;

		this->m_IpAddressInfo.insert(
			std::make_pair(std::string(IpAddress), info));
	}
	else
	{
		it->second.IpBlocked = 1;
		it->second.IpBlockedTime = now;
	}

	LogAdd(LOG_RED,
		"[ANTI_DUPE][IP_BLOCK] IP=%s Time=%u Reason=%s",
		IpAddress, BlockTimeMs, Reason);
}
bool CIpManager::IsIpBlockedByAntiDupe(const char* IpAddress)
{
	DWORD now = GetTickCount();

	std::map<std::string, IP_ADDRESS_INFO>::iterator it =
		this->m_IpAddressInfo.find(std::string(IpAddress));

	if (it == this->m_IpAddressInfo.end())
	{
		return false;
	}

	if (it->second.IpBlocked == 0)
	{
		return false;
	}

	// dùng chung thời gian unblock của AntiFlood
	if ((now - it->second.IpBlockedTime) > gServerInfo.m_IpConnectionBlockedTime)
	{
		it->second.IpBlocked = 0;
		it->second.IpBlockedTime = 0;

		LogAdd(LOG_RED, "[ANTI_DUPE][IP_UNBLOCK] IP=%s", IpAddress);
		return false;
	}

	return true;
}
