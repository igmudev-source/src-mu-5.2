#pragma once
#include "StdAfx.h"
#include "Protocol.h"
#include "DSProtocol.h"
#include "User.h"
#include <sstream>
#include <ctime>
#if(CB_CBXHINTIME)
class CBBXHInTime
{
	struct MESSAGE_INFO
	{
		int Index;
		char Message[256];
	};
	struct DATA_ITEMLIST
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

	struct DATA_NHOMTHUONG
	{
		int TopMin;
		int TopMax;
		int WC;
		int WP;
		int GP;
		int Ruud;
		std::vector<DATA_ITEMLIST> ListItemNhan;
	};
	struct DATA_DATATHUONGTOP
	{
		int Group;
		std::vector<DATA_NHOMTHUONG> ListNhomThuong;
	};
	enum STATE_TYPE_REQUEST
	{
		eSaveBXHTop,
		eGetBXHTop,
		eNhanQuaTop,
		eSaveTimeNhanQua,
	};
	//===GS <> Client
	struct DATA_DATATOPTIME
	{
		int RankIndex;
		char TimeStart[11];
		char TimeEnd[11];
		int ThuongTopGroup;
		char TextEvent[120];
		char NamePoint[60];
	};
	enum TYPE_GS_SEND_CIENT
	{
		eSendTextBXHInTime,
	};
	struct SEND_REQUEST_COUNT //GS <> Client <> DS
	{
		PSWMSG_HEAD header;
		int aIndex;
		int Count;
		int TypeRequest;
		int TypeRank;
		int TimeConLai;
	};
	struct CLIENT_CGPACKET
	{
		PSBMSG_HEAD header; // C3:F3:03
		BYTE Type;
		DWORD ThaoTac;
		int Rank;
	};
	//===Recv
	struct GS_SENDSAVE_TOP
	{
		int TypeRank;
		int  CountPoint;
	};

	struct  GS_GET_BXHTOP
	{
		int TypeRank;
		char StartTime[11];
		char EndTime[11];
	};
	struct DATA_SEND_BXHTIME
	{
		char Name[11];
		char VALUE1[50];
		char VALUE2[50];
		char VALUE3[50];
		char VALUE4[50];
		int SSTID;
		int TimeNhan;
		int CustomRanking; //rank
	};
	struct REQUEST_INFO
	{
		PSWMSG_HEAD header;
		char Account[11];
		char Name[11];
		int aIndex;
		BYTE TypeRequest;
		int Count;
	};
	//===List THuowng
	struct PMSG_CBLISTTHUONG_SEND
	{
		PSWMSG_HEAD header; // C2:F3:E2
		BYTE count;
		int WC;
		int WP;
		int GP;
		int Ruud;
		int RankTop;
	};
	struct LISTITEMMOCNAP_SENDINFO
	{
		float SizeBMD;
		int Count;
		short Index;
		BYTE Dur;
		BYTE Item[12];
		int  PeriodTime;
	};

public:
	enum TYPERANK
	{
		eRankRS,
		eRankNapThe,
		eRankGuild,
		eRankEventPoint,
		eRankTieuPhi,
		eRankKillBoss,

	};
	CBBXHInTime();
	~CBBXHInTime();
	void CBBXHInTime::LoadXML(char* FilePath);
	std::map<int, DATA_DATATHUONGTOP> mDataThuongTop;
	std::map<int, DATA_DATATOPTIME> mDataTopTime;

	void CBBXHInTime::CheckTypeDuaTopInTime(int TypeRank, int aIndex);
	void CBBXHInTime::RecvDataServer(BYTE* Recv);
	void CBBXHInTime::RecvClient(BYTE* Recv, int aIndex);
	int CBBXHInTime::GetTimeConLai(int TypeRank);
	void CBBXHInTime::ItemByteConvert(BYTE* lpMsg, DATA_ITEMLIST* Data);
	void CBBXHInTime::SendSaveBXHTop(int aIndex, int TypeTop, int CountPoint);
	void CBBXHInTime::SendSaveTimeNhanQua(int aIndex, int ID);
	DATA_DATATHUONGTOP* GetDataThuongTop(int Group);
	DATA_NHOMTHUONG* GetDataNhomThuong(int Group, int Top);
	std::map<int, MESSAGE_INFO> m_MessageInfoBP;
	char* GetMessage(int index);
};

extern CBBXHInTime gCBBXHInTime;
#endif