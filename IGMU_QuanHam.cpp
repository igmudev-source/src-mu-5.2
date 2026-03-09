#include "StdAfx.h"
#include "user.h"
#include "IGMU_QuanHam.h"
#include "DSProtocol.h"
#include "GameMain.h"
#include "Path.h"
#include "MemScript.h"
#include "Util.h"
#include "CashShop.h"
#include "Message.h"
#include "Notice.h"
#include "CustomRankUser.h"
#include "ObjectManager.h"
#include "ItemManager.h"
#include "Log.h"
#include "ServerInfo.h"
#include "CustomMenu.h"
#include "UserPanel.h"
#include "ItemOption.h"

#define MAX_QUAN_HAM 300

QuanHam gQuanHam;
// -------------------------------------------------------------------------------
QuanHam::QuanHam() // OK
{}
// -------------------------------------------------------------------------------
QuanHam::~QuanHam() // OK
{}

bool QuanHam::CheckItemNguyenLieu(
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
#if (QUAN_HAM_NEW == 1)
void QuanHam::Init() // OK
{
  ;
  this->m_QuanHam.QH_minlv = 0;
  this->m_QuanHam.QH_AddPower = 0;
  this->m_QuanHam.QH_Level = 0;
  ZeroMemory(this->m_QuanHam.TypeOp, sizeof(this->m_QuanHam.TypeOp));
  ZeroMemory(this->m_QuanHam.ValueOp, sizeof(this->m_QuanHam.ValueOp));
  this->m_ActiveExchange = 0;
}

void QuanHam::LoadXML(char *FilePath) // OK
{
  pugi::xml_document file;
  pugi::xml_parse_result res = file.load_file(FilePath);
  if (res.status != pugi::status_ok) {
    ErrorMessageBox("File %s load fail. Error: %s", FilePath,
                    res.description());
    return;
  }
  pugi::xml_node oQuanHam = file.child("QuanHam");

  this->Init();
  this->m_ActiveExchange = oQuanHam.attribute("ActiveExchange").as_int(0);
  this->m_DataNguyenLieu.clear();
  pugi::xml_node oDataYeuCau = oQuanHam.child("DataYeuCau");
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

  this->m_QuanHamInfo.clear();
  pugi::xml_node oData = oQuanHam.child("Data");
  for (pugi::xml_node oList = oData.child("List"); oList;
       oList = oList.next_sibling()) {
    QUAN_HAM_INFO info;
    info.QH_minlv = oList.attribute("Min").as_int();
    info.QH_maxlv = oList.attribute("Max").as_int();
    info.QH_Level = oList.attribute("Level").as_int();
    info.QH_AddPower = oList.attribute("AddPower").as_int();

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
    this->m_QuanHamInfo.push_back(info);
  }

  LogAdd(LOG_BLUE, "[QuanHam] Data Size %d , Nguyen Lieu %d",
         this->m_QuanHamInfo.size(), this->m_DataNguyenLieu.size());
}
CACHE_DATA_NGUYEN_LIEU *QuanHam::GetNhomNguyenLieu(int index) // OK
{
  std::map<int, CACHE_DATA_NGUYEN_LIEU>::iterator it =
      this->m_DataNguyenLieu.find(index);

  if (it == this->m_DataNguyenLieu.end()) {
    return 0;
  } else {
    return &it->second;
  }
}

QUAN_HAM_INFO *QuanHam::GetInfoQuanHam(int LvDanhHieu) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((LvDanhHieu) >= it->QH_minlv && (LvDanhHieu) <= it->QH_maxlv) {
      return &(*it);
    }
  }
  return 0;
}

int QuanHam::GetIndexNguyenLieu(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      return it->IndexNguyenLieu;
    }
  }
  return -1;
}
int QuanHam::GetCoint(LPOBJ lpObj, int TypeCoin) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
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

int QuanHam::GetMaxLv(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      if (it->QH_maxlv == -1) {
        return m_QuanHam.QH_maxlv;
      } else {
        return it->QH_maxlv;
      }
    }
  }
  return 0;
}

int QuanHam::GetMinLv(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      if (it->QH_minlv == -1) {
        return m_QuanHam.QH_minlv;
      } else {
        return it->QH_minlv;
      }
    }
  }
  return 0;
}

int QuanHam::GetPower(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      if (this->GetNhomNguyenLieu(it->IndexNguyenLieu)) {
        return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->Power;
      }
    }
  }
  return 0;
}

int QuanHam::GetCH(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      if (this->GetNhomNguyenLieu(it->IndexNguyenLieu)) {
        return this->GetNhomNguyenLieu(it->IndexNguyenLieu)->CongHien;
      }
    }
  }
  return 0;
}

int QuanHam::GetAddPower(LPOBJ lpObj) // OK
{
  int Point = 0;

  for (int n = 1; n <= lpObj->QuanHam; n++) {
    int Add = 0;

    for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
         it != this->m_QuanHamInfo.end(); it++) {
      if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
          (lpObj->QuanHam + 1) <= it->QH_maxlv) {

        Add = it->QH_AddPower;
        break;
      }
    }
    Point += Add;
  }
  return Point;
}

