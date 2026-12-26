#include "pch.h"
#include "Gameplay/ExtractionLoop.h"
#include "core/RunMetadata.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;
using Zorb::Core::RunMetadata;

TEST(ExtractionMetaStateTests, DefaultsAreInitialized)
{
    ExtractionMetaState meta{};

    EXPECT_EQ(0u, meta.metaRunIndex);
    EXPECT_EQ(0u, meta.totalItemsExtracted);
    EXPECT_EQ(0u, meta.totalItemsLost);
    EXPECT_EQ(RaidOutcomeType::None, meta.lastOutcome);
}

TEST(ExtractionMetaStateTests, ApplyRaidOutcomeIncrementsMetaRunIndexAndAccumulatesItems)
{
    ExtractionMetaState meta{};

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::Extracted;

    StashTransferResult transfer{};
    transfer.itemsTransferred = 3;
    transfer.itemsLost = 1;

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(1u, meta.metaRunIndex);
    EXPECT_EQ(RaidOutcomeType::Extracted, meta.lastOutcome);
    EXPECT_EQ(3u, meta.totalItemsExtracted);
    EXPECT_EQ(1u, meta.totalItemsLost);

    RaidOutcome outcome2{};
    outcome2.type = RaidOutcomeType::Killed;

    StashTransferResult transfer2{};
    transfer2.itemsTransferred = 0;
    transfer2.itemsLost = 2;

    ApplyRaidOutcomeToMeta(meta, outcome2, transfer2);

    EXPECT_EQ(2u, meta.metaRunIndex);
    EXPECT_EQ(RaidOutcomeType::Killed, meta.lastOutcome);
    EXPECT_EQ(3u, meta.totalItemsExtracted);
    EXPECT_EQ(3u, meta.totalItemsLost);
}

TEST(ExtractionMetaStateTests, NoneOutcomeDoesNotChangeMetaState)
{
    ExtractionMetaState meta{};
    meta.metaRunIndex = 5;
    meta.totalItemsExtracted = 10;
    meta.totalItemsLost = 2;
    meta.lastOutcome = RaidOutcomeType::Extracted;

    RaidOutcome none{};
    none.type = RaidOutcomeType::None;

    StashTransferResult transfer{};
    transfer.itemsTransferred = 5;
    transfer.itemsLost = 5;

    ApplyRaidOutcomeToMeta(meta, none, transfer);

    EXPECT_EQ(5u, meta.metaRunIndex);
    EXPECT_EQ(10u, meta.totalItemsExtracted);
    EXPECT_EQ(2u, meta.totalItemsLost);
    EXPECT_EQ(RaidOutcomeType::Extracted, meta.lastOutcome);
}

TEST(ExtractionMetaStateTests, RunHubSessionProducesDefaultConfig)
{
    ExtractionMetaState meta{};
    RaidConfig cfg{};
    cfg.missionId = 42; // pre set to non-zero to ensure is overwritten

    const bool startRaid = RunHubSession(meta, cfg);

    EXPECT_TRUE(startRaid);
    EXPECT_EQ(0, cfg.missionId); // default mission id
}

TEST(ExtractionMetaStateTests, RunRaidSessionProducesPlaceholderOutcomeAndClearsTransfer)
{
    ExtractionMetaState meta{};
    RaidConfig cfg{};
    RunMetadata runMeta(0u, 1234u);

    StashTransferResult transfer{};
    transfer.itemsTransferred = 10;
    transfer.itemsLost = 5;

    RaidOutcome outcome = RunRaidSession(meta, cfg, runMeta, transfer);

    EXPECT_EQ(RaidOutcomeType::Aborted, outcome.type);
    EXPECT_EQ(0, transfer.itemsTransferred);
    EXPECT_EQ(0, transfer.itemsLost);
}