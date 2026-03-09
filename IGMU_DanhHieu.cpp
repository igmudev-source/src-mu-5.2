#include "StdAfx.h"

#include "CashShop.h"
#include "CustomMenu.h"
#include "CustomRankUser.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "IGMU_DanhHieu.h"
#include "IGMU_EventThanMa.h"
#include "IGMU_GreatPK.h"
#include "ItemManager.h"
#include "ItemOption.h"
#include "Log.h"
#include "MemScript.h"
#include "Message.h"
#include "Notice.h"
#include "ObjectManager.h"
#include "Path.h"
#include "ServerInfo.h"
#include "UserPanel.h"
#include "Util.h"
#include "user.h"

#define MAX_DANH_HIEU 500

DanhHieu gDanhHieu;
// -------------------------------------------------------------------------------
DanhHieu::DanhHieu() // OK
{}
// -------------------------------------------------------------------------------
DanhHieu::~DanhHieu() // OK
{}
#if (DANH_HIEU_NEW == 1)
void DanhHieu::Init() // OK
{
  this->m_DanhHieu.DH_minlv = 0;
  this->m_DanhHieu.DH_AddPower = 0;
  ZeroMemory(this->m_DanhHieu.TypeOp, sizeof(this->m_DanhHieu.TypeOp));
  this->m_ActiveExchange = 0;
}
void DanhHieu::LoadXML(char *FilePath) // OK
{
  pugi::xml_document file;
  pugi::xml_parse_result res = file.load_file(FilePath);
  if (res.status != pugi::status_ok) {
    ErrorMessageBox("File %s load fail. Error: %s", FilePath,
                    res.description());
    return;
  }
  pugi::xml_node oDanhHieu = file.child("DanhHieu");

  this->Init();
  this->m_ActiveExchange = oDanhHieu.attribute("ActiveExchange").as_int(0);
  this->m_DataNguyenLieu.clear();
  pugi::xml_node oDataYeuCau = oDanhHieu.child("DataYeuCau");
  for (pugi::xml_node oNguyenLieu = oDataYeuCau.child("NguyenLieu");
       oNguyenLieu; oNguyenLieu = oNguyenLieu.next_sibling()) {
    CACHE_DATA_NGUYEN_LIEU infoNguyenLieu;
    infoNguyenLieu.Index = oNguyenLieu.attribute("Index").as_int(-1);
    infoNguyenLieu.Zen = oNguyenLieu.attribute("Zen").as_int();
    infoNguyenLieu.WC = oNguyenLieu.attribute("WC").as_int();
    infoNguyenLieu.WP = oNguyenLieu.attribute("WP").as_int();
    infoNguyenLieu.GP = oNguyenLieu.attribute("GP").as_int();
    infoNguyenLieu.Power = oNguyenLieu.attribute("Power").as_int();
    infoNguyenLieu.CongHien = oNguyenLieu.attribute("CongHien").as_int();
    infoNguyenLieu.m_ItemCheck.clear();
    for (pugi::xml_node oItemCheck = oNguyenLieu.child("Item"); oItemCheck;
         oItemCheck = oItemCheck.next_sibling()) {
      CACHE_NGUYENLIEUITEM_DATA infoItemCheck;
      infoItemCheck.SL = oItemCheck.attribute("SL").as_int();
      infoItemCheck.Type = oItemCheck.attribute("Type").as_int();
      infoItemCheck.IndexItem = oItemCheck.attribute("IndexItem").as_int();
      infoItemCheck.Level = oItemCheck.attribute("Level").as_int();
      infoItemCheck.Skill = oItemCheck.attribute("Skill").as_int();
      infoItemCheck.Luck = oItemCheck.attribute("Luck").as_int();
      infoItemCheck.Option = oItemCheck.attribute("Option").as_int();
      infoItemCheck.ExlOp = oItemCheck.attribute("ExlOp").as_int();
      infoNguyenLieu.m_ItemCheck.push_back(infoItemCheck);
    }
    this->m_DataNguyenLieu.insert(std::pair<int, CACHE_DATA_NGUYEN_LIEU>(
        infoNguyenLieu.Index, infoNguyenLieu));
  }

  this->m_DanhHieuInfo.clear();
  pugi::xml_node oData = oDanhHieu.child("Data");
  for (pugi::xml_node oList = oData.child("List"); oList;
       oList = oList.next_sibling()) {
    DANH_HIEU_INFO info;
    info.DH_minlv = oList.attribute("Min").as_int();
    info.DH_maxlv = oList.attribute("Max").as_int();
    info.DH_Level = oList.attribute("Level").as_int();
    info.DH_AddPower = oList.attribute("AddPower").as_int();

    info.IndexNguyenLieu = oList.attribute("IndexNguyenLieu").as_int();
    info.TypeOp[0] = oList.attribute("TypeOp1").as_int(0);
    info.ValueOp[0] = oList.attribute("ValueOp1").as_int(0);
    //==
    info.TypeOp[1] = oList.attribute("TypeOp2").as_int(0);
    info.ValueOp[1] = oList.attribute("ValueOp2").as_int(0);
    //==
    info.TypeOp[2] = oList.attribute("TypeOp3").as_int(0);
    info.ValueOp[2] = oList.attribute("ValueOp3").as_int(0);
    //==
    info.TypeOp[3] = oList.attribute("TypeOp4").as_int(0);
    info.ValueOp[3] = oList.attribute("ValueOp4").as_int(0);
    //==
    info.TypeOp[4] = oList.attribute("TypeOp5").as_int(0);
    info.ValueOp[4] = oList.attribute("ValueOp5").as_int(0);
    this->m_DanhHieuInfo.push_back(info);
  }

  LogAdd(LOG_BLUE, "[DanhHieu] Data Size %d , Nguyen Lieu %d",
         this->m_DanhHieuInfo.size(), this->m_DataNguyenLieu.size());
}

