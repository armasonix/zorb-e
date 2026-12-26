#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/AiPerceptionSystem.h"
#include "World/TileMap.h"
#include "World/LightLevelGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(AiPerceptionVisionTests, EnemySeesPlayerWithinRadiusInOpenArea)
{
    TileMap        map(7, 7);
    LightLevelGrid light(7, 7); // defaults to Bright

    Registry registry;

    // player at center
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 3.0f, 3.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy a few tiles away, but within radius
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 5.0f, 3.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& state = registry.AddComponent<AiState>(enemy, AiState{}); // lastKnown lives here

    perception.visionRadius = 4.0f;
    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 10.0f; // should be reset on sight

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.1f);

    EXPECT_TRUE(perception.seesPlayer);
    EXPECT_FLOAT_EQ(0.0f, perception.timeSinceLastSighting);
    EXPECT_FLOAT_EQ(3.0f, state.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(3.0f, state.lastKnownPlayerY);
}

TEST(AiPerceptionVisionTests, WallsBlockLineOfSightToPlayer)
{
    TileMap        map(7, 5);
    LightLevelGrid light(7, 5);

    // wall between enemy and player
    map.SetTile(3, 2, TileType::Wall, false);

    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 1.0f, 2.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    registry.AddComponent<AiState>(enemy, AiState{}); // not used directly, but consistent

    perception.visionRadius = 10.0f;
    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 1.0f;

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    system.Update(registry, 0.5f);

    EXPECT_FALSE(perception.seesPlayer);
    // timeSinceLastSighting should have increased, not reset
    EXPECT_GT(perception.timeSinceLastSighting, 1.0f);
}

TEST(AiPerceptionVisionTests, LightLevelReducesEffectiveVisionRadius)
{
    TileMap        map(9, 1);
    LightLevelGrid light(9, 1);

    Registry registry;

    // player on the only row, near the right side
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 6.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy on the same row, far on the left
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    auto& perception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& state = registry.AddComponent<AiState>(enemy, AiState{});

    // base vision radius enough to see player in Bright light
    perception.visionRadius = 6.0f;
    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 10.0f;

    AiPerceptionSystem system(map, light);
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);

    // I. bright light at player tile: should see
    light.SetLevel(6, 0, LightLevel::Bright);

    system.Update(registry, 0.1f);

    EXPECT_TRUE(perception.seesPlayer);
    EXPECT_FLOAT_EQ(0.0f, perception.timeSinceLastSighting);
    EXPECT_FLOAT_EQ(6.0f, state.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(0.0f, state.lastKnownPlayerY);

    // II. dark at player tile: effective radius shrinks, enemy should lose sight
    perception.seesPlayer = false;
    perception.timeSinceLastSighting = 0.0f;

    light.SetLevel(6, 0, LightLevel::Dark);

    system.Update(registry, 0.1f);

    EXPECT_FALSE(perception.seesPlayer);
    EXPECT_GT(perception.timeSinceLastSighting, 0.0f);

    // lastKnownPlayer stays at the last seen position
    EXPECT_FLOAT_EQ(6.0f, state.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(0.0f, state.lastKnownPlayerY);
}