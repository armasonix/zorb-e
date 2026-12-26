#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Components.h"

using namespace Zorb::Gameplay;

TEST(ExtractionLoopMetaHardeningTests, MakeRaidOutcomeRespectsKilledPriorityOverExtraction)
{
    // player died AND reached extraction tile -> Killed has priority
    RaidOutcome o1 = MakeRaidOutcomeFromExitFlags(true, true);
    EXPECT_EQ(RaidOutcomeType::Killed, o1.type);

    // reached extraction tile, alive -> Extracted
    RaidOutcome o2 = MakeRaidOutcomeFromExitFlags(true, false);
    EXPECT_EQ(RaidOutcomeType::Extracted, o2.type);

    // did not reach extraction, alive -> Aborted
    RaidOutcome o3 = MakeRaidOutcomeFromExitFlags(false, false);
    EXPECT_EQ(RaidOutcomeType::Aborted, o3.type);
}

TEST(ExtractionLoopMetaHardeningTests, ApplyRaidOutcomeNoneDoesNotChangeMeta)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 4);

    meta.metaRunIndex = 10;
    meta.totalItemsExtracted = 5;
    meta.totalItemsLost = 2;
    meta.lastOutcome = RaidOutcomeType::Extracted;

    StashTransferResult transfer{};
    transfer.itemsTransferred = 3;
    transfer.itemsLost = 1;

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::None;

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(10u, meta.metaRunIndex);
    EXPECT_EQ(5u, meta.totalItemsExtracted);
    EXPECT_EQ(2u, meta.totalItemsLost);
    EXPECT_EQ(RaidOutcomeType::Extracted, meta.lastOutcome);
}

TEST(ExtractionLoopMetaHardeningTests, ApplyRaidOutcomeAccumulatesOverMultipleRuns)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 4);

    StashTransferResult t1{};
    t1.itemsTransferred = 2;
    t1.itemsLost = 1;
    RaidOutcome o1{};
    o1.type = RaidOutcomeType::Extracted;

    StashTransferResult t2{};
    t2.itemsTransferred = 0; // nothing extracted second time
    t2.itemsLost = 3;
    RaidOutcome o2{};
    o2.type = RaidOutcomeType::Killed;

    ApplyRaidOutcomeToMeta(meta, o1, t1);
    ApplyRaidOutcomeToMeta(meta, o2, t2);

    EXPECT_EQ(2u, meta.metaRunIndex);        // two non-None outcomes
    EXPECT_EQ(2u, meta.totalItemsExtracted); // only from first run
    EXPECT_EQ(4u, meta.totalItemsLost);      // 1 + 3
    EXPECT_EQ(RaidOutcomeType::Killed, meta.lastOutcome);
}

TEST(ExtractionLoopMetaHardeningTests, BuildStashTransferFromInventoryEmptyInputProducesZeroTransfer)
{
    StashTransferResult transfer{};

    std::vector<ItemKind> emptyInventory;
    BuildStashTransferFromInventory(emptyInventory, transfer);

    EXPECT_TRUE(transfer.extractedItems.empty());
    EXPECT_EQ(0, transfer.itemsTransferred);
    EXPECT_EQ(0, transfer.itemsLost);
}

TEST(ExtractionLoopMetaHardeningTests, BuildStashTransferFromInventoryCreatesInstancesForValidItems)
{
    StashTransferResult transfer{};

    std::vector<ItemKind> items;
    items.push_back(ItemKind::Sword);
    items.push_back(ItemKind::HealthPotion);
    items.push_back(ItemKind::FoodRation);

    BuildStashTransferFromInventory(items, transfer);

    ASSERT_EQ(3u, transfer.extractedItems.size());
    EXPECT_EQ(3, transfer.itemsTransferred);
    EXPECT_EQ(0, transfer.itemsLost);

    for (const auto& inst : transfer.extractedItems)
    {
        EXPECT_NE(ItemKind::None, inst.kind);
        EXPECT_TRUE(inst.shape.IsValid());
        EXPECT_FALSE(inst.shape.IsEmpty());
    }
}
