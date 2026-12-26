#include "pch.h"
#include "gtest/gtest.h"
#include "gameplay/ExtractionLoop.h"
#include "gameplay/JigsawInventory.h"

using namespace Zorb::Gameplay;

namespace
{
    // Simple helper: create an empty stash with given size
    StashState MakeEmptyStash(int width, int height)
    {
        StashState stash{};
        stash.grid.width = width;
        stash.grid.height = height;
        stash.grid.slots.clear();
        stash.grid.slots.resize(static_cast<size_t>(width * height));
        return stash;
    }

    // Simple 1x1 item instance
    JigsawItemInstance Make1x1Item()
    {
        JigsawItemInstance item{};
        item.shape.width = 1;
        item.shape.height = 1;
        item.shape.cells.assign(1, true); // single occupied cell
        return item;
    }
}

// extraction: place loot in the stash until it's full, drop the excess
TEST(ExtractionLootTransferTests, Extraction_AddsItemsToStashUpToCapacity)
{
    ExtractionMetaState meta{};
    meta.stash = MakeEmptyStash(2, 1); // 2 cells -> maximum 2 items 1x1

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::Extracted;

    StashTransferResult transfer{};
    transfer.extractedItems.push_back(Make1x1Item());
    transfer.extractedItems.push_back(Make1x1Item());
    transfer.extractedItems.push_back(Make1x1Item()); // third one wont fit

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(1u, meta.metaRunIndex);
    EXPECT_EQ(RaidOutcomeType::Extracted, meta.lastOutcome);

    // there should only be 2 items in the stash
    ASSERT_EQ(2u, meta.stash.items.size());

    int occupiedCount = 0;
    for (const auto& slot : meta.stash.grid.slots)
    {
        if (slot.occupied)
            ++occupiedCount;
    }
    EXPECT_EQ(2, occupiedCount);

    EXPECT_EQ(0u, meta.totalItemsExtracted);
    EXPECT_EQ(0u, meta.totalItemsLost);
}

// death: Stash should remain as is, despite potential loot.
TEST(ExtractionLootTransferTests, Death_DoesNotChangeStash)
{
    ExtractionMetaState meta{};
    meta.stash = MakeEmptyStash(2, 1);

    // pre-fill the stash with one item at (0,0) so that there is something to break
    JigsawItemInstance existing = Make1x1Item();
    meta.stash.items.push_back(existing);
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, 0, 0));

    StashState initialStash = meta.stash;

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::Killed;

    StashTransferResult transfer{};
    transfer.extractedItems.push_back(Make1x1Item());
    transfer.extractedItems.push_back(Make1x1Item());

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(1u, meta.metaRunIndex);
    EXPECT_EQ(RaidOutcomeType::Killed, meta.lastOutcome);

    // counters from issue #115 remain zero with our 0 in transfer
    EXPECT_EQ(0u, meta.totalItemsExtracted);
    EXPECT_EQ(0u, meta.totalItemsLost);

    // stash hasnt changed
    ASSERT_EQ(initialStash.items.size(), meta.stash.items.size());
    ASSERT_EQ(initialStash.grid.slots.size(), meta.stash.grid.slots.size());

    for (size_t i = 0; i < initialStash.grid.slots.size(); ++i)
    {
        EXPECT_EQ(initialStash.grid.slots[i].occupied,
            meta.stash.grid.slots[i].occupied);
        EXPECT_EQ(initialStash.grid.slots[i].itemIndex,
            meta.stash.grid.slots[i].itemIndex);
    }
}

// aborted: At the loot level, we behave as if we were dead - stash does not change.
TEST(ExtractionLootTransferTests, Aborted_DoesNotChangeStash)
{
    ExtractionMetaState meta{};
    meta.stash = MakeEmptyStash(2, 1);

    StashState initialStash = meta.stash;

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::Aborted;

    StashTransferResult transfer{};
    transfer.extractedItems.push_back(Make1x1Item());

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(1u, meta.metaRunIndex);
    EXPECT_EQ(RaidOutcomeType::Aborted, meta.lastOutcome);

    EXPECT_EQ(0u, meta.totalItemsExtracted);
    EXPECT_EQ(0u, meta.totalItemsLost);

    ASSERT_EQ(initialStash.items.size(), meta.stash.items.size());
    ASSERT_EQ(initialStash.grid.slots.size(), meta.stash.grid.slots.size());
    for (size_t i = 0; i < initialStash.grid.slots.size(); ++i)
    {
        EXPECT_EQ(initialStash.grid.slots[i].occupied,
            meta.stash.grid.slots[i].occupied);
        EXPECT_EQ(initialStash.grid.slots[i].itemIndex,
            meta.stash.grid.slots[i].itemIndex);
    }
}