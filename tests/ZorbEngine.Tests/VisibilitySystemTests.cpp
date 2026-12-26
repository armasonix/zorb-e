#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/VisibilitySystem.h"
#include "World/TileMap.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(VisibilitySystemTests, MarksTilesAroundPlayerAsVisibleAndExplored)
{
    TileMap map(5, 5);
    FovGrid fov(5, 5);

    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 2.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    const int radius = 2;
    VisibilitySystem system(map, fov, radius);
    system.RegisterPlayer(player);

    system.Update(registry, 0.016f);

    // center
    EXPECT_TRUE(fov.IsVisible(2, 2));
    EXPECT_TRUE(fov.IsExplored(2, 2));

    // something in radius
    EXPECT_TRUE(fov.IsVisible(3, 2));
    EXPECT_TRUE(fov.IsExplored(3, 2));

    // far beyond the radius - not visible and not explored
    EXPECT_FALSE(fov.IsVisible(0, 0));
    EXPECT_FALSE(fov.IsExplored(0, 0));
}

TEST(VisibilitySystemTests, ExploredTilesStayExploredWhenPlayerMovesAway)
{
    TileMap map(7, 7);
    FovGrid fov(7, 7);

    Registry registry;
    EntityId player = registry.CreateEntity();
    auto& pos = registry.AddComponent<Position>(player, Position{ 3.0f, 3.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    const int radius = 2;
    VisibilitySystem system(map, fov, radius);
    system.RegisterPlayer(player);

    // first update - opening the area around the center
    system.Update(registry, 0.016f);

    EXPECT_TRUE(fov.IsVisible(4, 3));
    EXPECT_TRUE(fov.IsExplored(4, 3));

    // moved the player to the corner
    pos.x = 0.0f;
    pos.y = 0.0f;

    system.Update(registry, 0.016f);

    // tile 4,3 is no longer in the current FOV, but should remain explored
    EXPECT_FALSE(fov.IsVisible(4, 3));
    EXPECT_TRUE(fov.IsExplored(4, 3));
}

TEST(VisibilitySystemTests, WallsBlockFovBeyondThem)
{
    TileMap map(7, 5);
    FovGrid fov(7, 5);

    // put a wall between the player and the far cell
    map.SetTile(3, 2, TileType::Wall, false);

    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    const int radius = 5;
    VisibilitySystem system(map, fov, radius);
    system.RegisterPlayer(player);

    system.Update(registry, 0.016f);

    // cell directly next to the wall can be visible the line to the wall is acceptable
    // but there shouldnt be any visibility beyond the wall
    EXPECT_TRUE(fov.IsExplored(3, 2));  // wall is visible
    EXPECT_FALSE(fov.IsVisible(4, 2));
    EXPECT_FALSE(fov.IsExplored(4, 2));
}