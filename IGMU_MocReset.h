#pragma once
#if(MOC_RESET)
#include "DefaultClassInfo.h"
#include "User.h"
#include "Protocol.h"
#include "SkillManager.h"

struct MESSAGE_INFO_MOCRS
{
	int Index;
	char Message[256];
};
struct DATA_ITEMMOCRS
{
	float SizeBMD;
	int Count;
	int IndexItem;
	int LvItem;
	int Dur;
	int Skill;
	int Luck;
	int Opt;
	int Exc;
	int Anc;
	int SK[MAX_SOCKET_OPTION];
	int SKBonus;
	int HSD;
	int Class[MAX_CLASS];
};
struct DATA_MOCRS
{
	int IndexMocRS;
	int GiaTriRS;
	int WC;
	int WP;
	int GP;
	int Ruud;
	std::vector<DATA_ITEMMOCRS> ListItemNhan;
};
//===List Moc Nap
struct PMSG_MOCRS_SEND
{
	PSWMSG_HEAD header; // C2:F3:E2
	BYTE count;
	int NhanMocRS;
	int TongRS;
};

struct ListMocRSSend
{
	int IndexMocRS;
	int GiaTriRS;
};
//===List THuowng
struct PMSG_LISTTHUONGRS_SEND
{
	PSWMSG_HEAD header; // C2:F3:E2
	BYTE count;
	int WC;
	int WP;
	int GP;
	int Ruud;
};
struct LISTITEMMOCRS_SENDINFO
{
	float SizeBMD;
	int Count;
	short Index;
	BYTE Dur;
	BYTE Item[12];
	int  PeriodTime;
};
class gXTMocReset
{
public:
	gXTMocReset();
	virtual ~gXTMocReset();
	void LoadFileXML(char* FilePath);
	void gXTMocReset::UserSendClientInfo(int aIndex, int TypeMocNap);
	void gXTMocReset::SendListNhanThuong(int aIndex, int MocNap, int TypeMocNap);
	void gXTMocReset::NhanThuongMocNap(int aIndex, int MocNap, int TypeMocNap);
	bool gXTMocReset::ActionNhanThuong(LPOBJ lpObj, int MocNap, int NhanMocNap, int TongNap, DATA_MOCRS* DataMocNapNhan);
	enum TYPE_NHAN_MOCNAP
	{
		eNhanMocRS,
		eNhanMocSeason,
	};
	DATA_MOCRS* gXTMocReset::GetDataMocNap(int TypeMocNap, int MocNap);
private:
	//===Mess
	int Enable;
	int Firework;
	int Notice;
	std::map<int, MESSAGE_INFO_MOCRS> m_MessageInfoBP;
	std::map<int, DATA_MOCRS> m_DataRSSeason;
	std::map<int, DATA_MOCRS> m_DataRS;
	char* GetMessage(int index);
};

extern gXTMocReset gMocReset;

#endif