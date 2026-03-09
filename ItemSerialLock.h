#pragma once
#include <map>
#include "Log.h"
#include "IpManager.h"
#include "User.h"
#include "CommandManager.h"

#define SERIAL_LOCK_TIMEOUT 15000 // 15 giây
#define ANTIDUPE_LIMIT 5
#define ANTIDUPE_WINDOW 60000 // 60s

struct ANTI_DUPE_RECORD
{
	int Count;
	DWORD FirstTick;
};
struct SERIAL_LOCK_INFO
{
	int OwnerIndex;
	DWORD Tick;
};

class CItemSerialLock
{
public:
	void Init()
	{
		this->m_Lock.clear();
		m_Data.clear();
	}

	bool TryLock(DWORD serial, int aIndex)
	{
		LPOBJ lpObj = &gObj[aIndex];

		if (serial == 0)
			return false;

		DWORD now = GetTickCount();

		std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = this->m_Lock.find(serial);
		if (it != this->m_Lock.end())
		{
			gLog.Output(LOG_HACK,
				"[ANTI_DUPE][SERIAL_CONFLICT] Acc: %s, Name: %s, serial=%08X owner=%d new=%d dt=%u",
				lpObj->Account, lpObj->Name,serial,
				it->second.OwnerIndex,
				aIndex,
				now - it->second.Tick);
			// timeout → auto unlock
			if (now - it->second.Tick > SERIAL_LOCK_TIMEOUT)
			{
				this->m_Lock.erase(it);
			}
			else
			{
				return false;
			}
		}

		SERIAL_LOCK_INFO info;
		info.OwnerIndex = aIndex;
		info.Tick = now;

		this->m_Lock.insert(std::make_pair(serial, info));
		return true;
	}

	void Unlock(DWORD serial)
	{
		if (serial == 0)
			return;

		this->m_Lock.erase(serial);
	}

