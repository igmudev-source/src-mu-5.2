#include "StdAfx.h"
#include "IGMU_SetItemOption.h"
#include "ItemOption.h"
#include "ItemManager.h"
#include "MemScript.h"
#include "Util.h"
#include "Protocol.h"
#include "Notice.h"
#include "DSProtocol.h"
#include "Log.h"
#include "ItemLevel.h"
#if(XT_CustomSetItemOption)

XTSetItemOption gXTSetItemOption;

XTSetItemOption::XTSetItemOption()
{

}


XTSetItemOption::~XTSetItemOption()
{
}
void XTSetItemOption::LoadXML(char* FilePath)
{


	pugi::xml_document file;
	pugi::xml_parse_result res = file.load_file(FilePath);
	if (res.status != pugi::status_ok) {
		ErrorMessageBox("File %s load fail. Error: %s", FilePath, res.description());
		return;
	}
	//--
	pugi::xml_node oCustomSetItemOption = file.child("CustomSetItemOption");
	//= Config NPC
	this->Enable = oCustomSetItemOption.attribute("Enable").as_int();


	if (!this->Enable) return;

	//===Set
	this->m_SetItemData.Clear();
	pugi::xml_node oSetItem = oCustomSetItemOption.child("SetItem");

	this->m_SetItemData.ShowIcon = oSetItem.attribute("ShowIcon").as_int();
	this->m_SetItemData.Notice = oSetItem.attribute("Notice").as_int();
	strcpy_s(this->m_SetItemData.Msg, oSetItem.attribute("Msg").as_string());

	for (pugi::xml_node Item = oSetItem.child("Item"); Item; Item = Item.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item.attribute("IndexMin").as_int();
		info.IndexMax = Item.attribute("IndexMax").as_int();
		info.ItemLevel = Item.attribute("ItemLevel").as_int();
		info.ItemLuck = Item.attribute("ItemLuck").as_int();
		info.ItemOption = Item.attribute("ItemOption").as_int();
		info.Excellent = Item.attribute("Excellent").as_int();

		info.TypeOp[0] = Item.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item.attribute("ValueOp6").as_int(0);


		this->m_SetItemData.m_ItemOptData.push_back(info);
	}
	//=== VuKhi_1
	this->m_SlotItemData[VuKhi_1].Clear();
	pugi::xml_node oVuKhi_1 = oCustomSetItemOption.child("VuKhi_1");

	this->m_SlotItemData[VuKhi_1].ShowIcon = oVuKhi_1.attribute("ShowIcon").as_int();
	this->m_SlotItemData[VuKhi_1].Notice = oVuKhi_1.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[VuKhi_1].Msg, oVuKhi_1.attribute("Msg").as_string());

	for (pugi::xml_node Item_VuKhi1 = oVuKhi_1.child("Item"); Item_VuKhi1; Item_VuKhi1 = Item_VuKhi1.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_VuKhi1.attribute("IndexMin").as_int();
		info.IndexMax = Item_VuKhi1.attribute("IndexMax").as_int();
		info.ItemLevel = Item_VuKhi1.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_VuKhi1.attribute("ItemLuck").as_int();
		info.ItemOption = Item_VuKhi1.attribute("ItemOption").as_int();
		info.Excellent = Item_VuKhi1.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_VuKhi1.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_VuKhi1.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_VuKhi1.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_VuKhi1.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_VuKhi1.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_VuKhi1.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_VuKhi1.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_VuKhi1.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_VuKhi1.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_VuKhi1.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_VuKhi1.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_VuKhi1.attribute("ValueOp6").as_int(0);

		this->m_SlotItemData[VuKhi_1].m_ItemOptData.push_back(info);
	}
	//=== VuKhi_2
	this->m_SlotItemData[VuKhi_2].Clear();
	pugi::xml_node oVuKhi_2 = oCustomSetItemOption.child("VuKhi_2");

	this->m_SlotItemData[VuKhi_2].ShowIcon = oVuKhi_2.attribute("ShowIcon").as_int();
	this->m_SlotItemData[VuKhi_2].Notice = oVuKhi_2.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[VuKhi_2].Msg, oVuKhi_2.attribute("Msg").as_string());

	for (pugi::xml_node Item_VuKhi_2 = oVuKhi_2.child("Item"); Item_VuKhi_2; Item_VuKhi_2 = Item_VuKhi_2.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_VuKhi_2.attribute("IndexMin").as_int();
		info.IndexMax = Item_VuKhi_2.attribute("IndexMax").as_int();
		info.ItemLevel = Item_VuKhi_2.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_VuKhi_2.attribute("ItemLuck").as_int();
		info.ItemOption = Item_VuKhi_2.attribute("ItemOption").as_int();
		info.Excellent = Item_VuKhi_2.attribute("Excellent").as_int();
		info.TypeOp[0] = Item_VuKhi_2.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_VuKhi_2.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_VuKhi_2.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_VuKhi_2.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_VuKhi_2.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_VuKhi_2.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_VuKhi_2.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_VuKhi_2.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_VuKhi_2.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_VuKhi_2.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_VuKhi_2.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_VuKhi_2.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[VuKhi_2].m_ItemOptData.push_back(info);
	}
	//=== DayChuyen
	this->m_SlotItemData[DayChuyen].Clear();
	pugi::xml_node oDayChuyen = oCustomSetItemOption.child("DayChuyen");

	this->m_SlotItemData[DayChuyen].ShowIcon = oDayChuyen.attribute("ShowIcon").as_int();
	this->m_SlotItemData[DayChuyen].Notice = oDayChuyen.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[DayChuyen].Msg, oDayChuyen.attribute("Msg").as_string());

	for (pugi::xml_node Item_DayChuyen = oDayChuyen.child("Item"); Item_DayChuyen; Item_DayChuyen = Item_DayChuyen.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_DayChuyen.attribute("IndexMin").as_int();
		info.IndexMax = Item_DayChuyen.attribute("IndexMax").as_int();
		info.ItemLevel = Item_DayChuyen.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_DayChuyen.attribute("ItemLuck").as_int();
		info.ItemOption = Item_DayChuyen.attribute("ItemOption").as_int();
		info.Excellent = Item_DayChuyen.attribute("Excellent").as_int();
		info.TypeOp[0] = Item_DayChuyen.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_DayChuyen.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_DayChuyen.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_DayChuyen.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_DayChuyen.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_DayChuyen.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_DayChuyen.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_DayChuyen.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_DayChuyen.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_DayChuyen.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_DayChuyen.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_DayChuyen.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[DayChuyen].m_ItemOptData.push_back(info);
	}
	//=== Ring_1
	this->m_SlotItemData[Ring_1].Clear();
	pugi::xml_node oRing_1 = oCustomSetItemOption.child("Ring_1");

	this->m_SlotItemData[Ring_1].ShowIcon = oRing_1.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Ring_1].Notice = oRing_1.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Ring_1].Msg, oRing_1.attribute("Msg").as_string());

	for (pugi::xml_node Item_Ring_1 = oRing_1.child("Item"); Item_Ring_1; Item_Ring_1 = Item_Ring_1.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Ring_1.attribute("IndexMin").as_int();
		info.IndexMax = Item_Ring_1.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Ring_1.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Ring_1.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Ring_1.attribute("ItemOption").as_int();
		info.Excellent = Item_Ring_1.attribute("Excellent").as_int();
		info.TypeOp[0] = Item_Ring_1.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Ring_1.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Ring_1.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Ring_1.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Ring_1.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Ring_1.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Ring_1.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Ring_1.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Ring_1.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Ring_1.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Ring_1.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Ring_1.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Ring_1].m_ItemOptData.push_back(info);
	}
	//=== Ring_2
	this->m_SlotItemData[Ring_2].Clear();
	pugi::xml_node oRing_2 = oCustomSetItemOption.child("Ring_2");

	this->m_SlotItemData[Ring_2].ShowIcon = oRing_2.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Ring_2].Notice = oRing_2.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Ring_2].Msg, oRing_2.attribute("Msg").as_string());

	for (pugi::xml_node Item_Ring_2 = oRing_2.child("Item"); Item_Ring_2; Item_Ring_2 = Item_Ring_2.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Ring_2.attribute("IndexMin").as_int();
		info.IndexMax = Item_Ring_2.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Ring_2.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Ring_2.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Ring_2.attribute("ItemOption").as_int();
		info.Excellent = Item_Ring_2.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_Ring_2.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Ring_2.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Ring_2.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Ring_2.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Ring_2.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Ring_2.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Ring_2.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Ring_2.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Ring_2.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Ring_2.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Ring_2.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Ring_2.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Ring_2].m_ItemOptData.push_back(info);
	}
	//=== Pet
	this->m_SlotItemData[Pet].Clear();
	pugi::xml_node oPet = oCustomSetItemOption.child("Pet");

	this->m_SlotItemData[Pet].ShowIcon = oPet.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Pet].Notice = oPet.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Pet].Msg, oPet.attribute("Msg").as_string());

	for (pugi::xml_node Item_Pet = oPet.child("Item"); Item_Pet; Item_Pet = Item_Pet.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Pet.attribute("IndexMin").as_int();
		info.IndexMax = Item_Pet.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Pet.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Pet.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Pet.attribute("ItemOption").as_int();
		info.Excellent = Item_Pet.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_Pet.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Pet.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Pet.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Pet.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Pet.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Pet.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Pet.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Pet.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Pet.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Pet.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Pet.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Pet.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Pet].m_ItemOptData.push_back(info);
	}
	//=== Wing
	this->m_SlotItemData[Wing].Clear();
	pugi::xml_node oWing = oCustomSetItemOption.child("Wing");

	this->m_SlotItemData[Wing].ShowIcon = oWing.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Wing].Notice = oWing.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Wing].Msg, oWing.attribute("Msg").as_string());

	for (pugi::xml_node Item_Wing = oWing.child("Item"); Item_Wing; Item_Wing = Item_Wing.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Wing.attribute("IndexMin").as_int();
		info.IndexMax = Item_Wing.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Wing.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Wing.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Wing.attribute("ItemOption").as_int();
		info.Excellent = Item_Wing.attribute("Excellent").as_int();
		info.TypeOp[0] = Item_Wing.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Wing.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Wing.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Wing.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Wing.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Wing.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Wing.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Wing.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Wing.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Wing.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Wing.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Wing.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Wing].m_ItemOptData.push_back(info);
	}
	//=== Ring_3
	this->m_SlotItemData[Ring_3].Clear();
	pugi::xml_node oRing_3 = oCustomSetItemOption.child("Ring_3");

	this->m_SlotItemData[Ring_3].ShowIcon = oRing_3.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Ring_3].Notice = oRing_3.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Ring_3].Msg, oRing_3.attribute("Msg").as_string());

	for (pugi::xml_node Item_Ring_3 = oRing_3.child("Item"); Item_Ring_3; Item_Ring_3 = Item_Ring_3.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Ring_3.attribute("IndexMin").as_int();
		info.IndexMax = Item_Ring_3.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Ring_3.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Ring_3.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Ring_3.attribute("ItemOption").as_int();
		info.Excellent = Item_Ring_3.attribute("Excellent").as_int();
		info.TypeOp[0] = Item_Ring_3.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Ring_3.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Ring_3.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Ring_3.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Ring_3.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Ring_3.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Ring_3.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Ring_3.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Ring_3.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Ring_3.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Ring_3.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Ring_3.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Ring_3].m_ItemOptData.push_back(info);
	}
	//=== Ring_4
	this->m_SlotItemData[Ring_4].Clear();
	pugi::xml_node oRing_4 = oCustomSetItemOption.child("Ring_4");

	this->m_SlotItemData[Ring_4].ShowIcon = oRing_4.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Ring_4].Notice = oRing_4.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Ring_4].Msg, oRing_4.attribute("Msg").as_string());

	for (pugi::xml_node Item_Ring_4 = oRing_4.child("Item"); Item_Ring_4; Item_Ring_4 = Item_Ring_4.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Ring_4.attribute("IndexMin").as_int();
		info.IndexMax = Item_Ring_4.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Ring_4.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Ring_4.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Ring_4.attribute("ItemOption").as_int();
		info.Excellent = Item_Ring_4.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_Ring_4.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Ring_4.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Ring_4.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Ring_4.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Ring_4.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Ring_4.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Ring_4.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Ring_4.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Ring_4.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Ring_4.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Ring_4.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Ring_4.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Ring_4].m_ItemOptData.push_back(info);
	}
	//=== Pet_2
	this->m_SlotItemData[Pet_2].Clear();
	pugi::xml_node oPet_2 = oCustomSetItemOption.child("Pet_2");

	this->m_SlotItemData[Pet_2].ShowIcon = oPet_2.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Pet_2].Notice = oPet_2.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Pet_2].Msg, oPet_2.attribute("Msg").as_string());

	for (pugi::xml_node Item_Pet_2 = oPet_2.child("Item"); Item_Pet_2; Item_Pet_2 = Item_Pet_2.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Pet_2.attribute("IndexMin").as_int();
		info.IndexMax = Item_Pet_2.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Pet_2.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Pet_2.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Pet_2.attribute("ItemOption").as_int();
		info.Excellent = Item_Pet_2.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_Pet_2.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Pet_2.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Pet_2.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Pet_2.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Pet_2.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Pet_2.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Pet_2.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Pet_2.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Pet_2.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Pet_2.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Pet_2.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Pet_2.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Pet_2].m_ItemOptData.push_back(info);
	}

	//=== Pet_3
	this->m_SlotItemData[Pet_3].Clear();
	pugi::xml_node oPet_3 = oCustomSetItemOption.child("Pet_3");

	this->m_SlotItemData[Pet_3].ShowIcon = oPet_3.attribute("ShowIcon").as_int();
	this->m_SlotItemData[Pet_3].Notice = oPet_3.attribute("Notice").as_int();
	strcpy_s(this->m_SlotItemData[Pet_3].Msg, oPet_3.attribute("Msg").as_string());

	for (pugi::xml_node Item_Pet_3 = oPet_3.child("Item"); Item_Pet_3; Item_Pet_3 = Item_Pet_3.next_sibling())
	{
		ITEM_OPT_DATA info = { 0 };

		info.IndexMin = Item_Pet_3.attribute("IndexMin").as_int();
		info.IndexMax = Item_Pet_3.attribute("IndexMax").as_int();
		info.ItemLevel = Item_Pet_3.attribute("ItemLevel").as_int();
		info.ItemLuck = Item_Pet_3.attribute("ItemLuck").as_int();
		info.ItemOption = Item_Pet_3.attribute("ItemOption").as_int();
		info.Excellent = Item_Pet_3.attribute("Excellent").as_int();

		info.TypeOp[0] = Item_Pet_3.attribute("TypeOp1").as_int(0);
		info.ValueOp[0] = Item_Pet_3.attribute("ValueOp1").as_int(0);
		//==
		info.TypeOp[1] = Item_Pet_3.attribute("TypeOp2").as_int(0);
		info.ValueOp[1] = Item_Pet_3.attribute("ValueOp2").as_int(0);
		//==
		info.TypeOp[2] = Item_Pet_3.attribute("TypeOp3").as_int(0);
		info.ValueOp[2] = Item_Pet_3.attribute("ValueOp3").as_int(0);
		//==
		info.TypeOp[3] = Item_Pet_3.attribute("TypeOp4").as_int(0);
		info.ValueOp[3] = Item_Pet_3.attribute("ValueOp4").as_int(0);
		//==
		info.TypeOp[4] = Item_Pet_3.attribute("TypeOp5").as_int(0);
		info.ValueOp[4] = Item_Pet_3.attribute("ValueOp5").as_int(0);
		//==
		info.TypeOp[5] = Item_Pet_3.attribute("TypeOp6").as_int(0);
		info.ValueOp[5] = Item_Pet_3.attribute("ValueOp6").as_int(0);
		this->m_SlotItemData[Pet_3].m_ItemOptData.push_back(info);
	}
	this->m_SlotItemData[None].Clear();

	LogAdd(LOG_BLUE, "[CustomItemSetOption]  Set [%d] VK1 [%d] VK2 [%d] DayC [%d]", this->m_SetItemData.m_ItemOptData.size(), this->m_SlotItemData[VuKhi_1].m_ItemOptData.size(), this->m_SlotItemData[VuKhi_2].m_ItemOptData.size(), this->m_SlotItemData[DayChuyen].m_ItemOptData.size());
	LogAdd(LOG_BLUE, "[CustomItemSetOption]  Ring1 [%d] Ring2 [%d] Pet [%d] Wing [%d]", this->m_SlotItemData[Ring_1].m_ItemOptData.size(), this->m_SlotItemData[Ring_2].m_ItemOptData.size(), this->m_SlotItemData[Pet].m_ItemOptData.size(), this->m_SlotItemData[Wing].m_ItemOptData.size());
	LogAdd(LOG_BLUE, "[CustomItemSetOption]  Ring3 [%d] Ring4 [%d] Pet2 [%d] Pet3 [%d]", this->m_SlotItemData[Ring_3].m_ItemOptData.size(), this->m_SlotItemData[Ring_4].m_ItemOptData.size(), this->m_SlotItemData[Pet_2].m_ItemOptData.size(), this->m_SlotItemData[Pet_3].m_ItemOptData.size());
}