int QuanHam::Level(LPOBJ lpObj) // OK
{
  for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
       it != this->m_QuanHamInfo.end(); it++) {
    if ((lpObj->QuanHam + 1) >= it->QH_minlv &&
        (lpObj->QuanHam + 1) <= it->QH_maxlv) {
      if (it->QH_Level == -1) {
        return m_QuanHam.QH_Level;
      } else {
        return it->QH_Level;
      }
    }
  }
  return 0;
}

// -------------------------------------------------------------------------------
void QuanHam::QUAN_HAM_OPTION(LPOBJ lpObj, bool flag) {

  if (flag != 0) {
    return;
  }
  if (gUserPanel.buttons_active_[3] == 0) {
    return;
  }

  /*if (gBEventEndLess.mEventConfig->ActiveQuanHam && lpObj->Map ==
  gBEventEndLess.mEventConfigMAP->EventMap)
  {
          return;
  }

  if (lpObj->Map == g_pBattleRoyale.EventMap || lpObj->Map ==
  g_pBattleZombie.EventMap )
  {
          return;
  }*/

  if (lpObj->QuanHam > 0) {

    for (std::vector<QUAN_HAM_INFO>::iterator it = this->m_QuanHamInfo.begin();
         it != this->m_QuanHamInfo.end(); it++) {
      if (/*(lpObj->rDanhHieu) >= it->DH_minlv && */ (lpObj->QuanHam) >=
          it->QH_maxlv) {
        for (int n = 0; n < 5; n++) {
          gItemOption.CBInsertOption(lpObj, it->TypeOp[n], it->ValueOp[n]);
          // LogAdd(LOG_BLUE, "[%s ~ DH: %d ~ TypeOp: %d / ValueOp: %d]",
          // lpObj->Name, lpObj->rDanhHieu, it->TypeOp[n], it->ValueOp[n]);
        }
      }
    }
  }
}
// -------------------------------------------------------------------------------

void QuanHam::Load() {}
// -------------------------------------------------------------------------------
void QuanHam::BUY_QUAN_HAM(LPOBJ lpObj, BUY_QUAN_HAM_REQ *aRecv) {
  if (aRecv->Number >= 100) {
    int idThucTe = aRecv->Number - 100; // Ví dụ: 101 -> 1
    RegDataSendQH(lpObj->Index, idThucTe);
    return;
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

    if (gUserPanel.buttons_active_[3] == 0) {
      gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                           gMessage.GlobalText(2289));
      return;
    }

    // Delay Khi Click
    if ((GetTickCount() - lpObj->ClickClientSend) < 800) {
      gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                           gMessage.GlobalText(2176));
      return;
    }
    //---------------------------------------------------------
    if (true) {
      if (lpObj->QuanHam >= 200) {
        gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                             "Bạn đã đạt cấp độ Quân Hàm tối đa!");
        return;
      }
      if (lpObj->QuanHam > MAX_QUAN_HAM) {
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
                  ClearNguyenLieu)) // ItemCustom
          {
            return;
          }
        }
      }

      /*if (lpObj->Power < GetPower(lpObj))
      {
              gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
      gMessage.GlobalText(2291)); return;
      }

      if (lpObj->ElementalPoint < GetCH(lpObj))
      {
              gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
      gMessage.GlobalText(2292), GetCH(lpObj)); return;
      }*/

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

      /*if (GetCH(lpObj) > 0)
      {
              lpObj->ElementalPoint -= GetCH(lpObj);

              gCashShop.GCSendCoin(lpObj, lpObj->Coin1, lpObj->Coin2,
      lpObj->Coin3, lpObj->Ruud);

              gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
      gMessage.GlobalText(2296), GetCH(lpObj));
      }*/
      if (GetCoint(lpObj, 0) > 0) {
        lpObj->Money -= ((DWORD)GetCoint(lpObj, 0));

        GCMoneySend(lpObj->Index, lpObj->Money);
      }
      if (GetCoint(lpObj, 1) > 0 || GetCoint(lpObj, 2) > 0 ||
          GetCoint(lpObj, 3) > 0) {
        GDSetCoinSend(lpObj->Index, -GetCoint(lpObj, 1), -GetCoint(lpObj, 2),
                      -GetCoint(lpObj, 3), "BUY_QUAN_HAM");
      }

      ClearNguyenLieu = true;
      if (IndexNguyenLieu != -1) {
        if (this->GetNhomNguyenLieu(IndexNguyenLieu)) {
          if (!this->CheckItemNguyenLieu(
                  lpObj, this->GetNhomNguyenLieu(IndexNguyenLieu)->m_ItemCheck,
                  ClearNguyenLieu)) // ItemCustom
          {
            return;
          }
        }
      }

      lpObj->QuanHam += 10; // Thay Đổi

      //	lpObj->QH_ADDPOWER += GetAddPower(lpObj);

      for (std::vector<QUAN_HAM_INFO>::iterator it =
               this->m_QuanHamInfo.begin();
           it != this->m_QuanHamInfo.end(); it++) {
        if ((lpObj->QuanHam) == it->QH_maxlv) {
          gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0,
                               gMessage.GlobalText(2298), lpObj->Name,
                               lpObj->QuanHam / 10);

          gLog.Output(
              LOG_QuanHam,
              "[Quân Hàm] Chúc mừng [%s][%s] vừa lên cấp Quân Hàm Rank %d",
              lpObj->Account, lpObj->Name, lpObj->QuanHam / 10);
        }
      }

      gCustomRankUser.GCReqRankLevelUser(lpObj->Index, lpObj->Index);
      gObjectManager.CharacterCalcAttribute(lpObj->Index);
      GDCharacterInfoSaveSend(lpObj->Index);
    }
    RegDataSendQH(lpObj->Index);
    // Set Delay
    lpObj->ClickClientSend = GetTickCount();
  }

  if (aRecv->Number == 2) {
    RegDataSendQH(lpObj->Index);
  }
}

