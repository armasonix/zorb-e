#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/GameFlowSystem.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;

namespace
{
    class FakeInputSource : public IInputSource
    {
    public:
        InputState state;

        InputState GetState() const override
        {
            return state;
        }
    };
}

TEST(GameFlowSystemTests, SetsGameOverWhenPlayerHealthZero)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 0, 10 });

    GameFlowState flowState;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<GameFlowSystem>(flowState);

    FakeInputSource input;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    EXPECT_FALSE(flowState.isGameOver);
    EXPECT_FALSE(flowState.restartRequested);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_TRUE(flowState.isGameOver);
    EXPECT_FALSE(flowState.restartRequested);
}

TEST(GameFlowSystemTests, ConfirmAfterGameOverSetsRestartRequestedOnEdge)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 0, 10 });

    GameFlowState flowState;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<GameFlowSystem>(flowState);

    FakeInputSource input;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    // first update just fix GameOver
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_TRUE(flowState.isGameOver);
    EXPECT_FALSE(flowState.restartRequested);

    // while confirm = false, restart is not requested
    input.state.confirm = false;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_FALSE(flowState.restartRequested);

    // pressing confirm again should set restartRequested
    input.state.confirm = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_TRUE(flowState.restartRequested);

    // hold confirm the flag simply remains true
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_TRUE(flowState.restartRequested);

    // simulate that the game has processed the restart
    flowState.restartRequested = false;

    // released and pressed confirm again another trigger
    input.state.confirm = false;
    scheduler.UpdateAll(registry, 0.016f);

    input.state.confirm = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_TRUE(flowState.restartRequested);
}

TEST(GameFlowSystemTests, DoesNotSetRestartIfNotGameOver)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    GameFlowState flowState;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<GameFlowSystem>(flowState);

    FakeInputSource input;
    input.state.confirm = true;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_FALSE(flowState.isGameOver);
    EXPECT_FALSE(flowState.restartRequested);
}