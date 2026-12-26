#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/NoiseModel.h"
#include "Gameplay/AiPerceptionSystem.h"
#include "Gameplay/AiStateMachineSystem.h"
#include "Gameplay/AiPatrolSystem.h"
#include "Gameplay/AiGroupCoordinationSystem.h"
#include "Gameplay/AmbushEncounterSystem.h"
#include "World/TileMap.h"
#include "World/LightLevelGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(AiEncounterIntegrationTests, PatrolGroupSeesPlayerAndAmbushWakesOnNoise)
{
    // world setup: small open room with neutral light
    TileMap        map(9, 5);
    LightLevelGrid light(9, 5); // defaults to Bright.

    Registry registry;

    // player in the middle row
    const EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Position>(player, Position{ 4.0f, 2.0f });
    registry.AddComponent<Health>(player, Health{ 100, 100 });

    // patrol group: leader + ally in same group
    const EntityId leader = registry.CreateEntity();
    const EntityId ally = registry.CreateEntity();

    registry.AddComponent<EnemyTag>(leader, EnemyTag{});
    registry.AddComponent<EnemyTag>(ally, EnemyTag{});

    registry.AddComponent<Position>(leader, Position{ 1.0f, 2.0f });
    registry.AddComponent<Position>(ally, Position{ 2.0f, 2.0f });

    registry.AddComponent<Velocity>(leader, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<Velocity>(ally, Velocity{ 0.0f, 0.0f });

    // add state/perception (DO NOT store references: pools may resize and invalidate them)
    registry.AddComponent<AiState>(leader, AiState{});
    registry.AddComponent<AiState>(ally, AiState{});

    registry.AddComponent<AiPerception>(leader, AiPerception{});
    registry.AddComponent<AiPerception>(ally, AiPerception{});

    registry.AddComponent<AiGroupId>(leader, AiGroupId{ 1 });
    registry.AddComponent<AiGroupId>(ally, AiGroupId{ 1 });

    // patrol routes: fill leader route completely before adding ally route
    registry.AddComponent<PatrolRoute>(leader, PatrolRoute{});
    {
        auto* route = registry.GetComponent<PatrolRoute>(leader);
        ASSERT_NE(nullptr, route);
        route->waypoints.push_back(PatrolWaypoint{ 1, 2 });
        route->waypoints.push_back(PatrolWaypoint{ 6, 2 });
        route->currentIndex = 0;
        route->loop = true;
    }

    registry.AddComponent<PatrolRoute>(ally, PatrolRoute{});
    {
        auto* route = registry.GetComponent<PatrolRoute>(ally);
        ASSERT_NE(nullptr, route);
        route->waypoints.push_back(PatrolWaypoint{ 2, 2 });
        route->waypoints.push_back(PatrolWaypoint{ 6, 2 });
        route->currentIndex = 0;
        route->loop = true;
    }

    // initial states / tuning
    {
        auto* leaderState = registry.GetComponent<AiState>(leader);
        auto* allyState = registry.GetComponent<AiState>(ally);
        ASSERT_NE(nullptr, leaderState);
        ASSERT_NE(nullptr, allyState);
        leaderState->state = AiStateKind::Patrol;
        allyState->state = AiStateKind::Patrol;
    }

    {
        auto* leaderPer = registry.GetComponent<AiPerception>(leader);
        auto* allyPer = registry.GetComponent<AiPerception>(ally);
        ASSERT_NE(nullptr, leaderPer);
        ASSERT_NE(nullptr, allyPer);
        leaderPer->visionRadius = 6.0f;
        allyPer->visionRadius = 6.0f;
    }

    // ambush sleeper in another row with a trigger volume
    const EntityId sleeper = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(sleeper, EnemyTag{});
    registry.AddComponent<Position>(sleeper, Position{ 4.0f, 4.0f });
    registry.AddComponent<Velocity>(sleeper, Velocity{ 0.0f, 0.0f });

    registry.AddComponent<AiState>(sleeper, AiState{});
    registry.AddComponent<AiPerception>(sleeper, AiPerception{});

    {
        auto* sleeperState = registry.GetComponent<AiState>(sleeper);
        auto* sleeperPer = registry.GetComponent<AiPerception>(sleeper);
        ASSERT_NE(nullptr, sleeperState);
        ASSERT_NE(nullptr, sleeperPer);
        sleeperState->state = AiStateKind::Sleeping;
        sleeperPer->hearingRadius = 6.0f;
    }

    // ambush trigger covering lower part of the map
    const EntityId trigger = registry.CreateEntity();
    registry.AddComponent<AmbushTrigger>(trigger, AmbushTrigger{});
    {
        auto* triggerComp = registry.GetComponent<AmbushTrigger>(trigger);
        ASSERT_NE(nullptr, triggerComp);
        triggerComp->x = 0;
        triggerComp->y = 3;
        triggerComp->width = 9;
        triggerComp->height = 2;
        triggerComp->fired = false;
    }

    // systems wiring as in a mini-scheduler
    NoiseBuffer noise;

    AiPerceptionSystem perceptionSystem(map, light);
    perceptionSystem.RegisterPlayer(player);
    perceptionSystem.RegisterEnemy(leader);
    perceptionSystem.RegisterEnemy(ally);
    perceptionSystem.RegisterEnemy(sleeper);
    perceptionSystem.SetNoiseBuffer(&noise);

    AiStateMachineSystem stateMachine;
    stateMachine.RegisterEnemy(leader);
    stateMachine.RegisterEnemy(ally);
    stateMachine.RegisterEnemy(sleeper);

    AiGroupCoordinationSystem groupSystem;
    groupSystem.RegisterEnemy(leader);
    groupSystem.RegisterEnemy(ally);
    groupSystem.RegisterEnemy(sleeper);

    AiPatrolSystem patrolSystem(2.0f);
    patrolSystem.RegisterEnemy(leader);
    patrolSystem.RegisterEnemy(ally);
    patrolSystem.RegisterEnemy(sleeper); // sleeper should be ignored until woken

    AmbushEncounterSystem ambushSystem(1.0f);
    ambushSystem.RegisterPlayer(player);
    ambushSystem.RegisterSleepingEnemy(sleeper);
    ambushSystem.RegisterTrigger(trigger);
    ambushSystem.SetNoiseBuffer(&noise);

    const float dt = 0.1f;

    // frame 1 vision should make leader aggressive and group should follow
    noise.Clear();

    perceptionSystem.Update(registry, dt);
    stateMachine.Update(registry, dt);
    groupSystem.Update(registry, dt);
    patrolSystem.Update(registry, dt);

    {
        auto* leaderState = registry.GetComponent<AiState>(leader);
        auto* allyState = registry.GetComponent<AiState>(ally);
        auto* sleeperState = registry.GetComponent<AiState>(sleeper);
        ASSERT_NE(nullptr, leaderState);
        ASSERT_NE(nullptr, allyState);
        ASSERT_NE(nullptr, sleeperState);

        EXPECT_EQ(AiStateKind::Chase, leaderState->state);
        EXPECT_EQ(AiStateKind::Chase, allyState->state);

        // sleeper may already be escalated by coordination/state-machine
        // we only require that it is not in invalid/unexpected state here
        EXPECT_TRUE(
            sleeperState->state == AiStateKind::Sleeping ||
            sleeperState->state == AiStateKind::Chase);
    }

    // frame 2 strong attack noise inside ambush trigger wakes the sleeper
    noise.Clear();
    const NoiseEvent attackNoise = MakeAttackNoise(4.0f, 4.0f); // inside trigger
    noise.Add(attackNoise);

    ambushSystem.Update(registry, dt);
    perceptionSystem.Update(registry, dt);
    stateMachine.Update(registry, dt);
    groupSystem.Update(registry, dt);
    patrolSystem.Update(registry, dt);

    {
        auto* loadedTrigger = registry.GetComponent<AmbushTrigger>(trigger);
        ASSERT_NE(nullptr, loadedTrigger);
        EXPECT_TRUE(loadedTrigger->fired);
    }

    {
        auto* sleeperState = registry.GetComponent<AiState>(sleeper);
        auto* sleeperPer = registry.GetComponent<AiPerception>(sleeper);
        ASSERT_NE(nullptr, sleeperState);
        ASSERT_NE(nullptr, sleeperPer);

        EXPECT_EQ(AiStateKind::Chase, sleeperState->state);
        EXPECT_FLOAT_EQ(attackNoise.x, sleeperState->lastKnownPlayerX);
        EXPECT_FLOAT_EQ(attackNoise.y, sleeperState->lastKnownPlayerY);

        EXPECT_TRUE(sleeperPer->heardNoiseRecently);
    }
}