//void XTSetItemOption::ShowNotice(int SlotItem, LPOBJ lpObj)
//{
//	if (!this->Enable) return;
//
//	int typeSlot = GetTypeSlot(SlotItem);
//
//	// Lấy tên vật phẩm
//	const char* itemName = this->GetTextNameBuff(lpObj, typeSlot);
//
//	// Kiểm tra dữ liệu từ GetTextNameBuff
//	//LogAdd(LOG_RED, "[ShowNotice] Slot: %d, ItemName: %s", typeSlot, itemName);
//
//	// Kiểm tra nếu itemName bị lỗi
//	if (strcmp(itemName, "No NAME") == 0 || strlen(itemName) == 0)
//	{
//		LogAdd(LOG_RED, "[ShowNotice] ERROR: Invalid item name for Slot: %d", typeSlot);
//		return;
//	}
//
//	// Sao chép Msg gốc và thay thế %d thành %s
//	char formattedMsg[256];
//	memset(formattedMsg, 0, sizeof(formattedMsg));
//
//	const char* rawMsg = this->m_SlotItemData[typeSlot].Msg;
//	if (strstr(rawMsg, "%d") != NULL)
//	{
//		// Thay thế %d bằng %s để tránh lỗi
//		char tempMsg[256];
//		memset(tempMsg, 0, sizeof(tempMsg));
//		strncpy(tempMsg, rawMsg, sizeof(tempMsg) - 1);
//		for (int i = 0; i < strlen(tempMsg); i++)
//		{
//			if (tempMsg[i] == '%' && tempMsg[i + 1] == 'd')
//			{
//				tempMsg[i + 1] = 's'; // Chuyển %d -> %s
//			}
//		}
//
//		// Định dạng thông báo với itemName
//		sprintf(formattedMsg, tempMsg, itemName);
//	}
//	else
//	{
//		sprintf(formattedMsg, rawMsg, itemName);
//	}
//
//	// Debug log kiểm tra thông báo cuối cùng
//	//LogAdd(LOG_RED, "[ShowNotice] Slot: %d, Message: %s", typeSlot, formattedMsg);
//
//	// Gửi thông báo đến game
//	gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, formattedMsg);
//
//	//LogAdd(LOG_RED, "[GCNoticeSend] Sending Message: %s", formattedMsg);
//}

