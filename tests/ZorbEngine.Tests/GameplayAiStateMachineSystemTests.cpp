#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/AiStateMachineSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(AiStateMachineSystemTests, IdleWithPatrolBecomesPatrol)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& route = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    // one waypoint is enough to mark this entity as patrol-capable.
    route.waypoints.push_back(PatrolWaypoint{ 0, 0 });
    state.state = AiStateKind::Idle;
    state.timeInState = 0.5f; // should be reset on transition
    perception.seesPlayer = false;

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.1f);

    EXPECT_EQ(AiStateKind::Patrol, state.state);
    // on a state change, timeInState should reset to 0 for the new state.
    EXPECT_FLOAT_EQ(0.0f, state.timeInState);
}

TEST(AiStateMachineSystemTests, SeesPlayerForcesChaseFromIdleOrPatrol)
{
    Registry registry;

    EntityId enemyIdle = registry.CreateEntity();
    EntityId enemyPatrol = registry.CreateEntity();

    // first just add components, without saving links.
    registry.AddComponent<AiState>(enemyIdle, AiState{});
    registry.AddComponent<AiPerception>(enemyIdle, AiPerception{});

    registry.AddComponent<AiState>(enemyPatrol, AiState{});
    registry.AddComponent<AiPerception>(enemyPatrol, AiPerception{});
    auto& route = registry.AddComponent<PatrolRoute>(enemyPatrol, PatrolRoute{});

    // take live links from the pool after all possible reallocs.
    auto& stateIdle = *registry.GetComponent<AiState>(enemyIdle);
    auto& perIdle = *registry.GetComponent<AiPerception>(enemyIdle);
    auto& statePatrol = *registry.GetComponent<AiState>(enemyPatrol);
    auto& perPatrol = *registry.GetComponent<AiPerception>(enemyPatrol);

    stateIdle.state = AiStateKind::Idle;
    statePatrol.state = AiStateKind::Patrol;

    route.waypoints.push_back(PatrolWaypoint{ 1, 1 });

    perIdle.seesPlayer = true;
    perIdle.timeSinceLastSighting = 0.0f;
    perPatrol.seesPlayer = true;
    perPatrol.timeSinceLastSighting = 0.0f;

    AiStateMachineSystem system;
    system.RegisterEnemy(enemyIdle);
    system.RegisterEnemy(enemyPatrol);

    system.Update(registry, 0.016f);

    EXPECT_EQ(AiStateKind::Chase, stateIdle.state);
    EXPECT_FLOAT_EQ(0.0f, stateIdle.timeInState);

    EXPECT_EQ(AiStateKind::Chase, statePatrol.state);
    EXPECT_FLOAT_EQ(0.0f, statePatrol.timeInState);
}

TEST(AiStateMachineSystemTests, ChaseLosingSightBecomesSearchIfRecentlySeen)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& health = registry.AddComponent<Health>(enemy, Health{ 100, 100 });

    state.state = AiStateKind::Chase;

    // player is no longer visible, but was seen recently.
    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 0.5f; // below the search timeout

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.1f);

    EXPECT_EQ(AiStateKind::Search, state.state);
    EXPECT_FLOAT_EQ(0.0f, state.timeInState);
}

TEST(AiStateMachineSystemTests, SearchTimesOutBackToPatrolIfRouteExists)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& route = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    state.state = AiStateKind::Search;
    route.waypoints.push_back(PatrolWaypoint{ 2, 2 });

    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 3.0f; // above search timeout

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.2f);

    EXPECT_EQ(AiStateKind::Patrol, state.state);
    EXPECT_FLOAT_EQ(0.0f, state.timeInState);
}

TEST(AiStateMachineSystemTests, SearchTimesOutBackToIdleIfNoRoute)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});

    state.state = AiStateKind::Search;

    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 3.0f; // above search timeout

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.2f);

    EXPECT_EQ(AiStateKind::Idle, state.state);
    EXPECT_FLOAT_EQ(0.0f, state.timeInState);
}

TEST(AiStateMachineSystemTests, LowHealthForcesFleeRegardlessOfCurrentState)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& health = registry.AddComponent<Health>(enemy, Health{ 10, 100 });

    state.state = AiStateKind::Patrol;

    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 0.0f;

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.05f);

    EXPECT_EQ(AiStateKind::Flee, state.state);
    EXPECT_FLOAT_EQ(0.0f, state.timeInState);
}

TEST(AiStateMachineSystemTests, TimeInStateAccumulatesWhenStateDoesNotChange)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();

    auto& state = registry.AddComponent<AiState>(enemy, AiState{});
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& health = registry.AddComponent<Health>(enemy, Health{ 100, 100 });

    (void)health;

    state.state = AiStateKind::Idle;

    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 0.0f;

    AiStateMachineSystem system;
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.5f);
    system.Update(registry, 0.5f);

    EXPECT_EQ(AiStateKind::Idle, state.state);
    EXPECT_FLOAT_EQ(1.0f, state.timeInState);
}