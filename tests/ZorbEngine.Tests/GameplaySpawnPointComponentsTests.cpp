#include "pch.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(SpawnPointComponentsTests, DefaultSpawnPointIsPlayerInNoRoom)
{
    SpawnPoint sp;

    EXPECT_EQ(0, sp.x);
    EXPECT_EQ(0, sp.y);
    EXPECT_EQ(-1, sp.roomId);
    EXPECT_EQ(SpawnCategory::Player, sp.category);
    EXPECT_EQ(EnemySpawnTier::Easy, sp.minTier);
    EXPECT_EQ(EnemySpawnTier::Easy, sp.maxTier);
}

TEST(SpawnPointComponentsTests, CanRepresentEnemySpawnWithTierRange)
{
    SpawnPoint sp;
    sp.x = 10;
    sp.y = 20;
    sp.roomId = 3;
    sp.category = SpawnCategory::Enemy;
    sp.minTier = EnemySpawnTier::Normal;
    sp.maxTier = EnemySpawnTier::Hard;

    EXPECT_EQ(10, sp.x);
    EXPECT_EQ(20, sp.y);
    EXPECT_EQ(3, sp.roomId);
    EXPECT_EQ(SpawnCategory::Enemy, sp.category);
    EXPECT_EQ(EnemySpawnTier::Normal, sp.minTier);
    EXPECT_EQ(EnemySpawnTier::Hard, sp.maxTier);
}

TEST(SpawnPointComponentsTests, EqualityOperatorComparesAllFields)
{
    SpawnPoint a;
    a.x = 1;
    a.y = 2;
    a.roomId = 5;
    a.category = SpawnCategory::Loot;
    a.minTier = EnemySpawnTier::Easy;
    a.maxTier = EnemySpawnTier::Hard;

    SpawnPoint b = a;

    EXPECT_TRUE(a == b);

    b.x = 100;
    EXPECT_FALSE(a == b);
}