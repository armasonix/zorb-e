#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/AiStateMachineSystem.h"
#include "Gameplay/AiGroupCoordinationSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

namespace
{
    EntityId CreateEnemyWithGroup(Registry& registry, int groupId)
    {
        EntityId enemy = registry.CreateEntity();
        registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
        registry.AddComponent<AiState>(enemy, AiState{});
        registry.AddComponent<AiPerception>(enemy, AiPerception{});
        registry.AddComponent<AiGroupId>(enemy, AiGroupId{ groupId });
        registry.AddComponent<Health>(enemy, Health{ 100, 100 });
        return enemy;
    }
}

TEST(AiGroupAggressionTests, AlliesInSameGroupChaseWhenLeaderSeesPlayer)
{
    Registry registry;

    // two enemies in the same group
    EntityId leader = CreateEnemyWithGroup(registry, 1);
    EntityId ally = CreateEnemyWithGroup(registry, 1);

    auto& leaderState = *registry.GetComponent<AiState>(leader);
    auto& leaderPer = *registry.GetComponent<AiPerception>(leader);
    auto& allyState = *registry.GetComponent<AiState>(ally);
    auto& allyPer = *registry.GetComponent<AiPerception>(ally);

    // leader starts in Idle but currently sees the player -> will become Chase via AiStateMachineSystem.
    leaderState.state = AiStateKind::Idle;
    leaderPer.seesPlayer = true;
    leaderPer.timeSinceLastSighting = 0.0f;

    // ally is patrolling, unaware of the player initially
    allyState.state = AiStateKind::Patrol;
    allyPer.seesPlayer = false;
    allyPer.timeSinceLastSighting = 10.0f;

    AiStateMachineSystem       stateMachine;
    AiGroupCoordinationSystem  groupSystem;

    stateMachine.RegisterEnemy(leader);
    stateMachine.RegisterEnemy(ally);

    groupSystem.RegisterEnemy(leader);
    groupSystem.RegisterEnemy(ally);

    // I. first, state machine reacts to direct perception
    stateMachine.Update(registry, 0.016f);

    EXPECT_EQ(AiStateKind::Chase, leaderState.state);

    // II. then group coordination propagates aggression within the group
    groupSystem.Update(registry, 0.016f);

    EXPECT_EQ(AiStateKind::Chase, allyState.state);
    EXPECT_FLOAT_EQ(0.0f, allyState.timeInState);
}

TEST(AiGroupAggressionTests, DifferentGroupsDoNotInfluenceEachOther)
{
    Registry registry;

    // group 1 leader + ally
    EntityId leaderG1 = CreateEnemyWithGroup(registry, 1);
    EntityId allyG1 = CreateEnemyWithGroup(registry, 1);

    // group 2 unrelated enemy
    EntityId otherGroup = CreateEnemyWithGroup(registry, 2);

    auto& leaderState = *registry.GetComponent<AiState>(leaderG1);
    auto& leaderPer = *registry.GetComponent<AiPerception>(leaderG1);
    auto& allyState = *registry.GetComponent<AiState>(allyG1);
    auto& otherState = *registry.GetComponent<AiState>(otherGroup);

    leaderState.state = AiStateKind::Idle;
    leaderPer.seesPlayer = true;
    leaderPer.timeSinceLastSighting = 0.0f;

    allyState.state = AiStateKind::Idle;
    otherState.state = AiStateKind::Idle;

    AiStateMachineSystem       stateMachine;
    AiGroupCoordinationSystem  groupSystem;

    stateMachine.RegisterEnemy(leaderG1);
    stateMachine.RegisterEnemy(allyG1);
    stateMachine.RegisterEnemy(otherGroup);

    groupSystem.RegisterEnemy(leaderG1);
    groupSystem.RegisterEnemy(allyG1);
    groupSystem.RegisterEnemy(otherGroup);

    stateMachine.Update(registry, 0.05f);
    groupSystem.Update(registry, 0.05f);

    // group allies escalate together
    EXPECT_EQ(AiStateKind::Chase, leaderState.state);
    EXPECT_EQ(AiStateKind::Chase, allyState.state);

    // enemy in a different group remains unaffected
    EXPECT_EQ(AiStateKind::Idle, otherState.state);
}

TEST(AiGroupAggressionTests, DeadOrSleepingAlliesDoNotChaseWithGroup)
{
    Registry registry;

    // create all group members first to avoid invalidating component storage
    // after taking references
    EntityId leader = CreateEnemyWithGroup(registry, 7);
    EntityId deadAlly = CreateEnemyWithGroup(registry, 7);
    EntityId sleepingAlly = CreateEnemyWithGroup(registry, 7);

    // now take stable references to AiState after all entities/components exist
    auto& leaderState = *registry.GetComponent<AiState>(leader);
    auto& deadState = *registry.GetComponent<AiState>(deadAlly);
    auto& sleepingState = *registry.GetComponent<AiState>(sleepingAlly);

    // leader in group 7 mark as already aggressive Chase
    leaderState.state = AiStateKind::Chase;

    // ally that is already marked dead
    registry.AddComponent<DeadTag>(deadAlly, DeadTag{});
    deadState.state = AiStateKind::Idle;

    // ally that is Sleeping ambush enemy should not be woken by group aggression alone
    sleepingState.state = AiStateKind::Sleeping;

    AiGroupCoordinationSystem groupSystem;
    groupSystem.RegisterEnemy(leader);
    groupSystem.RegisterEnemy(deadAlly);
    groupSystem.RegisterEnemy(sleepingAlly);

    groupSystem.Update(registry, 0.02f);

    // leader stays aggressive
    EXPECT_EQ(AiStateKind::Chase, leaderState.state);

    // dead ally remains non-chasing
    EXPECT_NE(AiStateKind::Chase, deadState.state);

    // sleeping ally remains Sleeping until an explicit ambush trigger fires
    EXPECT_EQ(AiStateKind::Sleeping, sleepingState.state);
}