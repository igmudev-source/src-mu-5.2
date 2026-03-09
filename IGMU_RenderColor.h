#pragma once

#include "Protocol.h"


struct MESSAGE_COLOR
{
	int Index;
	char Message[256];
};


struct RENDER_COLOR
{
	int ItemIndexMin;
	int ItemIndexMax;
	int PriceWC;
	int PriceWP;
	int PriceGP;
	int TicketID;
	int TicketLevel;
	int TicketCount;
};

struct XULY_CGPACKET_COLOR
{
	PSBMSG_HEAD header; // C3:F3:03
	int PriceWc;
	int PriceWP;
	int PriceGP;
	int TicketID;
	int TicketLevel;
	int TicketCount;
	bool Type;
};

struct XULY_CGPACKET_RENDER
{
	PSBMSG_HEAD header; // C3:F3:03
	BYTE slot;
	DWORD render_glow;
};


class cIGMURenderColor
{
public:
	cIGMURenderColor();
	~cIGMURenderColor();

	void Load(char* path);
	int Enable;
	std::vector<RENDER_COLOR> m_RenderItemColor;

	RENDER_COLOR* GetRenderColorByItemIndex(int itemIndex);
	void XuLyNhuomMau(XULY_CGPACKET_RENDER* lpMsg, int aIndex);
	char* GetMessage(int index);
	std::map<int, MESSAGE_COLOR> m_MessageInfo;
	void SendListItemRender(int Index);
private:

};

extern cIGMURenderColor IGMU_RenderColor;
