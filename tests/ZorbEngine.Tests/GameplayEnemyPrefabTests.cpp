#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/EnemyPrefab.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(EnemyPrefabTests, CreatesEnemyWithBasicComponents)
{
    Registry registry;

    const float x = 3.0f;
    const float y = 4.0f;
    const int   hp = 10;

    EntityId enemy = CreateEnemy(registry, x, y, hp);

    // entity isAlive
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(enemy));

    // Position
    auto* pos = registry.GetComponent<Position>(enemy);
    ASSERT_NE(nullptr, pos);
    EXPECT_FLOAT_EQ(x, pos->x);
    EXPECT_FLOAT_EQ(y, pos->y);

    // Velocity 0 by default
    auto* vel = registry.GetComponent<Velocity>(enemy);
    ASSERT_NE(nullptr, vel);
    EXPECT_FLOAT_EQ(0.0f, vel->vx);
    EXPECT_FLOAT_EQ(0.0f, vel->vy);

    // Health: current = max = hp
    auto* health = registry.GetComponent<Health>(enemy);
    ASSERT_NE(nullptr, health);
    EXPECT_EQ(hp, health->max);
    EXPECT_EQ(hp, health->current);

    // Faction = Enemy
    auto* faction = registry.GetComponent<Faction>(enemy);
    ASSERT_NE(nullptr, faction);
    EXPECT_EQ(FactionType::Enemy, faction->value);

    // EnemyTag on place
    auto* tag = registry.GetComponent<EnemyTag>(enemy);
    ASSERT_NE(nullptr, tag);
}

TEST(EnemyPrefabTests, CanCreateMultipleEnemiesIndependently)
{
    Registry registry;

    EntityId e1 = CreateEnemy(registry, 1.0f, 1.0f, 5);
    EntityId e2 = CreateEnemy(registry, 2.0f, 3.0f, 8);

    EXPECT_NE(e1.index, e2.index);

    auto* pos1 = registry.GetComponent<Position>(e1);
    auto* pos2 = registry.GetComponent<Position>(e2);
    ASSERT_NE(nullptr, pos1);
    ASSERT_NE(nullptr, pos2);

    EXPECT_FLOAT_EQ(1.0f, pos1->x);
    EXPECT_FLOAT_EQ(1.0f, pos1->y);
    EXPECT_FLOAT_EQ(2.0f, pos2->x);
    EXPECT_FLOAT_EQ(3.0f, pos2->y);
}