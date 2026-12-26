#include "pch.h"
#include "World/TileMap.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(WorldTileMapTests, NewMapHasGivenSizeAndDefaultWalkableTiles)
{
    TileMap map(10, 5);

    EXPECT_EQ(10, map.GetWidth());
    EXPECT_EQ(5, map.GetHeight());

    // check that all tiles are passable by default and of the Empty type
    for (int y = 0; y < map.GetHeight(); ++y)
    {
        for (int x = 0; x < map.GetWidth(); ++x)
        {
            const Tile& t = map.GetTile(x, y);
            EXPECT_EQ(TileType::Empty, t.type);
            EXPECT_TRUE(t.walkable);
            EXPECT_TRUE(map.IsWalkable(x, y));
        }
    }
}

TEST(WorldTileMapTests, SetTileChangesTypeAndWalkability)
{
    TileMap map(3, 3);

    map.SetTile(1, 1, TileType::Wall, false);

    const Tile& t = map.GetTile(1, 1);
    EXPECT_EQ(TileType::Wall, t.type);
    EXPECT_FALSE(t.walkable);
    EXPECT_FALSE(map.IsWalkable(1, 1));
}

TEST(WorldTileMapTests, IsWalkableIsFalseOutOfBounds)
{
    TileMap map(2, 2);

    EXPECT_FALSE(map.IsWalkable(-1, 0));
    EXPECT_FALSE(map.IsWalkable(0, -1));
    EXPECT_FALSE(map.IsWalkable(2, 0));
    EXPECT_FALSE(map.IsWalkable(0, 2));
}

TEST(WorldTileMapTests, CreateRoomHasWallsOnBordersAndFloorInside)
{
    TileMap room = TileMap::CreateRoom(5, 4);

    EXPECT_EQ(5, room.GetWidth());
    EXPECT_EQ(4, room.GetHeight());

    for (int y = 0; y < room.GetHeight(); ++y)
    {
        for (int x = 0; x < room.GetWidth(); ++x)
        {
            const Tile& t = room.GetTile(x, y);
            const bool isBorder =
                (x == 0 || y == 0 ||
                    x == room.GetWidth() - 1 ||
                    y == room.GetHeight() - 1);

            if (isBorder)
            {
                EXPECT_EQ(TileType::Wall, t.type) << "at (" << x << "," << y << ")";
                EXPECT_FALSE(t.walkable);
                EXPECT_FALSE(room.IsWalkable(x, y));
            }
            else
            {
                EXPECT_EQ(TileType::Empty, t.type) << "at (" << x << "," << y << ")";
                EXPECT_TRUE(t.walkable);
                EXPECT_TRUE(room.IsWalkable(x, y));
            }
        }
    }
}