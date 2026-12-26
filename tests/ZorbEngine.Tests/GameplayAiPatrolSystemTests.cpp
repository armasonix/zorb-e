#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/AiPatrolSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(AiPatrolSystemTests, MovesTowardsCurrentWaypointWhenInPatrolState)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& pos = registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 0.0f, 0.0f });
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& route = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    // simple horizontal patrol from (0,0) towards 5,0
    route.waypoints.push_back(PatrolWaypoint{ 5, 0 });
    route.currentIndex = 0;
    route.loop = false;

    state.state = AiStateKind::Patrol;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<AiPatrolSystem>(2.0f); // 2 units/sec
    system.RegisterEnemy(enemy);

    scheduler.UpdateAll(registry, 0.1f);

    EXPECT_GT(vel.vx, 0.0f);    // must move towards +X
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
    EXPECT_EQ(0, route.currentIndex); // still targeting the first waypoint
    (void)pos;
}

TEST(AiPatrolSystemTests, ReachingWaypointAdvancesIndexAndLoopsWhenEnabled)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& pos = registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 0.0f, 0.0f });
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& route = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    route.waypoints.push_back(PatrolWaypoint{ 0, 0 }); // index 0
    route.waypoints.push_back(PatrolWaypoint{ 3, 0 }); // index 1
    route.currentIndex = 0;
    route.loop = true;

    state.state = AiStateKind::Patrol;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<AiPatrolSystem>(1.0f);
    system.RegisterEnemy(enemy);

    // at 0,0 already at waypoint[0] -> should advance to waypoint[1]
    scheduler.UpdateAll(registry, 0.1f);

    EXPECT_EQ(1, route.currentIndex);
    EXPECT_FLOAT_EQ(0.0f, vel.vx);
    EXPECT_FLOAT_EQ(0.0f, vel.vy);

    // move enemy to second waypoint and ensure we loop back to index 0
    pos.x = 3.0f;
    pos.y = 0.0f;

    scheduler.UpdateAll(registry, 0.1f);

    EXPECT_EQ(0, route.currentIndex);  // looped back
}

TEST(AiPatrolSystemTests, DoesNothingWhenNotInPatrolState)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& pos = registry.AddComponent<Position>(enemy, Position{ 1.0f, 1.0f });
    auto& vel = registry.AddComponent<Velocity>(enemy, Velocity{ 0.0f, 0.0f });
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& route = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    route.waypoints.push_back(PatrolWaypoint{ 5, 5 });
    route.currentIndex = 0;
    route.loop = true;

    state.state = AiStateKind::Idle; // not Patrol

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<AiPatrolSystem>(1.0f);
    system.RegisterEnemy(enemy);

    scheduler.UpdateAll(registry, 0.2f);

    // velocity and route index should remain unchanged when not in Patrol
    EXPECT_FLOAT_EQ(0.0f, vel.vx);
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
    EXPECT_EQ(0, route.currentIndex);
    EXPECT_FLOAT_EQ(1.0f, pos.x);
    EXPECT_FLOAT_EQ(1.0f, pos.y);
}