#include "pch.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(RaidContainerMappingTests, PocketsContainerHasTwoSingleCells)
{
    ContainerInstance pockets = MakePocketsContainer();

    EXPECT_EQ(ItemKind::Pockets_Default, pockets.containerKind);
    EXPECT_EQ(2, pockets.grid.width);
    EXPECT_EQ(1, pockets.grid.height);
    ASSERT_EQ(2, static_cast<int>(pockets.grid.slots.size()));

    for (const auto& slot : pockets.grid.slots)
    {
        EXPECT_FALSE(slot.occupied);
        EXPECT_EQ(-1, slot.itemIndex);
    }

    EXPECT_TRUE(pockets.items.empty());
}

TEST(RaidContainerMappingTests, ChestRigContainersMatchExpectedCellCounts)
{
    {
        ContainerInstance small = MakeChestRigContainer(ItemKind::ChestRig_Small);
        EXPECT_EQ(ItemKind::ChestRig_Small, small.containerKind);
        EXPECT_EQ(2, small.grid.width);
        EXPECT_EQ(2, small.grid.height);
        EXPECT_EQ(4, small.grid.width * small.grid.height); // 2 sections * 1x2 = 4 cells
    }

    {
        ContainerInstance medium = MakeChestRigContainer(ItemKind::ChestRig_Medium);
        EXPECT_EQ(ItemKind::ChestRig_Medium, medium.containerKind);
        EXPECT_EQ(4, medium.grid.width);
        EXPECT_EQ(2, medium.grid.height);
        EXPECT_EQ(8, medium.grid.width * medium.grid.height); // 4 * 1x2 = 8 cells
    }

    {
        ContainerInstance large = MakeChestRigContainer(ItemKind::ChestRig_Large);
        EXPECT_EQ(ItemKind::ChestRig_Large, large.containerKind);
        EXPECT_EQ(7, large.grid.width);
        EXPECT_EQ(2, large.grid.height);
        EXPECT_EQ(14, large.grid.width * large.grid.height); // 3*1x2 + 2*2x2 = 14
    }
}

TEST(RaidContainerMappingTests, BackpackContainersMatchExpectedGridSizes)
{
    {
        ContainerInstance b = MakeBackpackContainer(ItemKind::Backpack_3x3);
        EXPECT_EQ(ItemKind::Backpack_3x3, b.containerKind);
        EXPECT_EQ(3, b.grid.width);
        EXPECT_EQ(3, b.grid.height);
        EXPECT_EQ(9, b.grid.width * b.grid.height);
    }

    {
        ContainerInstance b = MakeBackpackContainer(ItemKind::Backpack_5x5);
        EXPECT_EQ(ItemKind::Backpack_5x5, b.containerKind);
        EXPECT_EQ(5, b.grid.width);
        EXPECT_EQ(5, b.grid.height);
        EXPECT_EQ(25, b.grid.width * b.grid.height);
    }

    {
        ContainerInstance b = MakeBackpackContainer(ItemKind::Backpack_7x7);
        EXPECT_EQ(ItemKind::Backpack_7x7, b.containerKind);
        EXPECT_EQ(7, b.grid.width);
        EXPECT_EQ(7, b.grid.height);
        EXPECT_EQ(49, b.grid.width * b.grid.height);
    }
}

TEST(RaidContainerMappingTests, ContainerHelpersRecognizeRigAndBackpackItems)
{
    // Chest rigs
    EXPECT_TRUE(IsChestRigItem(ItemKind::ChestRig_Small));
    EXPECT_TRUE(IsChestRigItem(ItemKind::ChestRig_Medium));
    EXPECT_TRUE(IsChestRigItem(ItemKind::ChestRig_Large));

    EXPECT_FALSE(IsChestRigItem(ItemKind::Backpack_3x3));
    EXPECT_FALSE(IsChestRigItem(ItemKind::FoodRation));
    EXPECT_FALSE(IsChestRigItem(ItemKind::Sword));

    // Backpacks
    EXPECT_TRUE(IsBackpackItem(ItemKind::Backpack_3x3));
    EXPECT_TRUE(IsBackpackItem(ItemKind::Backpack_5x5));
    EXPECT_TRUE(IsBackpackItem(ItemKind::Backpack_7x7));

    EXPECT_FALSE(IsBackpackItem(ItemKind::ChestRig_Small));
    EXPECT_FALSE(IsBackpackItem(ItemKind::FoodRation));
    EXPECT_FALSE(IsBackpackItem(ItemKind::Sword));
}