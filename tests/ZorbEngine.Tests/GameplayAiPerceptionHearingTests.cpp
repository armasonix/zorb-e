#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/AiPerceptionSystem.h"
#include "Gameplay/NoiseModel.h"
#include "World/TileMap.h"
#include "World/LightLevelGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(AiPerceptionHearingTests, EnemyInsideNoiseRadiusHearsNoiseAndUpdatesLastKnownPos)
{
    TileMap        map(7, 7);
    LightLevelGrid light(7, 7); // defaults to Bright

    Registry registry;

    // player is required by AiPerceptionSystem, but hearing uses noise position
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 3.0f, 3.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy with hearing
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 1.0f, 0.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});

    perception.hearingRadius = 5.0f;
    perception.heardNoiseRecently = false;

    // noise event near the enemy
    NoiseBuffer noise;
    NoiseEvent  evt;
    evt.x = 3.0f;
    evt.y = 0.0f;
    evt.radius = 5.0f;
    evt.strength = 1.0f;
    evt.type = NoiseSourceType::Generic;
    noise.Add(evt);

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetNoiseBuffer(&noise);

    system.Update(registry, 0.1f);

    EXPECT_TRUE(perception.heardNoiseRecently);
    EXPECT_FLOAT_EQ(3.0f, state.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(0.0f, state.lastKnownPlayerY);
}

TEST(AiPerceptionHearingTests, EnemyOutsideNoiseAndHearingRadiusDoesNotHear)
{
    TileMap        map(9, 1);
    LightLevelGrid light(9, 1);

    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});

    perception.hearingRadius = 2.0f;
    perception.heardNoiseRecently = false;
    state.lastKnownPlayerX = 0.0f;
    state.lastKnownPlayerY = 0.0f;

    // noise far away even though the event has its own radius
    // min(hearingRadius, evt.radius) is too small to reach the enemy
    NoiseBuffer noise;
    NoiseEvent  evt;
    evt.x = 5.0f;
    evt.y = 0.0f;
    evt.radius = 3.0f;
    evt.strength = 1.0f;
    evt.type = NoiseSourceType::Generic;
    noise.Add(evt);

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetNoiseBuffer(&noise);

    system.Update(registry, 0.1f);

    EXPECT_FALSE(perception.heardNoiseRecently);
    // lastKnownPlayerPos must remain unchanged when only distant noise is present
    EXPECT_FLOAT_EQ(0.0f, state.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(0.0f, state.lastKnownPlayerY);
}

TEST(AiPerceptionHearingTests, HeardFlagResetsWhenThereIsNoNoise)
{
    TileMap        map(5, 5);
    LightLevelGrid light(5, 5);

    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 2.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 1.0f, 1.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    registry.AddComponent<AiState>(enemy, AiState{});

    perception.hearingRadius = 4.0f;
    perception.heardNoiseRecently = true; // set from a previous frame

    NoiseBuffer noise; // empty for this frame

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetNoiseBuffer(&noise);

    system.Update(registry, 0.1f);

    EXPECT_FALSE(perception.heardNoiseRecently);
}