//void XTSetItemOption::ShowNotice(int SlotItem, LPOBJ lpObj)
//{
//	if (!this->Enable) return;
//	//==Notice Set
//	if (SlotItem >= 2 && SlotItem < 7)
//	{
//
//		if (this->m_SetItemData.Notice && (lpObj->XT_SetItemBonus != -1))
//		{
//			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->m_SetItemData.Msg, lpObj->XT_SetItemLevel);
//		}
//	}
//	if (this->m_SlotItemData[GetTypeSlot(SlotItem)].Notice && (lpObj->XT_SlotItemBonus[GetTypeSlot(SlotItem)] != -1))
//	{
//		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetTextNameBuff(lpObj, GetTypeSlot(SlotItem)));
//	}
//}

void XTSetItemOption::ShowNotice(int SlotItem, LPOBJ lpObj)
{
	if (!this->Enable)
	{
		//LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] Feature disabled. Exit.");
		return;
	}

	//LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] SlotItem: %d", SlotItem);

	//==Notice Set
	if (SlotItem >= 2 && SlotItem < 7)
	{
		//LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] Checking set item bonus. XT_SetItemBonus: %d", lpObj->XT_SetItemBonus);

		if (this->m_SetItemData.Notice && (lpObj->XT_SetItemBonus != -1))
		{
			/*LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] Showing set item notice. Msg: %s | Level: %d",
				this->m_SetItemData.Msg, lpObj->XT_SetItemLevel);*/

			gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->m_SetItemData.Msg, lpObj->XT_SetItemLevel);
		}
	}

	/*int typeSlot = GetTypeSlot(SlotItem);

	LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] Checking slot item. SlotType: %d | SlotItemBonus: %d",
		typeSlot, lpObj->XT_SlotItemBonus[typeSlot]);*/

	if (this->m_SlotItemData[GetTypeSlot(SlotItem)].Notice && (lpObj->XT_SlotItemBonus[GetTypeSlot(SlotItem)] != -1))
	{
		//char* buffText = this->GetTextNameBuff(lpObj, typeSlot);

		//LogAdd(LOG_BLUE, "[XTSetItemOption::ShowNotice] Showing slot item notice. BuffText: %s", this->GetTextNameBuff(lpObj, GetTypeSlot(SlotItem)));

		gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, this->GetTextNameBuff(lpObj, GetTypeSlot(SlotItem)));
	}
}