CACHE_DATA_NGUYEN_LIEU *DanhHieu::GetNhomNguyenLieu(int index) // OK
{
  std::map<int, CACHE_DATA_NGUYEN_LIEU>::iterator it =
      this->m_DataNguyenLieu.find(index);

  if (it == this->m_DataNguyenLieu.end()) {
    return 0;
  } else {
    return &it->second;
  }
}

DANH_HIEU_INFO *DanhHieu::GetInfoDanhHieu(int LvDanhHieu) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((LvDanhHieu) >= it->DH_minlv && (LvDanhHieu) <= it->DH_maxlv) {
      return &(*it);
    }
  }
  return 0;
}

int DanhHieu::GetIndexNguyenLieu(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      return it->IndexNguyenLieu;
    }
  }
  return -1;
}
int DanhHieu::GetCoint(LPOBJ lpObj, int TypeCoin) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (this->GetNhomNguyenLieu(it->IndexNguyenLieu)) {
        if (TypeCoin == 0)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->Zen;
        if (TypeCoin == 1)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->WC;
        if (TypeCoin == 2)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->WP;
        if (TypeCoin == 3)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->GP;
        if (TypeCoin == 4)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->Power;
        if (TypeCoin == 5)
          return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->CongHien;
      }
    }
  }
  return 0;
}

int DanhHieu::GetMaxLv(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (it->DH_maxlv == -1) {
        return m_DanhHieu.DH_maxlv;
      } else {
        return it->DH_maxlv;
      }
    }
  }
  return 0;
}

int DanhHieu::GetMinLv(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (it->DH_minlv == -1) {
        return m_DanhHieu.DH_minlv;
      } else {
        return it->DH_minlv;
      }
    }
  }
  return 0;
}

int DanhHieu::GetPower(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (this->GetNhomNguyenLieu(it->IndexNguyenLieu)) {
        return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->Power;
      }
    }
  }
  return 0;
}

int DanhHieu::GetCH(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (this->GetNhomNguyenLieu(it->IndexNguyenLieu)) {
        return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->CongHien;
      }
    }
  }
  return 0;
}

int DanhHieu::GetAddPower(LPOBJ lpObj) // OK
{
  int Point = 0;

  for (int n = 1; n <= lpObj->DanhHieu; n++) {
    int Add = 0;

    for (std::vector<DANH_HIEU_INFO>::iterator it =
             this->m_DanhHieuInfo.begin();
         it != this->m_DanhHieuInfo.end(); it++) {
      if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
          (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
        Add = it->DH_AddPower;
        break;
      }
    }
    Point += Add;
  }
  return Point;
}

int DanhHieu::Level(LPOBJ lpObj) // OK
{
  for (std::vector<DANH_HIEU_INFO>::iterator it = this->m_DanhHieuInfo.begin();
       it != this->m_DanhHieuInfo.end(); it++) {
    if ((lpObj->DanhHieu + 1) >= it->DH_minlv &&
        (lpObj->DanhHieu + 1) <= it->DH_maxlv) {
      if (it->DH_Level == -1) {
        return m_DanhHieu.DH_Level;
      } else {
        return it->DH_Level;
      }
    }
  }
  return 0;
}

