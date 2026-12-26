#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/Components.h"

using namespace Zorb::Gameplay;

TEST(ExtractionInventoryTransferTests, EmptyInventoryProducesEmptyTransfer)
{
    std::vector<ItemKind> inventoryItems;
    StashTransferResult transfer{};

    BuildStashTransferFromInventory(inventoryItems, transfer);

    EXPECT_TRUE(transfer.extractedItems.empty());
    EXPECT_EQ(0, transfer.itemsTransferred);
    EXPECT_EQ(0, transfer.itemsLost);
}

TEST(ExtractionInventoryTransferTests, NonEmptyInventoryProducesInstancesWithValidShapes)
{
    // mix of known item kinds with different shapes
    std::vector<ItemKind> inventoryItems = {
        ItemKind::FoodRation,    // 1x1
        ItemKind::WaterBottle,   // 1x2
        ItemKind::Sword          // 1x3
    };

    StashTransferResult transfer{};
    BuildStashTransferFromInventory(inventoryItems, transfer);

    ASSERT_EQ(3u, transfer.extractedItems.size());
    EXPECT_EQ(3, transfer.itemsTransferred);
    EXPECT_EQ(0, transfer.itemsLost);

    // check shapes were assigned correctly with GetShapeForItemKind
    const JigsawItemInstance& food = transfer.extractedItems[0];
    EXPECT_EQ(ItemKind::FoodRation, food.kind);
    EXPECT_TRUE(food.shape.IsValid());
    EXPECT_EQ(1, food.shape.width);
    EXPECT_EQ(1, food.shape.height);

    const JigsawItemInstance& water = transfer.extractedItems[1];
    EXPECT_EQ(ItemKind::WaterBottle, water.kind);
    EXPECT_TRUE(water.shape.IsValid());
    EXPECT_EQ(1, water.shape.width);
    EXPECT_EQ(2, water.shape.height);

    const JigsawItemInstance& sword = transfer.extractedItems[2];
    EXPECT_EQ(ItemKind::Sword, sword.kind);
    EXPECT_TRUE(sword.shape.IsValid());
    EXPECT_EQ(1, sword.shape.width);
    EXPECT_EQ(3, sword.shape.height);
}