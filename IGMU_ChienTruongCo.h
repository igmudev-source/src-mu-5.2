#if(CHIEN_TRUONG_CO)
#include "user.h"
#include "Protocol.h"

struct INFOCTC_SENDCLIENT
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD TimeConLai;
	DWORD SoLuotMua;
	DWORD PointKillQuai;
	DWORD PartyKillPoint;
	DWORD MonterYeuCau;
	DWORD TYPE;
	DWORD FreeTime;
	DWORD WCoinBuy;
	DWORD MaxBuyDay;

};



struct CTCKILL_SENDCLIENT
{
	PSBMSG_HEAD header; // C3:F3:03
	DWORD QuaiKill;

};
struct CAPNHAT_CTC_0H
{
	PWMSG_HEAD header;
	WORD	index;
	int		TimeCTC;
	int		RegDay;
};


class cChienTruongCo
{
	public:
	cChienTruongCo();
	virtual ~cChienTruongCo();
	void LoadData(char * FilePath);
	int Enabled;
	int TimeBuyMin;
	int WCoinBuy;
	int MaxBuyDay;
	int FreeTime;

	int Class;
	int Map;
	int X;
	int Y;
	int Dir;

	int LoaiTien;
	int PointKillMonter;
	int PartyKillPoint;
	char MsgTPoint[256];

	int SLQuaiYeuCau;
	int IndexType;
	char MsgTKill[256];

	void SendInfoCTC(int aIndex,int Type);
	void CGPacketCTC(XULY_CGPACKET* aRecv, int aIndex);
	void CapNhatTimeCTC(CAPNHAT_CTC_0H* lpMsg);
	void UpdateTimeCTC(LPOBJ lpObj);
	bool Dialog(int aIndex, int aNpcIndex);
	void MonsterDie(LPOBJ Player);
	void SendKillCTC(int aIndex);
	void CheckTimeInCTC(int aIndex);
	void SetNPC();

};
extern cChienTruongCo	gChienTruongCo;
#endif