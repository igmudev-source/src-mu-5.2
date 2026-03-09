// CustomHealthBar.h: interface for the CCustomHealthBar class.
//
//////////////////////////////////////////////////////////////////////

#pragma once
#include "Protocol.h"
struct CUSTOM_MENU_INFO
{
	int Active;
	char MenuName[90];
	int i;
	int Order;  // Thứ tự hiển thị tùy chọn
};



class CCustomMenu
{
public:
	CCustomMenu();
	virtual ~CCustomMenu();
	void Init();
	void LoadFileXML(char* FilePath);
	void SendMenu(int Index);

private:
	std::vector<CUSTOM_MENU_INFO> m_CustomMenuInfo;
};

extern CCustomMenu gCustomMenu;