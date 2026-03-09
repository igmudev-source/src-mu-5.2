// IpManager.h: interface for the CIpManager class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

struct IP_ADDRESS_INFO
{
	char IpAddress[16];
	WORD IpAddressCount;
	//antiflood
	WORD IpFloodAttemps;
	WORD IpBlocked;
	DWORD IpBlockedTime;
	DWORD IpTick;
	DWORD IpFloodLastTime;
	WORD IpRealUser;
};

struct IP_ADDRESS_BLOCK
{
	char IpAddress[16];
};

struct LIST_IP_QUAN_NET
{
	int Stt;
	char IpAddress[16];
	int Count;
};

class CIpManager
{
public:
	CIpManager();
	virtual ~CIpManager();
	void Load(char* path);
	int CheckIPQuanNet(char* IpAddress, int CurrentCount);
	bool CheckIpAddress(char* IpAddress);
	void InsertIpAddress(char* IpAddress);
	void RemoveIpAddress(char* IpAddress);
	//antiflood
	void InsertRealUser(char* IpAddress);
	// AntiDupe IP Block
	void BlockIpByAntiDupe(const char* IpAddress, DWORD BlockTimeMs, const char* Reason);
	bool IsIpBlockedByAntiDupe(const char* IpAddress);

	std::map<std::string, IP_ADDRESS_INFO> m_IpAddressInfo;
private:
	std::vector<LIST_IP_QUAN_NET> m_IPQuanNet;
};

extern CIpManager gIpManager;
