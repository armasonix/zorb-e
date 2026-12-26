#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/ChasePlayerSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(ChasePlayerSystemTests, EnemyMovesHorizontallyTowardsPlayerWhenFurtherOnX)
{
    Registry registry;

    // player at 5,5
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy at 8,5 right
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 8.0f, 5.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

    ChasePlayerSystem system(2.0f); // speed = 2 tiles/sec
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.016f);

    EXPECT_LT(vel.vx, 0.0f); // should move left side
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
}

TEST(ChasePlayerSystemTests, EnemyMovesVerticallyTowardsPlayerWhenFurtherOnY)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 3.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy below player
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 3.0f, 5.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

    ChasePlayerSystem system(1.5f);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.016f);

    EXPECT_FLOAT_EQ(0.0f, vel.vx);
    EXPECT_LT(vel.vy, 0.0f); // should move up
}

TEST(ChasePlayerSystemTests, EnemyStopsWhenOnSameTileAsPlayer)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 4.0f, 4.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 4.0f, 4.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 1.0f, 1.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

    ChasePlayerSystem system(3.0f);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.016f);

    EXPECT_FLOAT_EQ(0.0f, vel.vx);
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
}

TEST(ChasePlayerSystemTests, IgnoresEnemiesWithoutRequiredComponents)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy without Position/Velocity
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

    ChasePlayerSystem system(1.0f);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    EXPECT_NO_FATAL_FAILURE(system.Update(registry, 0.016f));
}