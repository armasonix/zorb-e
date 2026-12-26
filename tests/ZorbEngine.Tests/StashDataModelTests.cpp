#include "pch.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Stash.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(StashDataModelTests, InitializeStashCreatesEmptyGrid)
{
    StashState stash{};
    InitializeStash(stash, 4, 3);

    EXPECT_EQ(4, stash.grid.width);
    EXPECT_EQ(3, stash.grid.height);
    ASSERT_EQ(12, static_cast<int>(stash.grid.slots.size()));

    for (const auto& slot : stash.grid.slots)
    {
        EXPECT_FALSE(slot.occupied);
        EXPECT_EQ(-1, slot.itemIndex);
    }

    EXPECT_TRUE(stash.items.empty());
}

TEST(StashDataModelTests, CanPlaceAndPlaceMarksSlotsWithItemIndex)
{
    StashState stash{};
    InitializeStash(stash, 4, 4);

    JigsawItemInstance item{};
    item.kind = ItemKind::FoodRation;
    item.shape = MakeRectShape(2, 2);

    stash.items.push_back(item);
    const int itemIndex = 0;

    EXPECT_TRUE(CanPlace(stash.grid, item, 1, 1));
    EXPECT_TRUE(Place(stash.grid, stash.items, itemIndex, 1, 1));

    // cells 1,1, 2,1, 1,2, 2,2 must be occupied by itemIndex
    for (int y = 0; y < stash.grid.height; ++y)
    {
        for (int x = 0; x < stash.grid.width; ++x)
        {
            const auto& slot =
                stash.grid.slots[static_cast<std::size_t>(y * stash.grid.width + x)];

            const bool inside =
                (x >= 1 && x <= 2 && y >= 1 && y <= 2);

            if (inside)
            {
                EXPECT_TRUE(slot.occupied);
                EXPECT_EQ(itemIndex, slot.itemIndex);
            }
            else
            {
                EXPECT_FALSE(slot.occupied);
                EXPECT_EQ(-1, slot.itemIndex);
            }
        }
    }
}

TEST(StashDataModelTests, CannotPlaceOutOfBoundsOrOverlap)
{
    StashState stash{};
    InitializeStash(stash, 4, 4);

    // First item 2x2 at 2,2
    JigsawItemInstance first{};
    first.kind = ItemKind::FoodRation;
    first.shape = MakeRectShape(2, 2);
    stash.items.push_back(first);

    EXPECT_TRUE(Place(stash.grid, stash.items, 0, 2, 2));

    // Second item 2x2
    JigsawItemInstance second{};
    second.kind = ItemKind::FoodRation;
    second.shape = MakeRectShape(2, 2);
    stash.items.push_back(second);
    const int secondIndex = 1;

    // Overlap with first -> cannot place
    EXPECT_FALSE(CanPlace(stash.grid, second, 3 - 1, 3 - 1)); // (2,2)
    EXPECT_FALSE(Place(stash.grid, stash.items, secondIndex, 2, 2));

    // Out of bounds -> cannot place
    EXPECT_FALSE(CanPlace(stash.grid, second, 3, 3));
    EXPECT_FALSE(Place(stash.grid, stash.items, secondIndex, 3, 3));
}

TEST(StashDataModelTests, RemoveClearsSlotsForItem)
{
    StashState stash{};
    InitializeStash(stash, 4, 4);

    JigsawItemInstance item{};
    item.kind = ItemKind::FoodRation;
    item.shape = MakeRectShape(2, 2);

    stash.items.push_back(item);

    ASSERT_TRUE(Place(stash.grid, stash.items, 0, 1, 1));

    Remove(stash.grid, stash.items, 0);

    for (const auto& slot : stash.grid.slots)
    {
        EXPECT_FALSE(slot.occupied);
        EXPECT_EQ(-1, slot.itemIndex);
    }
}

TEST(StashDataModelTests, FindFreeSpotFindsFirstValidPosition)
{
    StashState stash{};
    InitializeStash(stash, 3, 2); // 3x2 grid

    JigsawItemInstance item{};
    item.kind = ItemKind::FoodRation;
    item.shape = MakeRectShape(2, 1); // 2x1 footprint

    int x = -1;
    int y = -1;

    // First free spot on empty grid -> 0,0
    ASSERT_TRUE(FindFreeSpot(stash.grid, item, x, y));
    EXPECT_EQ(0, x);
    EXPECT_EQ(0, y);

    // Place at 0,0
    stash.items.push_back(item);
    ASSERT_TRUE(Place(stash.grid, stash.items, 0, 0, 0));

    // Next free spot should be 0,1 bottom row
    x = y = -1;
    ASSERT_TRUE(FindFreeSpot(stash.grid, item, x, y));
    EXPECT_EQ(0, x);
    EXPECT_EQ(1, y);
}