int XTSetItemOption::CheckSetItemEffect(CItem* lpItem)
{

	if (this->m_SetItemData.m_ItemOptData.empty()) return -1;

	int GetIndexItemSet = (lpItem->m_Index % 512);
	//for (std::vector<ITEM_OPT_DATA>::iterator it = this->m_SetItemData.m_ItemOptData.begin(); it != this->m_SetItemData.m_ItemOptData.end(); it++)
	for (int i = 0; i < this->m_SetItemData.m_ItemOptData.size(); i++)
	{
		ITEM_OPT_DATA* it = &this->m_SetItemData.m_ItemOptData[i];
		if (GetIndexItemSet >= it->IndexMin && GetIndexItemSet <= it->IndexMax)
		{
			if (it->ItemLevel != lpItem->m_Level && it->ItemLevel != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 1 (%d)", TypeSlot);
				continue;
			}
			if (it->ItemLuck != lpItem->m_Option2 && it->ItemLuck != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 2 (%d)", TypeSlot);
				continue;
			}
			if (it->ItemOption != lpItem->m_Option3 && it->ItemOption != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 3 (%d)", TypeSlot);
				continue;
			}
			if (GetExlCount(lpItem->m_NewOption) < it->Excellent && it->Excellent != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 4 (%d)", TypeSlot);
				continue;
			}
			//LogAdd(LOG_RED, "CheckSetItemEffect %d", i);
			return i;
		}
	}
	return -1;
}
int XTSetItemOption::CheckSlotItemEffect(CItem* lpItem, int TypeSlot)
{
	if (TypeSlot >= None || TypeSlot < 0) return -1;

	if (this->m_SlotItemData[TypeSlot].m_ItemOptData.empty()) return -1;

	int GetIndexItemSet = lpItem->m_Index;


	//for (std::vector<ITEM_OPT_DATA>::iterator it = this->m_SlotItemData[TypeSlot].m_ItemOptData.begin(); it != this->m_SlotItemData[TypeSlot].m_ItemOptData.end(); it++)
	//{
	for (int i = 0; i < this->m_SlotItemData[TypeSlot].m_ItemOptData.size(); i++)
	{
		ITEM_OPT_DATA* it = &this->m_SlotItemData[TypeSlot].m_ItemOptData[i];
		if (GetIndexItemSet >= it->IndexMin && GetIndexItemSet <= it->IndexMax)
		{
			if (it->ItemLevel != lpItem->m_Level && it->ItemLevel != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 1 (%d)", TypeSlot);
				continue;
			}
			if (it->ItemLuck != lpItem->m_Option2 && it->ItemLuck != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 2 (%d)", TypeSlot);
				continue;
			}
			if (it->ItemOption != lpItem->m_Option3 && it->ItemOption != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 3 (%d)", TypeSlot);
				continue;
			}
			if (GetExlCount(lpItem->m_NewOption) < it->Excellent && it->Excellent != -1)
			{
				//LogAdd(LOG_RED, "CheckSlotItemEffect 4 (%d)", TypeSlot);
				continue;
			}
			return i;
		}
	}
	return -1;
}
int XTSetItemOption::GetTypeSlot(int SlotInv)
{
	switch (SlotInv)
	{
	case 0: return DATA_SLOT_TYPE::VuKhi_1; break;
	case 1: return DATA_SLOT_TYPE::VuKhi_2; break;
	case 9: return DATA_SLOT_TYPE::DayChuyen; break;
	case 10: return DATA_SLOT_TYPE::Ring_1; break;
	case 11: return DATA_SLOT_TYPE::Ring_2; break;
	case 7: return DATA_SLOT_TYPE::Wing; break;
	case 8: return DATA_SLOT_TYPE::Pet; break;
	case 237: return DATA_SLOT_TYPE::Pet_2; break;
	case 238: return DATA_SLOT_TYPE::Pet_3; break;
	case 239: return DATA_SLOT_TYPE::Ring_3; break;
	case 240: return DATA_SLOT_TYPE::Ring_4; break;
	default:
		break;
	}
	return  DATA_SLOT_TYPE::None;
}

