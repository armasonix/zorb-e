#include "pch.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

namespace
{
    bool HasSlot(const RaidLoadout& loadout, EquipmentSlotType type)
    {
        for (const auto& s : loadout.slots)
        {
            if (s.type == type)
                return true;
        }
        return false;
    }

    const EquipmentSlot* GetSlot(const RaidLoadout& loadout, EquipmentSlotType type)
    {
        for (const auto& s : loadout.slots)
        {
            if (s.type == type)
                return &s;
        }
        return nullptr;
    }
}

TEST(RaidLoadoutLayoutTests, DefaultLoadoutHasAllExpectedSlotsEmpty)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // 11 named slots: head, chest, chest-rig, hands, legs, feet,
    // primary, secondary, melee, pockets, backpack
    EXPECT_EQ(11u, loadout.slots.size());

    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Head));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Chest));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::ChestRig));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Hands));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Legs));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Feet));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::PrimaryWeapon));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::SecondaryWeapon));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::MeleeWeapon));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Pockets));
    EXPECT_TRUE(HasSlot(loadout, EquipmentSlotType::Backpack));

    for (const auto& slot : loadout.slots)
    {
        EXPECT_FALSE(slot.occupied);
    }
}

TEST(RaidLoadoutLayoutTests, CanEquipSwordIntoWeaponSlotsButNotHead)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // primary weapon
    EXPECT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::PrimaryWeapon,
        ItemKind::Sword));

    const EquipmentSlot* primary =
        GetSlot(loadout, EquipmentSlotType::PrimaryWeapon);
    ASSERT_NE(nullptr, primary);
    EXPECT_TRUE(primary->occupied);
    EXPECT_EQ(ItemKind::Sword, primary->itemKind);

    // secondary weapon also allowed
    EXPECT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::SecondaryWeapon,
        ItemKind::Sword));

    const EquipmentSlot* secondary =
        GetSlot(loadout, EquipmentSlotType::SecondaryWeapon);
    ASSERT_NE(nullptr, secondary);
    EXPECT_TRUE(secondary->occupied);
    EXPECT_EQ(ItemKind::Sword, secondary->itemKind);

    // head slot should reject a sword
    EXPECT_FALSE(TryEquipItem(loadout,
        EquipmentSlotType::Head,
        ItemKind::Sword));

    const EquipmentSlot* head =
        GetSlot(loadout, EquipmentSlotType::Head);
    ASSERT_NE(nullptr, head);
    EXPECT_FALSE(head->occupied);
}

TEST(RaidLoadoutLayoutTests, BackpackAndChestRigSlotsRejectNonContainerItems)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // with current helpers IsBackpackItem/IsChestRigItem (all false),
    // non-container items must be rejected
    EXPECT_FALSE(TryEquipItem(loadout,
        EquipmentSlotType::Backpack,
        ItemKind::Sword));

    EXPECT_FALSE(TryEquipItem(loadout,
        EquipmentSlotType::ChestRig,
        ItemKind::FoodRation));

    const EquipmentSlot* backpack =
        GetSlot(loadout, EquipmentSlotType::Backpack);
    const EquipmentSlot* chestRig =
        GetSlot(loadout, EquipmentSlotType::ChestRig);

    ASSERT_NE(nullptr, backpack);
    ASSERT_NE(nullptr, chestRig);
    EXPECT_FALSE(backpack->occupied);
    EXPECT_FALSE(chestRig->occupied);
}

TEST(RaidLoadoutLayoutTests, UnequipClearsSlot)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::PrimaryWeapon,
        ItemKind::Sword));

    UnequipSlot(loadout, EquipmentSlotType::PrimaryWeapon);

    const EquipmentSlot* primary =
        GetSlot(loadout, EquipmentSlotType::PrimaryWeapon);
    ASSERT_NE(nullptr, primary);
    EXPECT_FALSE(primary->occupied);
}

TEST(RaidLoadoutLayoutTests, GetEquippedItemKindReturnsCorrectFlag)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ItemKind kindOut{};
    // no item yet
    EXPECT_FALSE(GetEquippedItemKind(loadout,
        EquipmentSlotType::PrimaryWeapon,
        kindOut));

    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::PrimaryWeapon,
        ItemKind::Sword));

    EXPECT_TRUE(GetEquippedItemKind(loadout,
        EquipmentSlotType::PrimaryWeapon,
        kindOut));
    EXPECT_EQ(ItemKind::Sword, kindOut);
}

TEST(RaidLoadoutLayoutTests, ReloadSpendsOneBackpackAmmoPack)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));
    ASSERT_TRUE(TryStoreLootItem(loadout, ItemKind::Ammo_9mm));
    ASSERT_TRUE(TryStoreLootItem(loadout, ItemKind::FoodRation));

    AmmoContainer magazine{};
    ASSERT_TRUE(TryReloadFromBackpack(loadout, magazine));
    EXPECT_EQ(AmmoKind::NineMm_Ball, magazine.ammoKind);
    EXPECT_EQ(10, magazine.count);
    ASSERT_EQ(1u, loadout.backpack.items.size());
    EXPECT_EQ(ItemKind::FoodRation, loadout.backpack.items[0].kind);

    EXPECT_FALSE(TryReloadFromBackpack(loadout, magazine));
    EXPECT_EQ(10, magazine.count);

    RaidLoadout pocketsOnly = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryStoreLootItem(pocketsOnly, ItemKind::Ammo_9mm));
    AmmoContainer untouched{ AmmoKind::NineMm_Ball, 3 };
    EXPECT_FALSE(TryReloadFromBackpack(pocketsOnly, untouched));
    EXPECT_EQ(3, untouched.count);
}

TEST(RaidLoadoutLayoutTests, ArmorLosesDurabilityAndVanishesAtZero)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Head, ItemKind::ArmorHelmet));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Chest, ItemKind::ArmorVest));

    const EquipmentSlot* head = GetSlot(loadout, EquipmentSlotType::Head);
    ASSERT_NE(nullptr, head);
    EXPECT_EQ(8, head->durability);

    EXPECT_EQ(3, AbsorbArmorHit(loadout, 5));
    head = GetSlot(loadout, EquipmentSlotType::Head);
    ASSERT_NE(nullptr, head);
    EXPECT_EQ(7, head->durability);

    for (int i = 0; i < 7; ++i)
        AbsorbArmorHit(loadout, 4);

    head = GetSlot(loadout, EquipmentSlotType::Head);
    ASSERT_NE(nullptr, head);
    EXPECT_FALSE(head->occupied);
    EXPECT_EQ(4, AbsorbArmorHit(loadout, 4));
}