#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/NoiseModel.h"
#include "Gameplay/AmbushEncounterSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

namespace
{
    EntityId CreatePlayer(Registry& registry, float x, float y)
    {
        EntityId player = registry.CreateEntity();
        registry.AddComponent<Position>(player, Position{ x, y });
        registry.AddComponent<PlayerTag>(player, PlayerTag{});
        registry.AddComponent<Health>(player, Health{ 10, 10 });
        return player;
    }

    EntityId CreateSleepingEnemy(Registry& registry, float x, float y)
    {
        EntityId enemy = registry.CreateEntity();
        registry.AddComponent<Position>(enemy, Position{ x, y });
        registry.AddComponent<EnemyTag>(enemy, EnemyTag{});

        AiState ai{};
        ai.state = AiStateKind::Sleeping;
        ai.timeInState = 0.5f; // arbitrary non-zero to verify reset.
        registry.AddComponent<AiState>(enemy, ai);

        AiPerception perception{};
        registry.AddComponent<AiPerception>(enemy, perception);

        return enemy;
    }

    EntityId CreateAmbushTrigger(Registry& registry, int x, int y, int w, int h)
    {
        EntityId trigger = registry.CreateEntity();
        AmbushTrigger amb{};
        amb.x = x;
        amb.y = y;
        amb.width = w;
        amb.height = h;
        amb.fired = false;
        registry.AddComponent<AmbushTrigger>(trigger, amb);
        return trigger;
    }
}

TEST(AmbushEncounterTests, SleepingEnemiesWakeOnPlayerEnteringTrigger)
{
    Registry registry;

    // trigger covers tiles [5,5]..[6,6]
    EntityId trigger = CreateAmbushTrigger(registry, 5, 5, 2, 2);

    // player stands inside the trigger at (5,5)
    EntityId player = CreatePlayer(registry, 5.0f, 5.0f);

    // enemy starts in Sleeping state
    EntityId enemy = CreateSleepingEnemy(registry, 4.0f, 5.0f);

    AmbushEncounterSystem system;
    system.RegisterPlayer(player);
    system.RegisterSleepingEnemy(enemy);
    system.RegisterTrigger(trigger);

    system.Update(registry, 0.1f);

    auto* state = registry.GetComponent<AiState>(enemy);
    ASSERT_NE(nullptr, state);
    EXPECT_EQ(AiStateKind::Chase, state->state);
    EXPECT_FLOAT_EQ(0.0f, state->timeInState);

    // lastKnownPlayerX/Y should be set near the player tile
    EXPECT_NEAR(5.0f, state->lastKnownPlayerX, 0.01f);
    EXPECT_NEAR(5.0f, state->lastKnownPlayerY, 0.01f);

    auto* triggerComp = registry.GetComponent<AmbushTrigger>(trigger);
    ASSERT_NE(nullptr, triggerComp);
    EXPECT_TRUE(triggerComp->fired);
}

TEST(AmbushEncounterTests, SleepingEnemiesWakeOnStrongNoiseInsideTrigger)
{
    Registry registry;

    // trigger covers tiles [10,10]..[11,11]
    EntityId trigger = CreateAmbushTrigger(registry, 10, 10, 2, 2);

    // player is outside the trigger area
    EntityId player = CreatePlayer(registry, 0.0f, 0.0f);

    // enemy starts sleeping near the trigger
    EntityId enemy = CreateSleepingEnemy(registry, 9.0f, 10.0f);

    NoiseBuffer noise;
    NoiseEvent evt{};
    evt.x = 10.5f;      // inside trigger rect
    evt.y = 10.5f;
    evt.radius = 3.0f;
    evt.strength = 2.0f; // strong noise above default threshold
    evt.type = NoiseSourceType::Attack;
    noise.Add(evt);

    AmbushEncounterSystem system;
    system.RegisterPlayer(player);
    system.RegisterSleepingEnemy(enemy);
    system.RegisterTrigger(trigger);
    system.SetNoiseBuffer(&noise);

    system.Update(registry, 0.1f);

    auto* state = registry.GetComponent<AiState>(enemy);
    ASSERT_NE(nullptr, state);
    EXPECT_EQ(AiStateKind::Chase, state->state);
    EXPECT_FLOAT_EQ(0.0f, state->timeInState);

    // lastKnownPlayerX/Y are set to noise event position when player is far
    EXPECT_NEAR(evt.x, state->lastKnownPlayerX, 0.01f);
    EXPECT_NEAR(evt.y, state->lastKnownPlayerY, 0.01f);

    auto* perception = registry.GetComponent<AiPerception>(enemy);
    ASSERT_NE(nullptr, perception);
    EXPECT_TRUE(perception->heardNoiseRecently);

    auto* triggerComp = registry.GetComponent<AmbushTrigger>(trigger);
    ASSERT_NE(nullptr, triggerComp);
    EXPECT_TRUE(triggerComp->fired);
}

TEST(AmbushEncounterTests, FiredTriggersDoNotReWakeEnemies)
{
    Registry registry;

    EntityId trigger = CreateAmbushTrigger(registry, 3, 3, 2, 2);
    EntityId player = CreatePlayer(registry, 3.0f, 3.0f);
    EntityId enemy = CreateSleepingEnemy(registry, 2.0f, 3.0f);

    AmbushEncounterSystem system;
    system.RegisterPlayer(player);
    system.RegisterSleepingEnemy(enemy);
    system.RegisterTrigger(trigger);

    // first update fires the trigger and wakes the enemy
    system.Update(registry, 0.1f);

    auto* triggerComp = registry.GetComponent<AmbushTrigger>(trigger);
    ASSERT_NE(nullptr, triggerComp);
    EXPECT_TRUE(triggerComp->fired);

    auto* state = registry.GetComponent<AiState>(enemy);
    ASSERT_NE(nullptr, state);
    EXPECT_EQ(AiStateKind::Chase, state->state);

    // force enemy back into Sleeping artificially to emulate bad data; system
    // should not re-fire since trigger is already marked fired
    state->state = AiStateKind::Sleeping;
    state->timeInState = 1.0f;

    system.Update(registry, 0.1f);

    EXPECT_EQ(AiStateKind::Sleeping, state->state);
}