int XTSetItemOption::GetSlotType(int SlotInv)
{
	switch (SlotInv)
	{
	case  DATA_SLOT_TYPE::VuKhi_1:    return  0; break;
	case  DATA_SLOT_TYPE::VuKhi_2:    return  1; break;
	case  DATA_SLOT_TYPE::DayChuyen:  return  9; break;
	case  DATA_SLOT_TYPE::Ring_1:     return  10; break;
	case  DATA_SLOT_TYPE::Ring_2:     return  11; break;
	case  DATA_SLOT_TYPE::Wing:       return  7; break;
	case  DATA_SLOT_TYPE::Pet:        return  8; break;
	case  DATA_SLOT_TYPE::Pet_2:      return  237; break;
	case  DATA_SLOT_TYPE::Pet_3:      return  238; break;
	case  DATA_SLOT_TYPE::Ring_3:     return  239; break;
	case  DATA_SLOT_TYPE::Ring_4:     return  240; break;
	default:
		break;
	}
	return  -1;
}

//char* XTSetItemOption::GetTextNameBuff(LPOBJ lpObj, int SlotInv)
//{
//	int NumberSlotInv = this->GetSlotType(SlotInv);
//
//	if (NumberSlotInv != -1)
//	{
//		CItem* ItemSelect = &lpObj->Inventory[NumberSlotInv];
//		if (ItemSelect->IsItem())
//		{
//			char mNameBuff[70] = { 0 };
//			wsprintf(mNameBuff, this->m_SlotItemData[SlotInv].Msg, gItemLevel.GetItemName(ItemSelect->m_Index, ItemSelect->m_Level), lpObj->XT_SlotItemLevel[SlotInv]);
//			return mNameBuff;
//		}
//	}
//	return "No NAME";
//}

//char* XTSetItemOption::GetTextNameBuff(LPOBJ lpObj, int SlotInv)
//{
//	//LogAdd(LOG_BLUE, "[XTSetItemOption::GetTextNameBuff] Begin -> SlotInv: %d", SlotInv);
//
//	int NumberSlotInv = this->GetSlotType(SlotInv);
//
//	//LogAdd(LOG_BLUE, "[XTSetItemOption::GetTextNameBuff] GetSlotType: %d", NumberSlotInv);
//
//	if (NumberSlotInv != -1)
//	{
//		CItem* ItemSelect = &lpObj->Inventory[NumberSlotInv];
//
//		if (ItemSelect->IsItem())
//		{
//			const char* itemName = gItemLevel.GetItemName(ItemSelect->m_Index, ItemSelect->m_Level);
//			int level = lpObj->XT_SlotItemLevel[SlotInv];
//			const char* msgFormat = this->m_SlotItemData[SlotInv].Msg;
//
//			//LogAdd(LOG_BLUE, "[XTSetItemOption::GetTextNameBuff] ItemIndex: %d | Level: %d | Name: %s", ItemSelect->m_Index, ItemSelect->m_Level, itemName);
//			//LogAdd(LOG_BLUE, "[XTSetItemOption::GetTextNameBuff] MsgFormat: %s | BuffLevel: %d", msgFormat, level);
//
//			static char mNameBuff[70]; // dùng static để đảm bảo con trỏ trả về không trỏ vào vùng nhớ cục bộ
//			memset(mNameBuff, 0, sizeof(mNameBuff));
//
//			wsprintf(mNameBuff, msgFormat, itemName, level);
//
//			//LogAdd(LOG_BLUE, "[XTSetItemOption::GetTextNameBuff] Result: %s", mNameBuff);
//
//			return mNameBuff;
//		}
//		/*else
//		{
//			LogAdd(LOG_RED, "[XTSetItemOption::GetTextNameBuff] Slot %d is empty or not an item.", NumberSlotInv);
//		}*/
//	}
//	/*else
//	{
//		LogAdd(LOG_RED, "[XTSetItemOption::GetTextNameBuff] Invalid slot type for SlotInv: %d", SlotInv);
//	}*/
//
//	return (char*)"No NAME";
//}

char* XTSetItemOption::GetTextNameBuff(LPOBJ lpObj, int SlotType)
{
	// SlotType là kiểu (VuKhi_1, VuKhi_2, Pet_3, ...)
	int inv = this->GetSlotType(SlotType); // map ngược sang ô inventory thực tế (0,1,7,8,237..)
	if (inv == -1) {
		//LogAdd(LOG_RED, "[XTSetItemOption::GetTextNameBuff] Invalid SlotType=%d", SlotType);
		return (char*)"No NAME";
	}

	CItem* pItem = &lpObj->Inventory[inv];
	if (pItem->IsItem() == 0 || pItem->m_IsValidItem == 0 || pItem->m_Durability == 0) {
		//LogAdd(LOG_RED, "[XTSetItemOption::GetTextNameBuff] Slot %d empty", inv);
		return (char*)"No NAME";
	}

	const char* itemName = gItemLevel.GetItemName(pItem->m_Index, pItem->m_Level);

	// LẤY LEVEL: ưu tiên SlotItemLevel đã tính; nếu <0 (chưa kịp set / nơi khác set âm) thì fallback về m_Level thật
	int level = lpObj->XT_SlotItemLevel[SlotType];
	if (level < 0) {
		level = pItem->m_Level;
	}

	const char* fmt = this->m_SlotItemData[SlotType].Msg;

	static char mNameBuff[70];
	memset(mNameBuff, 0, sizeof(mNameBuff));

	// Mặc định định dạng "%s +%d"
	// Nếu cấu hình Msg chỉ có "%s" (không có %d) thì wsprintf vẫn an toàn (tham số thừa bị bỏ qua)
	wsprintf(mNameBuff, fmt, itemName, level);

	return mNameBuff;
}