// -------------------------------------------------------------------------------
void DanhHieu::DANH_HIEU_OPTION(LPOBJ lpObj, bool flag) {
  if (flag != 0) {
    return;
  }

  if (!gUserPanel.buttons_active_[2]) {
    return;
  }

  /*if (gBEventEndLess.mEventConfig->ActiveDanhHieu && lpObj->Map ==
  gBEventEndLess.mEventConfigMAP->EventMap)
  {
          return;
  }*/

  if (/*lpObj->Map == g_pBattleRoyale.EventMap || lpObj->Map ==
         g_pBattleZombie.EventMap || lpObj->Map ==
         gBEventEndLess.mEventConfigMAP->EventMap ||*/
      lpObj->Map == gGreatPK.EventMap || lpObj->Map == gThanMaChien.EventMap ||
      lpObj->Map == 108 || lpObj->Map == 102) {
    return;
  }

  if (lpObj->DanhHieu > 0) {
    for (std::vector<DANH_HIEU_INFO>::iterator it =
             this->m_DanhHieuInfo.begin();
         it != this->m_DanhHieuInfo.end(); it++) {
      if (/*(lpObj->DanhHieu) >= it->DH_minlv && */ (lpObj->DanhHieu) >=
          it->DH_maxlv) {
        for (int n = 0; n < 5; n++) {
          gItemOption.CBInsertOption(lpObj, it->TypeOp[n], it->ValueOp[n]);
          // LogAdd(LOG_BLUE, "[%s ~ DH: %d ~ TypeOp: %d / ValueOp: %d]",
          // lpObj->Name, lpObj->DanhHieu, it->TypeOp[n], it->ValueOp[n]);
        }
      }
    }
  }
}
// -------------------------------------------------------------------------------

void DanhHieu::Load() {}

bool DanhHieu::CheckItemNguyenLieu(
    LPOBJ lpObj, std::vector<CACHE_NGUYENLIEUITEM_DATA> DataNhomNguyenLieu,
    bool ClearItem) {
  bool KQCheck = true;

  for (std::vector<CACHE_NGUYENLIEUITEM_DATA>::iterator it =
           DataNhomNguyenLieu.begin();
       it != DataNhomNguyenLieu.end(); it++) {

    if (it->SL > 0) {
      if (it->SL > gItemManager.GetItemCountInInventory(
                       lpObj->Index, it->IndexItem, it->Level, it->ExlOp,
                       it->Skill, it->Luck, it->Option)) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2297), it->SL,
                             gItemManager.GetItemName(it->IndexItem));
        KQCheck = false;
        return KQCheck;
      }
    }
  }
  if (ClearItem) {
    //==Xoa Item
    if (KQCheck) {
      for (std::vector<CACHE_NGUYENLIEUITEM_DATA>::iterator it =
               DataNhomNguyenLieu.begin();
           it != DataNhomNguyenLieu.end(); it++) {
        if (it->SL > 0) {
          gItemManager.DeleteItemsCount(lpObj->Index, it->IndexItem, it->Level,
                                        it->SL, it->ExlOp, it->Skill, it->Luck,
                                        it->Option);
        }
      }
    }
  }
  return KQCheck;
}

