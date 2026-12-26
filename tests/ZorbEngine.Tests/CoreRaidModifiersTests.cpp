#include "pch.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

TEST(CoreRaidModifiersTests, NormalScenarioIsNeutral)
{
    RaidModifiers m = MakeRaidModifiers(RaidScenarioTier::Normal);

    EXPECT_FLOAT_EQ(1.0f, m.enemyCountMul);
    EXPECT_FLOAT_EQ(1.0f, m.enemyHpMul);
    EXPECT_FLOAT_EQ(1.0f, m.enemyDamageMul);
    EXPECT_FLOAT_EQ(1.0f, m.lootQuantityMul);
    EXPECT_FLOAT_EQ(0.0f, m.lootQualityBias);
    EXPECT_FLOAT_EQ(1.0f, m.survivalDecayMul);
}

TEST(CoreRaidModifiersTests, MultipliersAreNonNegativeForAllTiers)
{
    const RaidScenarioTier tiers[] = {
        RaidScenarioTier::Catastrophic,
        RaidScenarioTier::Hard,
        RaidScenarioTier::Normal,
        RaidScenarioTier::Favorable,
        RaidScenarioTier::Jackpot
    };

    for (RaidScenarioTier tier : tiers)
    {
        RaidModifiers m = MakeRaidModifiers(tier);

        EXPECT_GE(m.enemyCountMul, 0.0f);
        EXPECT_GE(m.enemyHpMul, 0.0f);
        EXPECT_GE(m.enemyDamageMul, 0.0f);
        EXPECT_GE(m.lootQuantityMul, 0.0f);
        EXPECT_GE(m.survivalDecayMul, 0.0f);
        // allows negative values by design
    }
}

TEST(CoreRaidModifiersTests, EnemyGetsHarderOnBadTiersAndLootGetsBetterOnGoodTiers)
{
    RaidModifiers catastrophic = MakeRaidModifiers(RaidScenarioTier::Catastrophic);
    RaidModifiers hard = MakeRaidModifiers(RaidScenarioTier::Hard);
    RaidModifiers normal = MakeRaidModifiers(RaidScenarioTier::Normal);
    RaidModifiers favorable = MakeRaidModifiers(RaidScenarioTier::Favorable);
    RaidModifiers jackpot = MakeRaidModifiers(RaidScenarioTier::Jackpot);

    // enemy* must decrease from Catastrophic to Jackpot
    EXPECT_GE(catastrophic.enemyCountMul, hard.enemyCountMul);
    EXPECT_GE(hard.enemyCountMul, normal.enemyCountMul);
    EXPECT_GE(normal.enemyCountMul, favorable.enemyCountMul);
    EXPECT_GE(favorable.enemyCountMul, jackpot.enemyCountMul);

    EXPECT_GE(catastrophic.enemyHpMul, hard.enemyHpMul);
    EXPECT_GE(hard.enemyHpMul, normal.enemyHpMul);
    EXPECT_GE(normal.enemyHpMul, favorable.enemyHpMul);
    EXPECT_GE(favorable.enemyHpMul, jackpot.enemyHpMul);

    EXPECT_GE(catastrophic.enemyDamageMul, hard.enemyDamageMul);
    EXPECT_GE(hard.enemyDamageMul, normal.enemyDamageMul);
    EXPECT_GE(normal.enemyDamageMul, favorable.enemyDamageMul);
    EXPECT_GE(favorable.enemyDamageMul, jackpot.enemyDamageMul);

    // survivalDecayMul - same thing: the worse the scenario, the more painful the survival game
    EXPECT_GE(catastrophic.survivalDecayMul, hard.survivalDecayMul);
    EXPECT_GE(hard.survivalDecayMul, normal.survivalDecayMul);
    EXPECT_GE(normal.survivalDecayMul, favorable.survivalDecayMul);
    EXPECT_GE(favorable.survivalDecayMul, jackpot.survivalDecayMul);

    // lootQuantityMul grows from Catastrophic to Jackpot
    EXPECT_LE(catastrophic.lootQuantityMul, hard.lootQuantityMul);
    EXPECT_LE(hard.lootQuantityMul, normal.lootQuantityMul);
    EXPECT_LE(normal.lootQuantityMul, favorable.lootQuantityMul);
    EXPECT_LE(favorable.lootQuantityMul, jackpot.lootQuantityMul);

    // lootQualityBias - from a strong minus to a strong plus
    EXPECT_LT(catastrophic.lootQualityBias, hard.lootQualityBias);
    EXPECT_LT(hard.lootQualityBias, normal.lootQualityBias);
    EXPECT_LE(normal.lootQualityBias, favorable.lootQualityBias);
    EXPECT_LE(favorable.lootQualityBias, jackpot.lootQualityBias);
}