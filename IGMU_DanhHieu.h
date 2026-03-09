#include "Protocol.h"
#include "user.h"

#pragma once

// -------------------------------------------------------------------------------
struct BUY_DANH_HIEU_REQ {
  PSBMSG_HEAD h;
  int Number;
};
#if (DANH_HIEU_NEW == 1)
struct DANH_HIEU_INFO {
  int DH_minlv;
  int DH_maxlv;
  int DH_Level;
  int DH_AddPower;

  BYTE IndexNguyenLieu;
  BYTE TypeOp[5];
  DWORD ValueOp[5];
};

// -------------------------------------------------------------------------------

void RegDataSendDH(int aIndex, int TargetRank = -1);

class DanhHieu {
public:
  // ----
  DanhHieu();
  virtual ~DanhHieu();
  // ----
  void BUY_DANH_HIEU(LPOBJ lpObj, BUY_DANH_HIEU_REQ *aRecv);
  // ----
  void DANH_HIEU_OPTION(LPOBJ lpObj, bool flag);
  // ----
  void Load();
  // void	    LOAD_TXT();
  void Init();
  // void	Load1(char* path);

  int MONSTER_ID_01;

  int GetCoint(LPOBJ lpObj, int TypeCoin = 1);

  int GetPower(LPOBJ lpObj);
  int GetCH(LPOBJ lpObj);
  int GetAddPower(LPOBJ lpObj);

  int GetMinLv(LPOBJ lpObj);
  int GetMaxLv(LPOBJ lpObj);

  int Level(LPOBJ lpObj);
  // ----
  char TitleCheck[64];
  char TitleCheck1[64];
  char TitleCheck2[64];
  char TitleCheck3[64];

  DANH_HIEU_INFO m_DanhHieu;
  int m_ActiveExchange;
  void LoadXML(char *FilePath);
  void GC_CongHienRecv(LPOBJ lpObj, PMSG_CONG_HIEN_REQ* lpMsg);
  CACHE_DATA_NGUYEN_LIEU *DanhHieu::GetNhomNguyenLieu(int index);
  int DanhHieu::GetIndexNguyenLieu(LPOBJ lpObj);
  int DanhHieu::GetNumbInfoDanhHieu(int LvDanhHieu);
  DANH_HIEU_INFO *DanhHieu::GetInfoDanhHieu(int LvDanhHieu);
  bool DanhHieu::CheckItemNguyenLieu(
      LPOBJ lpObj, std::vector<CACHE_NGUYENLIEUITEM_DATA> DataNhomNguyenLieu,
      bool ClearItem);

private:
  std::vector<DANH_HIEU_INFO> m_DanhHieuInfo;
  std::map<int, CACHE_DATA_NGUYEN_LIEU> m_DataNguyenLieu;
};
extern DanhHieu gDanhHieu;
#endif

// -------------------------------------------------------------------------------