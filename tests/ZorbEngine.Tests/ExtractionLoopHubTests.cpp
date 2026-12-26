#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/HubRest.h"
#include "Gameplay/Missions.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/Components.h"

using namespace Zorb::Gameplay;
using Zorb::Core::RunMetadata;

// hub menu and pre-raid dice gate

TEST(ExtractionLoopHubTests, PreRaidDiceGateProducesDeterministicScenario)
{
    RaidConfig raidCfg{};
    RunMetadata meta(0u, 12345u);
    PerkDatabase perkDb;
    OwnedPerks perks;
    bool ok = RunPreRaidDiceGate(raidCfg, meta, perkDb, perks);
    EXPECT_TRUE(ok);
    EXPECT_GE(raidCfg.scenario.effectiveTotal, 2);
    EXPECT_LE(raidCfg.scenario.effectiveTotal, 40);
    EXPECT_EQ(raidCfg.scenario.raidRoll.rawTotal,
        raidCfg.scenario.raidRoll.d1 + raidCfg.scenario.raidRoll.d2);
}

// meta outcome transfer

TEST(ExtractionLoopHubTests, ApplyRaidOutcomeAddsLootOnExtraction)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 10, 10);

    StashTransferResult transfer{};

    JigsawItemInstance item;
    item.kind = ItemKind::Sword;
    item.shape = GetShapeForItemKind(item.kind);

    transfer.extractedItems.push_back(item);
    transfer.itemsTransferred = 1;   // !!! IMPORTANT: This ApplyRaidOutcomeToMeta takes into account
    transfer.itemsLost = 0;

    RaidOutcome outcome{};
    outcome.type = RaidOutcomeType::Extracted;

    ApplyRaidOutcomeToMeta(meta, outcome, transfer);

    EXPECT_EQ(meta.metaRunIndex, 1u);
    EXPECT_EQ(meta.lastOutcome, RaidOutcomeType::Extracted);
    EXPECT_EQ(meta.totalItemsExtracted, 1u);
    EXPECT_EQ(meta.totalItemsLost, 0u);

    // during normal operation, item actually ends up in the stash
    EXPECT_EQ(meta.stash.items.size(), 1u);
}

TEST(ExtractionLoopHubTests, ApplyHubRestRestoresHpAndClearsStatuses)
{
    Health h{ 50, 100 };

    StatusEffects s;

    StatusEffect eff;
    eff.kind = StatusEffectKind::Bleeding;
    eff.timeLeftSeconds = 30.0f;
    eff.intensity = 1.0f;
    s.active.push_back(eff);

    ApplyHubRest(h, s, 10.0f); // 10 h rest

    EXPECT_GT(h.current, 50);
    EXPECT_LE(h.current, 100);
    EXPECT_TRUE(s.active.empty());
}