struct QUANHAM_UPDATE {
  PBMSG_HEAD2 h;
  int QH_rCoint;
  int QH_WP;
  int QH_GP;
  int QH_Zen;
  bool QH_ItemCheck;
  int QH_Power;
  int QH_CongHien;
  int QH_minlv;
  int QH_Level;
  int QUAN_HAM;

  BYTE TypeOp[5];
  DWORD ValueOp[5];
};

void RegDataSendQH(int aIndex, int TargetRank) {
  QUANHAM_UPDATE rSend;
  LPOBJ lpObj = &gObj[aIndex];
  rSend.h.set((LPBYTE)&rSend, 0xF3, 15, sizeof(rSend));

  // --- LOGIC TÁCH BIỆT: OPTION HIỆN TẠI VÀ YÊU CẦU TIẾP THEO ---
  int OptionIDXML, ReqIDXML;

  if (TargetRank > 0) // Khi bạn click vào icon (Xem trước)
  {
    OptionIDXML = TargetRank * 10;
    ReqIDXML = TargetRank * 10;
  } else // Khi vừa mở bảng (Mặc định)
  {
    OptionIDXML = lpObj->QuanHam; // Lấy Option của cấp ĐANG CÓ (Ô BÊN TRÁI)
    ReqIDXML =
        lpObj->QuanHam + 10; // Lấy Yêu cầu của cấp TIẾP THEO (Ô BÊN PHẢI)
  }

  // 1. Gửi Option của cấp độ OptionIDXML (Dame, HP...)
  QUAN_HAM_INFO *GetInfoOp = gQuanHam.GetInfoQuanHam(OptionIDXML);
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

  // 2. Gửi Yêu cầu nâng cấp của cấp độ ReqIDXML (Reset, Zen...)
  QUAN_HAM_INFO *GetInfoReq = gQuanHam.GetInfoQuanHam(ReqIDXML);
  if (GetInfoReq) {
    CACHE_DATA_NGUYEN_LIEU *m_YeuCau =
        gQuanHam.GetNhomNguyenLieu(GetInfoReq->IndexNguyenLieu);
    if (m_YeuCau) {
      rSend.QH_Zen = m_YeuCau->Zen;
      rSend.QH_rCoint = m_YeuCau->WC;
      rSend.QH_WP = m_YeuCau->WP;
      rSend.QH_GP = m_YeuCau->GP;
      rSend.QH_ItemCheck = m_YeuCau->m_ItemCheck.size();
    }
    rSend.QH_Level = GetInfoReq->QH_Level; // Điểm Reset yêu cầu
  }

  rSend.QUAN_HAM =
      lpObj->QuanHam; // Gửi cấp thực tế về để Client tính toán icon
  DataSend(aIndex, (LPBYTE)&rSend, sizeof(rSend));
}
void QuanHam::GC_CongHienRecv(LPOBJ lpObj, PMSG_CONG_HIEN_REQ *lpMsg) {
  if (!this->m_ActiveExchange)
    return;

  if (lpMsg->Amount <= 0)
    return;
  if (lpObj->Coin1 < lpMsg->Amount)
    return;

  // Dùng GDSetCoinSend (delta) để đảm bảo nhất quán với DB
  // Tránh race condition: nếu tự modify memory + GDCharacterInfoSaveSend,
  // BUY_QUAN_HAM gọi GDSetCoinSend(-GP) trước khi full save xử lý → GP âm DB
  if (lpMsg->Type == 1) {
    GDSetCoinSend(lpObj->Index, -lpMsg->Amount, +lpMsg->Amount, 0,
                  "CongHien_QH_ThanhTich");
  } else {
    GDSetCoinSend(lpObj->Index, -lpMsg->Amount, 0, +lpMsg->Amount,
                  "CongHien_QH_DanhVong");
  }

  gCashShop.GCSendCoin(lpObj, lpObj->Coin1, lpObj->Coin2, lpObj->Coin3);
  RegDataSendQH(lpObj->Index); // Refresh UI QuanHam
}

#endif