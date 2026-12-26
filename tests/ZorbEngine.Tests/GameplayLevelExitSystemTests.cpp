#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/LevelProgression.h"
#include "Gameplay/LevelExitSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(LevelExitSystemTests, ReachingExitRequestsAdvance)
{
    Registry registry;

    // player on tile (5,5)
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    // exit on the same tile
    EntityId exitEnt = registry.CreateEntity();
    registry.AddComponent<Position>(exitEnt, Position{ 5.0f, 5.0f });
    registry.AddComponent<ExitTag>(exitEnt, ExitTag{});

    LevelProgressionState progression;
    progression.currentDepth = 1;
    progression.advanceRequested = false;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LevelExitSystem>(progression);
    system.RegisterPlayer(player);
    system.RegisterExit(exitEnt);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_TRUE(progression.advanceRequested);
}

TEST(LevelExitSystemTests, NoAdvanceIfPlayerNotOnExitTile)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    EntityId exitEnt = registry.CreateEntity();
    registry.AddComponent<Position>(exitEnt, Position{ 5.0f, 5.0f });
    registry.AddComponent<ExitTag>(exitEnt, ExitTag{});

    LevelProgressionState progression;
    progression.currentDepth = 1;
    progression.advanceRequested = false;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LevelExitSystem>(progression);
    system.RegisterPlayer(player);
    system.RegisterExit(exitEnt);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_FALSE(progression.advanceRequested);
}

TEST(LevelExitSystemTests, DeadPlayerDoesNotTriggerAdvance)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 0, 10 });
    registry.AddComponent<DeadTag>(player, DeadTag{});

    EntityId exitEnt = registry.CreateEntity();
    registry.AddComponent<Position>(exitEnt, Position{ 5.0f, 5.0f });
    registry.AddComponent<ExitTag>(exitEnt, ExitTag{});

    LevelProgressionState progression;
    progression.currentDepth = 1;
    progression.advanceRequested = false;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LevelExitSystem>(progression);
    system.RegisterPlayer(player);
    system.RegisterExit(exitEnt);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_FALSE(progression.advanceRequested);
}

TEST(LevelExitSystemTests, IgnoresMissingComponentsSafely)
{
    Registry registry;

    // player without Position
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // exit without Position
    EntityId exitEnt = registry.CreateEntity();
    registry.AddComponent<ExitTag>(exitEnt, ExitTag{});

    LevelProgressionState progression;
    progression.currentDepth = 1;
    progression.advanceRequested = false;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LevelExitSystem>(progression);
    system.RegisterPlayer(player);
    system.RegisterExit(exitEnt);

    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.016f));
    EXPECT_FALSE(progression.advanceRequested);
}