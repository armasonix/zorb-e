#include "pch.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/PerkTree.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "core/RunMetadata.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(PreRaidDiceGateTests, FillsScenarioStateConsistently)
{
    RaidConfig cfg{};

    Zorb::Core::RunMetadata runMetadata(0u, 1234u);
    PerkDatabase            perkDb;
    OwnedPerks              ownedPerks{}; // no perks now

    const bool ok = RunPreRaidDiceGate(cfg, runMetadata, perkDb, ownedPerks);

    ASSERT_TRUE(ok);
    EXPECT_EQ(1u, runMetadata.currentDepth);

    const auto& scenario = cfg.scenario;

    // raid roll must be self-consistent
    EXPECT_EQ(scenario.raidRoll.rawTotal,
        scenario.raidRoll.d1 + scenario.raidRoll.d2);

    // effective total is clamped to [2..40]
    EXPECT_GE(scenario.effectiveTotal, 2);
    EXPECT_LE(scenario.effectiveTotal, 40);

    // modifier breakdown matches direct ComputeRaidDiceModifierBreakdown
    RaidDiceModifierBreakdown expectedMods =
        ComputeRaidDiceModifierBreakdown(&ownedPerks, nullptr, perkDb);

    EXPECT_EQ(expectedMods.fromCharacterPerks,
        scenario.diceMods.fromCharacterPerks);
    EXPECT_EQ(expectedMods.fromItemPerks,
        scenario.diceMods.fromItemPerks);
    EXPECT_EQ(expectedMods.Total(), scenario.diceMods.Total());

    Zorb::Core::RaidScenarioTier expectedTier =
        Zorb::Core::MapTotalToScenario(scenario.effectiveTotal);
    EXPECT_EQ(expectedTier, scenario.scenarioTier);

    Zorb::Core::RaidModifiers expectedRaidMods =
        Zorb::Core::MakeRaidModifiers(scenario.scenarioTier);

    EXPECT_FLOAT_EQ(expectedRaidMods.enemyCountMul,
        scenario.raidModifiers.enemyCountMul);
    EXPECT_FLOAT_EQ(expectedRaidMods.enemyHpMul,
        scenario.raidModifiers.enemyHpMul);
    EXPECT_FLOAT_EQ(expectedRaidMods.enemyDamageMul,
        scenario.raidModifiers.enemyDamageMul);
    EXPECT_FLOAT_EQ(expectedRaidMods.lootQuantityMul,
        scenario.raidModifiers.lootQuantityMul);
    EXPECT_FLOAT_EQ(expectedRaidMods.lootQualityBias,
        scenario.raidModifiers.lootQualityBias);
    EXPECT_FLOAT_EQ(expectedRaidMods.survivalDecayMul,
        scenario.raidModifiers.survivalDecayMul);
}

TEST(PreRaidDiceGateTests, DeterministicForSameMetadataAndPerks)
{
    Zorb::Core::RunMetadata meta1(0u, 5678u);
    Zorb::Core::RunMetadata meta2(0u, 5678u);

    PerkDatabase perkDb;
    OwnedPerks   perks{}; // same perks set

    RaidConfig cfg1{};
    RaidConfig cfg2{};

    ASSERT_TRUE(RunPreRaidDiceGate(cfg1, meta1, perkDb, perks));
    ASSERT_TRUE(RunPreRaidDiceGate(cfg2, meta2, perkDb, perks));

    const auto& s1 = cfg1.scenario;
    const auto& s2 = cfg2.scenario;

    EXPECT_EQ(s1.raidRoll.d1, s2.raidRoll.d1);
    EXPECT_EQ(s1.raidRoll.d2, s2.raidRoll.d2);
    EXPECT_EQ(s1.raidRoll.rawTotal, s2.raidRoll.rawTotal);

    EXPECT_EQ(s1.diceMods.fromCharacterPerks,
        s2.diceMods.fromCharacterPerks);
    EXPECT_EQ(s1.diceMods.fromItemPerks,
        s2.diceMods.fromItemPerks);
    EXPECT_EQ(s1.diceMods.Total(), s2.diceMods.Total());

    EXPECT_EQ(s1.effectiveTotal, s2.effectiveTotal);
    EXPECT_EQ(s1.scenarioTier, s2.scenarioTier);

    EXPECT_FLOAT_EQ(s1.raidModifiers.enemyCountMul,
        s2.raidModifiers.enemyCountMul);
    EXPECT_FLOAT_EQ(s1.raidModifiers.enemyHpMul,
        s2.raidModifiers.enemyHpMul);
    EXPECT_FLOAT_EQ(s1.raidModifiers.enemyDamageMul,
        s2.raidModifiers.enemyDamageMul);
    EXPECT_FLOAT_EQ(s1.raidModifiers.lootQuantityMul,
        s2.raidModifiers.lootQuantityMul);
    EXPECT_FLOAT_EQ(s1.raidModifiers.lootQualityBias,
        s2.raidModifiers.lootQualityBias);
    EXPECT_FLOAT_EQ(s1.raidModifiers.survivalDecayMul,
        s2.raidModifiers.survivalDecayMul);
}