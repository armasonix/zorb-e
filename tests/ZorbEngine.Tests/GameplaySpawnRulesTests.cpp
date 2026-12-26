#include "pch.h"
#include "Gameplay/SpawnRules.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(SpawnRulesTests, DefaultRulesAreReasonable)
{
    SpawnRules rules;

    // player
    EXPECT_TRUE(rules.player.preferDedicatedStartRoom);
    EXPECT_TRUE(rules.player.fallbackToAnyRoom);

    // enemies
    EXPECT_EQ(1, rules.enemies.baseEnemiesPerRoom);
    EXPECT_EQ(1, rules.enemies.extraPerDangerTier);
    EXPECT_EQ(EnemySpawnTier::Easy, rules.enemies.minTier);
    EXPECT_EQ(EnemySpawnTier::Hard, rules.enemies.maxTier);

    // loot
    EXPECT_EQ(1, rules.loot.baseLootPerRoom);
    EXPECT_EQ(1, rules.loot.extraPerLootTier);
}

TEST(SpawnRulesTests, EnemySpawnCountScalesWithDangerTier)
{
    EnemySpawnRule rule;
    rule.baseEnemiesPerRoom = 2;
    rule.extraPerDangerTier = 3;

    EXPECT_EQ(2, rule.ComputeEnemyCountForDanger(0));
    EXPECT_EQ(5, rule.ComputeEnemyCountForDanger(1));
    EXPECT_EQ(8, rule.ComputeEnemyCountForDanger(2));
    EXPECT_EQ(2, rule.ComputeEnemyCountForDanger(-1)); // clamped as no danger
}

TEST(SpawnRulesTests, EnemyTierIsClampedIntoConfiguredRange)
{
    EnemySpawnRule rule;
    rule.minTier = EnemySpawnTier::Normal;
    rule.maxTier = EnemySpawnTier::Elite;

    // less min -> Normal
    EXPECT_EQ(EnemySpawnTier::Normal, rule.ClampTier(EnemySpawnTier::Easy));
    EXPECT_EQ(EnemySpawnTier::Hard, rule.ClampTier(EnemySpawnTier::Hard));
    // higher max -> Elite
    EXPECT_EQ(EnemySpawnTier::Elite, rule.ClampTier(EnemySpawnTier::Boss));
}

TEST(SpawnRulesTests, LootSpawnCountScalesWithLootTier)
{
    LootSpawnRule rule;
    rule.baseLootPerRoom = 1;
    rule.extraPerLootTier = 2;

    EXPECT_EQ(1, rule.ComputeLootCountForTier(0));
    EXPECT_EQ(3, rule.ComputeLootCountForTier(1));
    EXPECT_EQ(5, rule.ComputeLootCountForTier(2));
    EXPECT_EQ(1, rule.ComputeLootCountForTier(-1)); // clamped
}