// -------------------------------------------------------------------------------
void DanhHieu::BUY_DANH_HIEU(LPOBJ lpObj, BUY_DANH_HIEU_REQ *aRecv) {
  if (aRecv->Number >= 100) {
    int idThucTe =
        aRecv->Number - 100; // Trừ lại 100 để lấy đúng mốc ID (101 -> 1)
    RegDataSendDH(lpObj->Index, idThucTe);
    return; // KẾT THÚC LUÔN, tuyệt đối không chạy xuống logic Mua bên dưới
  }

  if (aRecv->Number == 1) {
    if (lpObj->Interface.type == INTERFACE_CHAOS_BOX ||
        lpObj->Interface.type == INTERFACE_TRADE ||
        lpObj->Interface.type == INTERFACE_PARTY ||
        lpObj->Interface.type == INTERFACE_WAREHOUSE ||
        lpObj->Interface.type == INTERFACE_PERSONAL_SHOP ||
        lpObj->Interface.type == INTERFACE_CASH_SHOP ||
        lpObj->Interface.type == INTERFACE_TRAINER ||
        lpObj->Interface.use != 0 || lpObj->State == OBJECT_DELCMD ||
        lpObj->DieRegen != 0 || lpObj->Teleport != 0 || lpObj->PShopOpen != 0 ||
        lpObj->ChaosLock != 0 || lpObj->SkillSummonPartyTime != 0) {
      gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                           gMessage.GlobalText(659));
      return;
    }

    if (gUserPanel.buttons_active_[2] == 0) {
      gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                           gMessage.GlobalText(2289));
      return;
    }

    if ((GetTickCount() - lpObj->ClickClientSend) < 800) {
      gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                           gMessage.GlobalText(2176));
      return;
    }

    if (true) {
      if (lpObj->DanhHieu >= 200) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             "Bạn đã đạt cấp độ Danh Hiệu tối đa!");
        return;
      }
      if (lpObj->DanhHieu > MAX_DANH_HIEU) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2290));
        return;
      }

      int ClearNguyenLieu = 0;
      int IndexNguyenLieu = this->GetIndexNguyenLieu(lpObj);
      if (IndexNguyenLieu != -1) {
        if (this->GetNhomNguyenLieu(IndexNguyenLieu)) {
          if (!this->CheckItemNguyenLieu(
                  lpObj, this->GetNhomNguyenLieu(IndexNguyenLieu)->m_ItemCheck,
                  ClearNguyenLieu)) {
            return;
          }
        }
      }

      if (lpObj->Money < GetCoint(lpObj, 0) && GetCoint(lpObj, 0) > 0) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2293), GetCoint(lpObj, 0));
        return;
      }

      if (lpObj->Coin1 < GetCoint(lpObj, 1) && GetCoint(lpObj, 1) > 0) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2327), GetCoint(lpObj, 1));
        return;
      }

      if (lpObj->Coin2 < GetCoint(lpObj, 2) && GetCoint(lpObj, 2) > 0) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2328), GetCoint(lpObj, 2));
        return;
      }

      if (lpObj->Coin3 < GetCoint(lpObj, 3) && GetCoint(lpObj, 3) > 0) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2329), GetCoint(lpObj, 3));
        return;
      }

      if (lpObj->Reset < Level(lpObj)) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2294), Level(lpObj));
        return;
      }

      if (GetCH(lpObj) > 0 && lpObj->Guild == 0) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             gMessage.GlobalText(2295));
        return;
      }

      if (GetCoint(lpObj, 0) > 0) {
        lpObj->Money -= ((DWORD)GetCoint(lpObj, 0));
        GCMoneySend(lpObj->Index, lpObj->Money);
      }

      if (GetCoint(lpObj, 1) > 0 || GetCoint(lpObj, 2) > 0 ||
          GetCoint(lpObj, 3) > 0) {
        GDSetCoinSend(lpObj->Index, -GetCoint(lpObj, 1), -GetCoint(lpObj, 2),
                      -GetCoint(lpObj, 3), "BUY_DANH_HIEU");
      }

      ClearNguyenLieu = true;
      if (IndexNguyenLieu != -1) {
        if (this->GetNhomNguyenLieu(IndexNguyenLieu)) {
          if (!this->CheckItemNguyenLieu(
                  lpObj, this->GetNhomNguyenLieu(IndexNguyenLieu)->m_ItemCheck,
                  ClearNguyenLieu)) {
            return;
          }
        }
      }

      lpObj->DanhHieu += 10;

      gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);
      gObjectManager.CharacterCalcAttribute(lpObj->Index);
      GDCharacterInfoSaveSend(lpObj->Index);
    }

    RegDataSendDH(lpObj->Index); // Gửi mặc định (-1)
    lpObj->ClickClientSend = GetTickCount();
  }

  if (aRecv->Number == 2) {
    RegDataSendDH(lpObj->Index); // Gửi mặc định (-1)
  }
}
struct DanhHieu_UPDATE {
  PBMSG_HEAD2 h;

  int DH_rCoint; // WC
  int DH_WP;
  int DH_GP;
  int DH_Zen;
  bool DH_ItemCheck;
  int DH_Power;
  int DH_CongHien;
  int DH_minlv;
  int DH_Level;
  int DANH_HIEU;

  BYTE TypeOp[5];
  DWORD ValueOp[5];
};