	void UnlockByOwner(int aIndex)
	{
		LPOBJ lpObj = &gObj[aIndex];

		for (std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = this->m_Lock.begin();
			it != this->m_Lock.end(); )
		{
			if (it->second.OwnerIndex == aIndex)
			{
				gLog.Output(LOG_HACK,
					"[ANTI_DUPE][UNLOCK_BY_OWNER] aIndex=%d Acc: %s, Name: %s serial=%08X",
					aIndex, lpObj->Account, lpObj->Name, it->first);

				it = this->m_Lock.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

	bool IsLocked(DWORD serial)
	{
		if (serial == 0)
			return false;

		DWORD now = GetTickCount();

		std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = this->m_Lock.find(serial);
		if (it == this->m_Lock.end())
		{
			return false;
		}

		// quá timeout → coi như không lock
		if (now - it->second.Tick > SERIAL_LOCK_TIMEOUT)
		{
			gLog.Output(LOG_HACK,
				"[ANTI_DUPE][SERIAL_TIMEOUT_AUTO_CLEAR] serial=%08X owner=%d dt=%u",
				serial,
				it->second.OwnerIndex,
				now - it->second.Tick);

			this->m_Lock.erase(it);
			return false;
		}

		return true;
	}

	void Tick()
	{
		DWORD now = GetTickCount();

		for (std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = this->m_Lock.begin();
			it != this->m_Lock.end(); )
		{
			if (now - it->second.Tick > SERIAL_LOCK_TIMEOUT)
			{
				gLog.Output(LOG_HACK,
					"[ANTI_DUPE][TIMEOUT_UNLOCK] serial=%08X owner=%d dt=%u",
					it->first, it->second.OwnerIndex, now - it->second.Tick);

				it = this->m_Lock.erase(it);
			}
			else
			{
				++it;
			}
		}
	}

	bool AddFlag(const char* account, const char* ip, const char* reason)
	{
		DWORD now = GetTickCount();
		std::string key = std::string(account) + "|" + std::string(ip);

		ANTI_DUPE_RECORD& rec = m_Data[key];

		if (rec.Count == 0)
		{
			rec.FirstTick = now;
		}

		rec.Count++;

		gLog.Output(LOG_HACK,
			"[ANTI_DUPE][FLAG] Acc=%s IP=%s Count=%d Reason=%s",
			account, ip, rec.Count, reason);

		// quá 5 lần trong 60s → block
		if (rec.Count >= ANTIDUPE_LIMIT && (now - rec.FirstTick) < ANTIDUPE_WINDOW)
		{
			return true;
		}

		return false;
	}

	void Reset(int aIndex)
	{
		LPOBJ lpObj = &gObj[aIndex];
		if (!lpObj) return;

		std::string key = std::string(lpObj->Account) + "|" + std::string(lpObj->IpAddr);
		m_Data.erase(key);
	}

	void AntiDupe_HandleBan(LPOBJ lpObj, const char* reason)
	{
		if (!lpObj) return;

		// ===== LOG =====
		gLog.Output(LOG_HACK,
			"[ANTI_DUPE][BAN_TRIGGER] Acc=%s IP=%s Reason=%s",
			lpObj->Account, lpObj->IpAddr, reason);

		// ===== 1. BLOCK IP =====
		std::string ip = lpObj->IpAddr;
		auto it = gIpManager.m_IpAddressInfo.find(ip);
		if (it != gIpManager.m_IpAddressInfo.end())
		{
			it->second.IpBlocked = 1;
			it->second.IpBlockedTime = GetTickCount();

			gLog.Output(LOG_HACK,
				"[ANTI_DUPE][IP_BLOCK] IP=%s",
				ip.c_str());
		}

		// ===== 2. BAN TẤT CẢ ACCOUNT CÙNG IP =====
		for (int i = OBJECT_START_USER; i < MAX_OBJECT; i++)
		{
			if (!gObjIsConnectedGP(i))
				continue;

			if (strcmp(gObj[i].IpAddr, lpObj->IpAddr) != 0)
				continue;

			gLog.Output(LOG_HACK,
				"[ANTI_DUPE][BAN_ACCOUNT] Acc=%s IP=%s",
				gObj[i].Account, gObj[i].IpAddr);

			// Ban vĩnh viễn = days rất lớn
			char arg[32];
			sprintf(arg, "%s %d", gObj[i].Name, 36500); // 100 năm

			gCommandManager.CommandBlocAcc(lpObj, arg);

			gObjUserKill(i);
		}

		// ===== 3. RESET FLAG =====
		Reset(lpObj->Index);
	}

	bool IsOwner(DWORD serial, int aIndex)
	{
		if (serial == 0)
			return false;

		DWORD now = GetTickCount();

		std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = m_Lock.find(serial);
		if (it == m_Lock.end())
			return false;

		// quá timeout thì coi như không lock
		if (now - it->second.Tick > SERIAL_LOCK_TIMEOUT)
		{
			m_Lock.erase(it);
			return false;
		}

		return (it->second.OwnerIndex == aIndex);
	}

	bool TryLockOrOwner(DWORD serial, int aIndex)
	{
		if (serial == 0)
			return false;

		DWORD now = GetTickCount();

		std::map<DWORD, SERIAL_LOCK_INFO>::iterator it = m_Lock.find(serial);
		if (it != m_Lock.end())
		{
			// ✅ CHÍNH CHỦ → refresh tick
			if (it->second.OwnerIndex == aIndex)
			{
				it->second.Tick = now;
				return true;
			}

			// timeout thì cho takeover
			if (now - it->second.Tick > SERIAL_LOCK_TIMEOUT)
			{
				m_Lock.erase(it);
			}
			else
			{
				return false;
			}
		}

		SERIAL_LOCK_INFO info;
		info.OwnerIndex = aIndex;
		info.Tick = now;
		m_Lock[serial] = info;
		return true;
	}



private:
	std::map<DWORD, SERIAL_LOCK_INFO> m_Lock;
	std::map<std::string, ANTI_DUPE_RECORD> m_Data;
};

extern CItemSerialLock gItemSerialLock;
