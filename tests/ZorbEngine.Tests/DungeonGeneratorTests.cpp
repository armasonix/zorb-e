#include "pch.h"
#include "World/TileMap.h"
#include "World/DungeonGenerator.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(DungeonGeneratorTests, GeneratesMapWithRequestedSize)
{
    const int width = 40;
    const int height = 24;

    TileMap map = GenerateDungeon(width, height);

    EXPECT_EQ(width, map.GetWidth());
    EXPECT_EQ(height, map.GetHeight());
}

TEST(DungeonGeneratorTests, TilesUseOnlyWallOrEmptyTypesAndCorrectWalkability)
{
    const int width = 20;
    const int height = 15;

    TileMap map = GenerateDungeon(width, height);

    for (int y = 0; y < map.GetHeight(); ++y)
    {
        for (int x = 0; x < map.GetWidth(); ++x)
        {
            const Tile& t = map.GetTile(x, y);

            // valid types for the future, if new types of tiles appear
            EXPECT_TRUE(t.type == TileType::Empty || t.type == TileType::Wall)
                << "Invalid tile type at (" << x << "," << y << ")";

            // simple correspondence walkable/not walkable
            if (t.type == TileType::Wall)
            {
                EXPECT_FALSE(t.walkable) << "Wall should not be walkable at (" << x << "," << y << ")";
            }
        }
    }
}

TEST(DungeonGeneratorTests, DungeonHasAtLeastOneWalkableTile)
{
    TileMap map = GenerateDungeon(20, 15);

    int walkableCount = 0;

    for (int y = 0; y < map.GetHeight(); ++y)
    {
        for (int x = 0; x < map.GetWidth(); ++x)
        {
            if (map.IsWalkable(x, y))
            {
                ++walkableCount;
            }
        }
    }

    EXPECT_GT(walkableCount, 0) << "Dungeon must contain at least one walkable tile";
}

TEST(DungeonGeneratorTests, NoIsolatedWalkableTilesBy4Connectivity)
{
    TileMap map = GenerateDungeon(20, 15);

    const int width = map.GetWidth();
    const int height = map.GetHeight();

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            if (!map.IsWalkable(x, y))
                continue;

            bool hasWalkableNeighbor = false;

            // 4-neighbors: up, down, left, right
            const int dx[4] = { -1, 1, 0, 0 };
            const int dy[4] = { 0, 0, -1, 1 };

            for (int i = 0; i < 4; ++i)
            {
                const int nx = x + dx[i];
                const int ny = y + dy[i];

                if (map.IsWalkable(nx, ny))
                {
                    hasWalkableNeighbor = true;
                    break;
                }
            }

            EXPECT_TRUE(hasWalkableNeighbor)
                << "Isolated walkable tile at (" << x << "," << y << ")";
        }
    }
}