void RegDataSendDH(int aIndex, int TargetRank) {
  DanhHieu_UPDATE rSend;
  LPOBJ lpObj = &gObj[aIndex];
  rSend.h.set((LPBYTE)&rSend, 0xF3, 0xC3, sizeof(rSend));

  // --- LOGIC TÁCH BIỆT: OPTION ĐANG CÓ VÀ YÊU CẦU TIẾP THEO ---
  int OptionIDXML, ReqIDXML;

  if (TargetRank > 0) // Khi click icon xem trước
  {
    OptionIDXML = TargetRank * 10;
    ReqIDXML = TargetRank * 10;
  } else // Khi vừa mở bảng (Mặc định)
  {
    OptionIDXML = lpObj->DanhHieu;   // Option cấp ĐANG CÓ (Ô BÊN TRÁI)
    ReqIDXML = lpObj->DanhHieu + 10; // Yêu cầu cấp TIẾP THEO (Ô BÊN PHẢI)
  }

  // 1. Lấy Option (Dame, HP...) theo OptionIDXML
  DANH_HIEU_INFO *GetInfoOp = gDanhHieu.GetInfoDanhHieu(OptionIDXML);
  ZeroMemory(rSend.TypeOp, sizeof(rSend.TypeOp));
  ZeroMemory(rSend.ValueOp, sizeof(rSend.ValueOp));
  if (GetInfoOp) {
    for (int n = 0; n < 5; n++) {
      if (GetInfoOp->TypeOp[n] == -1 || GetInfoOp->ValueOp[n] <= 0)
        continue;
      rSend.TypeOp[n] = GetInfoOp->TypeOp[n];
      rSend.ValueOp[n] = GetInfoOp->ValueOp[n];
    }
  }

  // 2. Lấy Yêu cầu (Reset, Tiền...) theo ReqIDXML
  DANH_HIEU_INFO *GetInfoReq = gDanhHieu.GetInfoDanhHieu(ReqIDXML);
  if (GetInfoReq) {
    CACHE_DATA_NGUYEN_LIEU *m_YeuCau =
        gDanhHieu.GetNhomNguyenLieu(GetInfoReq->IndexNguyenLieu);
    if (m_YeuCau) {
      rSend.DH_Zen = m_YeuCau->Zen;
      rSend.DH_rCoint = m_YeuCau->WC;
      rSend.DH_WP = m_YeuCau->WP;
      rSend.DH_GP = m_YeuCau->GP;
      rSend.DH_ItemCheck = m_YeuCau->m_ItemCheck.size();
    }
    rSend.DH_Level = GetInfoReq->DH_Level; // Điểm Reset yêu cầu
  } else                                   // Max Rank
  {
    rSend.DH_Zen = 0;
    rSend.DH_rCoint = 0;
    rSend.DH_WP = 0;
    rSend.DH_GP = 0;
    rSend.DH_ItemCheck = 0;
    rSend.DH_Level = 0;
  }

  rSend.DANH_HIEU = lpObj->DanhHieu;
  DataSend(aIndex, (LPBYTE)&rSend, sizeof(rSend));
}
void DanhHieu::GC_CongHienRecv(LPOBJ lpObj, PMSG_CONG_HIEN_REQ *lpMsg) {
  if (!this->m_ActiveExchange)
    return;

  if (lpMsg->Amount <= 0)
    return;

  // 1. Kiểm tra điểm Cống Hiến (Coin1)
  if (lpObj->Coin1 < lpMsg->Amount)
    return;

  // 2. Dùng GDSetCoinSend (delta) để đảm bảo nhất quán với DB
  //    Tránh race condition: nếu tự modify memory + GDCharacterInfoSaveSend,
  //    BUY_DANH_HIEU gọi GDSetCoinSend(-GP) trước khi full save xử lý → GP âm
  //    DB
  if (lpMsg->Type == 1) {
    GDSetCoinSend(lpObj->Index, -lpMsg->Amount, +lpMsg->Amount, 0,
                  "CongHien_DH_ThanhTich");
  } else {
    GDSetCoinSend(lpObj->Index, -lpMsg->Amount, 0, +lpMsg->Amount,
                  "CongHien_DH_DanhVong");
  }

  // 3. Gửi điểm về Client để cập nhật giao diện
  gCashShop.GCSendCoin(lpObj, lpObj->Coin1, lpObj->Coin2, lpObj->Coin3);
  RegDataSendDH(lpObj->Index); // Refresh UI DanhHieu
}
#endif