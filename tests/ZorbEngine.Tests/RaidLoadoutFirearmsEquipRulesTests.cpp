#include "pch.h"
#include <gtest/gtest.h>
#include "Gameplay/RaidLoadout.h"

using namespace Zorb::Gameplay;

TEST(RaidLoadout_FirearmsEquipRulesTests, CanEquip_AK47_Primary_And_Colt1911_Secondary)
{
    EXPECT_TRUE(CanEquipItemInSlot(EquipmentSlotType::PrimaryWeapon, ItemKind::AK47));
    EXPECT_FALSE(CanEquipItemInSlot(EquipmentSlotType::PrimaryWeapon, ItemKind::Colt1911));

    EXPECT_TRUE(CanEquipItemInSlot(EquipmentSlotType::SecondaryWeapon, ItemKind::Colt1911));
    EXPECT_FALSE(CanEquipItemInSlot(EquipmentSlotType::SecondaryWeapon, ItemKind::AK47));

    // sanity melee is still melee
    EXPECT_TRUE(CanEquipItemInSlot(EquipmentSlotType::MeleeWeapon, ItemKind::Sword));
    EXPECT_TRUE(CanEquipItemInSlot(EquipmentSlotType::MeleeWeapon, ItemKind::Axe));
    EXPECT_FALSE(CanEquipItemInSlot(EquipmentSlotType::MeleeWeapon, ItemKind::AK47));
    EXPECT_FALSE(CanEquipItemInSlot(EquipmentSlotType::MeleeWeapon, ItemKind::Colt1911));
}