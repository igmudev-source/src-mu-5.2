// IGMUExChangeCoin.h: interface for the CIGMUExChangeCoin class.
//
//////////////////////////////////////////////////////////////////////

#pragma once

#include "User.h"
#include "Protocol.h"

struct COIN_INFO
{
	int Index;
	int Type;
	char Form[32];
	char To[32];
	int Rate;
	int Active;
};


struct XULY_CGPACKET_COIN
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD ThaoTac;
	BYTE Type;
};

class CIGMUExChangeCoin
{
public:
	CIGMUExChangeCoin();
	virtual ~CIGMUExChangeCoin();
	void Load(char* path);
	int Active;
	void CIGMUExChangeCoin::SendExchangeInfo(int Index);
	void XuLyDoiCoin(XULY_CGPACKET_COIN* lpMsg, int aIndex);
private:
	std::vector<COIN_INFO> m_IGMUExChangeCoinInfo;
};

extern CIGMUExChangeCoin gIGMUExChangeCoin;
