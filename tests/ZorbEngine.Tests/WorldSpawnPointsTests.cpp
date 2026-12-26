#include "pch.h"
#include "World/TileMap.h"
#include "World/SpawnPoints.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(WorldSpawnPointsTests, CreateDefaultThrowsOnTooSmallMap)
{
    // 2x2 map has no interior space
    TileMap tiny(2, 2);

    EXPECT_THROW(
        {
            SpawnPoints::CreateDefault(tiny);
        },
        std::invalid_argument
    );
}

TEST(WorldSpawnPointsTests, CreateDefaultReturnsValidPlayerAndEnemySpawns)
{
    // 9x7 room with border walls and an empty middle
    const int width = 9;
    const int height = 7;
    TileMap map = TileMap::CreateRoom(width, height);

    SpawnPoints spawns = SpawnPoints::CreateDefault(map);

    // player must spawn on a passable cell
    EXPECT_TRUE(map.IsWalkable(spawns.playerX, spawns.playerY));

    // there must be at least a few enemie
    ASSERT_FALSE(spawns.enemySpawns.empty());

    // all enemies spawn on passable cells
    for (const auto& e : spawns.enemySpawns)
    {
        EXPECT_TRUE(map.IsWalkable(e.x, e.y));
    }

    // additional simple check the players coords are inside the map
    EXPECT_GE(spawns.playerX, 0);
    EXPECT_LT(spawns.playerX, map.GetWidth());
    EXPECT_GE(spawns.playerY, 0);
    EXPECT_LT(spawns.playerY, map.GetHeight());
}