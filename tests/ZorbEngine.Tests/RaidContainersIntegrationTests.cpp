#include "pch.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(RaidContainersIntegrationTests, EquippingChestRigCreatesContainerAndUnequipClearsIt)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // initially there is no chest rig container invalid grid
    EXPECT_FALSE(loadout.chestRig.grid.IsValid());
    EXPECT_TRUE(loadout.chestRig.items.empty());

    // Equip small chest rig
    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::ChestRig,
        ItemKind::ChestRig_Small));

    EXPECT_TRUE(loadout.chestRig.grid.IsValid());
    EXPECT_EQ(2, loadout.chestRig.grid.width);
    EXPECT_EQ(2, loadout.chestRig.grid.height);
    EXPECT_TRUE(loadout.chestRig.items.empty());

    // unequip -> container is cleared
    UnequipSlot(loadout, EquipmentSlotType::ChestRig);

    EXPECT_FALSE(loadout.chestRig.grid.IsValid());
    EXPECT_TRUE(loadout.chestRig.items.empty());
}

TEST(RaidContainersIntegrationTests, EquippingBackpackCreatesContainerAndUnequipClearsIt)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    EXPECT_FALSE(loadout.backpack.grid.IsValid());
    EXPECT_TRUE(loadout.backpack.items.empty());

    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::Backpack,
        ItemKind::Backpack_3x3));

    EXPECT_TRUE(loadout.backpack.grid.IsValid());
    EXPECT_EQ(3, loadout.backpack.grid.width);
    EXPECT_EQ(3, loadout.backpack.grid.height);
    EXPECT_TRUE(loadout.backpack.items.empty());

    UnequipSlot(loadout, EquipmentSlotType::Backpack);

    EXPECT_FALSE(loadout.backpack.grid.IsValid());
    EXPECT_TRUE(loadout.backpack.items.empty());
}

TEST(RaidContainersIntegrationTests, CannotEquipNewChestRigWhenContainerHasItems)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::ChestRig,
        ItemKind::ChestRig_Small));

    // put one item into chest rig container
    JigsawItemInstance item{};
    item.kind = ItemKind::FoodRation;
    item.shape = MakeRectShape(1, 1);

    loadout.chestRig.items.push_back(item);
    ASSERT_TRUE(Place(loadout.chestRig.grid, loadout.chestRig.items,
        0, 0, 0));

    // trying to equip a different chest rig while container is non-empty
    EXPECT_FALSE(TryEquipItem(loadout,
        EquipmentSlotType::ChestRig,
        ItemKind::ChestRig_Medium));

    const EquipmentSlot* slot =
        FindSlot(loadout, EquipmentSlotType::ChestRig);
    ASSERT_NE(nullptr, slot);
    EXPECT_TRUE(slot->occupied);
    EXPECT_EQ(ItemKind::ChestRig_Small, slot->itemKind);
}

TEST(RaidContainersIntegrationTests, CannotEquipNewBackpackWhenContainerHasItems)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::Backpack,
        ItemKind::Backpack_3x3));

    // put one item into backpack container
    JigsawItemInstance item{};
    item.kind = ItemKind::FoodRation;
    item.shape = MakeRectShape(1, 1);

    loadout.backpack.items.push_back(item);
    ASSERT_TRUE(Place(loadout.backpack.grid, loadout.backpack.items,
        0, 0, 0));

    EXPECT_FALSE(TryEquipItem(loadout,
        EquipmentSlotType::Backpack,
        ItemKind::Backpack_5x5));

    const EquipmentSlot* slot =
        FindSlot(loadout, EquipmentSlotType::Backpack);
    ASSERT_NE(nullptr, slot);
    EXPECT_TRUE(slot->occupied);
    EXPECT_EQ(ItemKind::Backpack_3x3, slot->itemKind);
}

TEST(RaidContainersIntegrationTests, LootGoesToPocketsWhenNoRigOrBackpack)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    // no rig/backpack equipped

    // pockets 2 cells for 1x1 items -> two pickups succeed
    EXPECT_TRUE(TryStoreLootItem(loadout, ItemKind::FoodRation));
    EXPECT_TRUE(TryStoreLootItem(loadout, ItemKind::HealthPotion));

    EXPECT_EQ(2u, loadout.pockets.items.size());
    // third 1x1 item should not fit
    EXPECT_FALSE(TryStoreLootItem(loadout, ItemKind::FoodRation));
}

TEST(RaidContainersIntegrationTests, NonOneByOneItemsDoNotFitIntoPockets)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    // waterBottle is 1x2 according to GetShapeForItemKind
    EXPECT_FALSE(TryStoreLootItem(loadout, ItemKind::WaterBottle));
}

TEST(RaidContainersIntegrationTests, LootPrefersBackpackThenRigThenPockets)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    // equip backpack and chest rig
    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::Backpack,
        ItemKind::Backpack_3x3));
    ASSERT_TRUE(TryEquipItem(loadout,
        EquipmentSlotType::ChestRig,
        ItemKind::ChestRig_Small));

    // store a couple of 1x1 items
    EXPECT_TRUE(TryStoreLootItem(loadout, ItemKind::FoodRation));
    EXPECT_TRUE(TryStoreLootItem(loadout, ItemKind::HealthPotion));

    // they should go into backpack first
    EXPECT_EQ(2u, loadout.backpack.items.size());
    EXPECT_EQ(0u, loadout.chestRig.items.size());
    EXPECT_EQ(0u, loadout.pockets.items.size());
}