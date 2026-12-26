#include "pch.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(RaidLoadoutActiveWeaponSlotTests, DefaultActiveWeaponSlotIsMelee)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    EXPECT_EQ(EquipmentSlotType::MeleeWeapon, loadout.activeWeaponSlot);
}

TEST(RaidLoadoutActiveWeaponSlotTests, SelectingEmptyWeaponSlotDoesNothing)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // Equip only melee
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword));
    loadout.activeWeaponSlot = EquipmentSlotType::MeleeWeapon;

    // Primary is empty -> must be ignored
    EXPECT_FALSE(TrySelectActiveWeaponSlot(loadout, EquipmentSlotType::PrimaryWeapon));
    EXPECT_EQ(EquipmentSlotType::MeleeWeapon, loadout.activeWeaponSlot);
}

TEST(RaidLoadoutActiveWeaponSlotTests, SelectingOccupiedWeaponSlotChangesActiveSlot)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon, ItemKind::Sword));

    loadout.activeWeaponSlot = EquipmentSlotType::MeleeWeapon;

    EXPECT_TRUE(TrySelectActiveWeaponSlot(loadout, EquipmentSlotType::PrimaryWeapon));
    EXPECT_EQ(EquipmentSlotType::PrimaryWeapon, loadout.activeWeaponSlot);
}

TEST(RaidLoadoutActiveWeaponSlotTests, NormalizeActiveWeaponSlotFallsBackWhenActiveBecomesEmpty)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon, ItemKind::Sword));

    loadout.activeWeaponSlot = EquipmentSlotType::PrimaryWeapon;

    // Remove primary -> active must fall back to a valid occupied weapon slot
    UnequipSlot(loadout, EquipmentSlotType::PrimaryWeapon);
    NormalizeActiveWeaponSlot(loadout);

    EXPECT_EQ(EquipmentSlotType::MeleeWeapon, loadout.activeWeaponSlot);
}