void XTSetItemOption::AddBonusSlotType(LPOBJ lpObj, int TypeSlot) // OK
{
	if (!this->Enable) return;
	if (TypeSlot >= None || TypeSlot < 0) return;

	if (lpObj->XT_SlotItemBonus[TypeSlot] != -1)
	{

		ITEM_OPT_DATA* it = &this->m_SlotItemData[TypeSlot].m_ItemOptData[lpObj->XT_SlotItemBonus[TypeSlot]];
		//==Thong bao

		if (this->m_SlotItemData[TypeSlot].ShowIcon)
		{
			PMSG_CUSTOM_SLOTITEMOPTION pMsg = { 0 };
			// ---
			pMsg.h.set(0xD3, 0x42, sizeof(pMsg));
			pMsg.IconBuff = this->m_SlotItemData[TypeSlot].ShowIcon;
			pMsg.SlotType = TypeSlot;
			pMsg.BonusLevel = lpObj->XT_SlotItemLevel[TypeSlot];
			for (int i = 0; i < 6; i++)
			{
				pMsg.TypeOp[i] = it->TypeOp[i];
				pMsg.ValueOp[i] = it->ValueOp[i];
			}
			memcpy(pMsg.NameBuff, this->GetTextNameBuff(lpObj, TypeSlot), sizeof(pMsg.NameBuff));
			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
		}

		for (int n = 0; n < 6; n++)
		{
			if (it->TypeOp[n] == -1 || it->ValueOp[n] <= 0) continue;
			gItemOption.CBInsertOption(lpObj, it->TypeOp[n], it->ValueOp[n]);
		}
	

	}
	else
	{
		if (this->m_SlotItemData[TypeSlot].ShowIcon)
		{
			PMSG_CUSTOM_SLOTITEMOPTION pMsg = { 0 };
			// ---
			pMsg.h.set(0xD3, 0x42, sizeof(pMsg));
			pMsg.SlotType = TypeSlot;
			pMsg.BonusLevel = -1;
			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
	//===============
}

//void XTSetItemOption::CalcItemCommonOption(LPOBJ lpObj, bool flag, bool ShowMess) // OK
//{
//	if (!this->Enable) return;
//
//	if (flag != 0)
//	{
//		for (int i = 0; i < DATA_SLOT_TYPE::MaxSlot; i++)
//		{
//			lpObj->XT_SlotItemBonus[i] = -1;
//			lpObj->XT_SlotItemLevel[i] = 0;
//		}
//
//		return;
//	}
//
//	//if (lpObj->Map == g_pBattleRoyale.EventMap || lpObj->Map == g_pBattleZombie.EventMap || lpObj->Map == gBEventEndLess.mEventConfigMAP->EventMap)
//	//{
//	//	//gNotice.GCNoticeSend(lpObj->Index, 1, 0, 0, 0, 0, 0, gMessage.GetMessage(2255));
//	//	return;
//	//}
//	//int inv[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 237, 238, 239, 240, 241, 242, -1 };
//
//	//==CheckSlot 
//	for (int i = 0; i < 12; i++)
//	//for (int n = 0; inv[n] != -1; n++)
//	{
//		CItem* pItem = &lpObj->Inventory[i];
//
//		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
//		{
//			int SlotEffect = this->CheckSlotItemEffect(&lpObj->Inventory[i], GetTypeSlot(i));
//			//LogAdd(LOG_RED, "Check Slot %d SlotEffect %d Type %d", i, SlotEffect, GetTypeSlot(i));
//			if (SlotEffect != -1)
//			{
//				lpObj->XT_SlotItemBonus[GetTypeSlot(i)] = SlotEffect;
//				lpObj->XT_SlotItemLevel[GetTypeSlot(i)] = pItem->m_Level;
//			}
//			//LogAdd(LOG_RED, "Check Slot %d lv %d", lpObj->XT_SlotItemBonus[GetTypeSlot(i)], lpObj->XT_SlotItemLevel[GetTypeSlot(i)]);
//
//		}
//		this->AddBonusSlotType(lpObj, GetTypeSlot(i));
//	}
//	//==============================
//	//===New Slot
//	for (int ib = 237; ib < 242; ib++)
//	{
//		CItem* pItem = &lpObj->Inventory[ib];
//
//		//if (lpObj->EquipInventory[ib].IsItem() != 0 && lpObj->EquipInventory[ib].m_IsValidItem != 0 && lpObj->EquipInventory[ib].m_Durability != 0)
//		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
//		{
//			int SlotEffect = this->CheckSlotItemEffect(&lpObj->Inventory[ib], GetTypeSlot(ib));
//			//LogAdd(LOG_RED, "Check Slot2 %d SlotEffect %d Type %d", ib, SlotEffect, GetTypeSlot(ib));
//			if (SlotEffect != -1)
//			{
//				lpObj->XT_SlotItemBonus[GetTypeSlot(ib)] = SlotEffect;
//				lpObj->XT_SlotItemLevel[GetTypeSlot(ib)] = pItem->m_Level;
//			}
//			//LogAdd(LOG_RED, "Check Slot3 %d lv %d", lpObj->XT_SlotItemBonus[GetTypeSlot(ib)], lpObj->XT_SlotItemLevel[GetTypeSlot(ib)]);
//		}
//		this->AddBonusSlotType(lpObj, GetTypeSlot(ib));
//	}
//	//==============================
//	//==============================
//	//==Check Set
//	int CountSlotSet = 0;
//	int IDSlotEffect = -1;
//	int MEffectSet = -1;
//	int MLevelSet = -1;
//	int MIndexSet = -1;
//	for (int n = 2; n < 7; n++)
//	{
//		CItem* pItem = &lpObj->Inventory[n];
//
//
//		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
//		{
//			int GetIndexItemSet = (pItem->m_Index % 512);
//			if (MIndexSet == -1)
//			{
//				MIndexSet = GetIndexItemSet;
//			}
//			else
//			{
//				if (MIndexSet != GetIndexItemSet) continue;
//			}
//			IDSlotEffect = this->CheckSetItemEffect(pItem);
//			if (IDSlotEffect != -1)
//			{
//				if (MLevelSet == -1 || MLevelSet > pItem->m_Level)
//				{
//					MEffectSet = IDSlotEffect;
//					MLevelSet = pItem->m_Level;
//				}
//				CountSlotSet++;
//			}
//		}
//	}
//	if (((lpObj->Class == 3 || lpObj->Class == 6) && CountSlotSet >= 4) || CountSlotSet >= 5)
//	{
//		lpObj->XT_SetItemLevel = MLevelSet;
//		lpObj->XT_SetItemBonus = MEffectSet;
//	}
//	else
//	{
//		lpObj->XT_SetItemBonus = -1;
//		lpObj->XT_SetItemLevel = 0;
//	}
//	//==========================
//	//LogAdd(LOG_RED, "De bug CalcItemCommonOption %d (%d) CountSlotSet %d (%d) IDSet %d", flag, lpObj->XT_SetItemBonus, CountSlotSet, lpObj->XT_SetItemLevel, IDSlotEffect);
//
//	if (lpObj->XT_SetItemBonus != -1)
//	{
//
//		ITEM_OPT_DATA* it = &this->m_SetItemData.m_ItemOptData[lpObj->XT_SetItemBonus];
//		//==Thong bao
//
//		if (this->m_SetItemData.ShowIcon)
//		{
//			PMSG_CUSTOM_SETITEMOPTION pMsg = { 0 };
//			// ---
//			pMsg.h.set(0xD3, 0x43, sizeof(pMsg));
//			pMsg.IconBuff = this->m_SetItemData.ShowIcon;
//			pMsg.BonusLevel = lpObj->XT_SetItemLevel;
//
//			for (int i = 0; i < 6; i++)
//			{
//				pMsg.TypeOp[i] = it->TypeOp[i];
//				pMsg.ValueOp[i] = it->ValueOp[i];
//			}
//
//			//pMsg.AddDamgeRate = it->AddDamgeRate;
//			//pMsg.CriticalDamageRate = it->CriticalDamageRate;
//			//pMsg.DoubleDamageRate = it->DoubleDamageRate;
//			//pMsg.TripleDamageRate = it->TripleDamageRate;
//			//pMsg.ExcellentDamageRate = it->ExcellentDamageRate;
//			//pMsg.IgnoreDefenseRate = it->IgnoreDefenseRate;
//			//pMsg.ResistDoubleDamageRate = it->ResistDoubleDamageRate;
//			//pMsg.ResistIgnoreDefenseRate = it->ResistIgnoreDefenseRate;
//			//pMsg.ResistCriticalDamageRate = it->ResistCriticalDamageRate;
//			//pMsg.ResistExcellentDamageRate = it->ResistExcellentDamageRate;
//			//pMsg.FullDamageReflectRate = it->FullDamageReflectRate;
//			//pMsg.DamageReduction = it->DamageReduction;
//			//pMsg.AddLife = it->AddLife;
//			//pMsg.Defense = it->Defense;
//			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
//		}
//		for (int n = 0; n < 6; n++)
//		{
//			if (it->TypeOp[n] == -1 || it->ValueOp[n] <= 0) continue;
//			gItemOption.CBInsertOption(lpObj, it->TypeOp[n], it->ValueOp[n]);
//		}
//		//if (it->AddDamgeRate > 0)
//		//{
//		//	lpObj->PhysiDamageMinRight += (lpObj->PhysiDamageMinRight * it->AddDamgeRate) / 100;;
//		//	lpObj->PhysiDamageMaxRight += (lpObj->PhysiDamageMaxRight * it->AddDamgeRate) / 100;;
//		//	lpObj->PhysiDamageMinLeft += (lpObj->PhysiDamageMinLeft * it->AddDamgeRate) / 100;;
//		//	lpObj->PhysiDamageMaxLeft += (lpObj->PhysiDamageMaxLeft * it->AddDamgeRate) / 100;;
//		//	lpObj->MagicDamageMin += (lpObj->MagicDamageMin * it->AddDamgeRate) / 100;;
//		//	lpObj->MagicDamageMax += (lpObj->MagicDamageMax * it->AddDamgeRate) / 100;
//		//}
//
//		//lpObj->CriticalDamageRate += it->CriticalDamageRate;
//		//lpObj->DoubleDamageRate += it->DoubleDamageRate;
//		//lpObj->TripleDamageRate += it->TripleDamageRate;
//		//lpObj->ExcellentDamageRate += it->ExcellentDamageRate;
//		//lpObj->IgnoreDefenseRate += it->IgnoreDefenseRate;
//		//lpObj->ResistDoubleDamageRate += it->ResistDoubleDamageRate;
//		//lpObj->ResistIgnoreDefenseRate += it->ResistIgnoreDefenseRate;
//		//lpObj->ResistCriticalDamageRate += it->ResistCriticalDamageRate;
//		//lpObj->ResistExcellentDamageRate += it->ResistExcellentDamageRate;
//		//lpObj->FullDamageReflectRate += it->FullDamageReflectRate;
//		//lpObj->DamageReduction[5] += it->DamageReduction;
//		//lpObj->AddLife += it->AddLife;
//		//lpObj->Defense += it->Defense;
//
//
//		//GCNewCharacterInfoSend(lpObj);
//		//GCNewCharacterCalcSend(lpObj);
//		// ADVANCE STATS
//
//	}
//	else
//	{
//		if (this->m_SetItemData.ShowIcon)
//		{
//			PMSG_CUSTOM_SETITEMOPTION pMsg = { 0 };
//			// ---
//			pMsg.h.set(0xD3, 0x43, sizeof(pMsg));
//			pMsg.BonusLevel = -1;
//			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
//		}
//	}
//}

void XTSetItemOption::CalcItemCommonOption(LPOBJ lpObj, bool flag, bool ShowMess) // OK
{
	if (!this->Enable) return;

	// clear toàn bộ khi có flag
	if (flag != 0)
	{
		for (int i = 0; i < DATA_SLOT_TYPE::MaxSlot; i++)
		{
			lpObj->XT_SlotItemBonus[i] = -1;
			lpObj->XT_SlotItemLevel[i] = 0;
		}
		return;
	}

	// ======== 0..11: trang bị cơ bản ========
	for (int i = 0; i < 12; i++)
	{
		int ts = GetTypeSlot(i);
		if (ts < 0 || ts >= DATA_SLOT_TYPE::MaxSlot) continue;

		CItem* pItem = &lpObj->Inventory[i];

		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
		{
			int SlotEffect = this->CheckSlotItemEffect(pItem, ts);

			// GIỮ LEVEL THẬT của item cho UI/Notice
			lpObj->XT_SlotItemLevel[ts] = pItem->m_Level;

			// Bonus có thể -1 nếu không match rule – OK
			lpObj->XT_SlotItemBonus[ts] = SlotEffect;
		}
		else
		{
			lpObj->XT_SlotItemBonus[ts] = -1;
			lpObj->XT_SlotItemLevel[ts] = 0;
		}

		this->AddBonusSlotType(lpObj, ts);
	}

	// ======== 237..241: slot mở rộng (pet, ring 3/4, v.v.) ========
	for (int ib = 237; ib < 242; ib++)
	{
		int ts = GetTypeSlot(ib);
		if (ts < 0 || ts >= DATA_SLOT_TYPE::MaxSlot) continue;

		CItem* pItem = &lpObj->Inventory[ib];

		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
		{
			int SlotEffect = this->CheckSlotItemEffect(pItem, ts);

			// GIỮ LEVEL THẬT
			lpObj->XT_SlotItemLevel[ts] = pItem->m_Level;

			lpObj->XT_SlotItemBonus[ts] = SlotEffect;
		}
		else
		{
			lpObj->XT_SlotItemBonus[ts] = -1;
			lpObj->XT_SlotItemLevel[ts] = 0;
		}

		this->AddBonusSlotType(lpObj, ts);
	}

	// ======== Set Item ========
	int CountSlotSet = 0;
	int IDSlotEffect = -1;
	int MEffectSet = -1;
	int MLevelSet = -1;
	int MIndexSet = -1;

	for (int n = 2; n < 7; n++) // Giáp: 2..6
	{
		CItem* pItem = &lpObj->Inventory[n];

		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
		{
			int GetIndexItemSet = (pItem->m_Index % 512);

			if (MIndexSet == -1) MIndexSet = GetIndexItemSet;
			else if (MIndexSet != GetIndexItemSet) continue;

			IDSlotEffect = this->CheckSetItemEffect(pItem);
			if (IDSlotEffect != -1)
			{
				if (MLevelSet == -1 || MLevelSet > pItem->m_Level)
				{
					MEffectSet = IDSlotEffect;
					MLevelSet = pItem->m_Level;
				}
				CountSlotSet++;
			}
		}
	}

	if (((lpObj->Class == 3 || lpObj->Class == 6) && CountSlotSet >= 4) || CountSlotSet >= 5)
	{
		lpObj->XT_SetItemLevel = MLevelSet;
		lpObj->XT_SetItemBonus = MEffectSet;
	}
	else
	{
		lpObj->XT_SetItemBonus = -1;
		lpObj->XT_SetItemLevel = 0;
	}

	// ======== Apply & Icon Set ========
	if (lpObj->XT_SetItemBonus != -1)
	{
		ITEM_OPT_DATA* it = &this->m_SetItemData.m_ItemOptData[lpObj->XT_SetItemBonus];

		if (this->m_SetItemData.ShowIcon)
		{
			PMSG_CUSTOM_SETITEMOPTION pMsg = { 0 };
			pMsg.h.set(0xD3, 0x43, sizeof(pMsg));
			pMsg.IconBuff = this->m_SetItemData.ShowIcon;
			pMsg.BonusLevel = lpObj->XT_SetItemLevel;

			for (int i = 0; i < 6; i++)
			{
				pMsg.TypeOp[i] = it->TypeOp[i];
				pMsg.ValueOp[i] = it->ValueOp[i];
			}
			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
		}

		for (int i = 0; i < 6; i++)
		{
			if (it->TypeOp[i] == -1 || it->ValueOp[i] <= 0) continue;
			gItemOption.CBInsertOption(lpObj, it->TypeOp[i], it->ValueOp[i]);
		}
	}
	else
	{
		if (this->m_SetItemData.ShowIcon)
		{
			PMSG_CUSTOM_SETITEMOPTION pMsg = { 0 };
			pMsg.h.set(0xD3, 0x43, sizeof(pMsg));
			pMsg.BonusLevel = -1; // tắt icon set
			DataSend(lpObj->Index, (LPBYTE)&pMsg, pMsg.h.size);
		}
	}
}


int XTSetItemOption::GetExlCount(int checksum)
{
	int optionscount = 0;
	int ExcOrgArr[6];

	ExcOrgArr[0] = 1;
	ExcOrgArr[1] = 2;
	ExcOrgArr[2] = 4;
	ExcOrgArr[3] = 8;
	ExcOrgArr[4] = 16;
	ExcOrgArr[5] = 32;

	if (checksum > 0)
	{
		for (int i = 0; i < 6; i++)
		{
			int and_val = checksum & ExcOrgArr[i];
			if (and_val != 0)
				optionscount += 1;
		}
	}

	return optionscount;
}

bool XTSetItemOption::CheckItemSlotEx(LPOBJ lpObj, int IndexItem, int Level, int Luck, int Option, int Exc)
{
	int CountSlot = 0;
	for (int n = 2; n < 7; n++)
	{
		CItem* pItem = &lpObj->Inventory[n];


		if (pItem->IsItem() != 0 && pItem->m_IsValidItem != 0 && pItem->m_Durability != 0)
		{
			if (pItem->m_Index == GET_ITEM(7, IndexItem) ||
				pItem->m_Index == GET_ITEM(8, IndexItem) ||
				pItem->m_Index == GET_ITEM(9, IndexItem) ||
				pItem->m_Index == GET_ITEM(10, IndexItem) ||
				pItem->m_Index == GET_ITEM(11, IndexItem)) // Check du 5 mon thi kich hoat cong dmg
			{
				if (Level != pItem->m_Level)
				{
					continue;
				}
				if (Luck != pItem->m_Option2)
				{
					continue;
				}
				if (Option != pItem->m_Option3)
				{
					continue;
				}
				if (Exc != GetExlCount(pItem->m_NewOption))
				{
					continue;
				}
				CountSlot++;
			}
		}

	}

	if (((lpObj->Class == 3 || lpObj->Class == 6) && CountSlot >= 4) || CountSlot >= 5)
	{
		return 1;
	}
	return 0;
}
//=============
#endif