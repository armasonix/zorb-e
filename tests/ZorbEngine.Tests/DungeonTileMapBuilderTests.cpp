#include "pch.h"
#include "World/TileMap.h"
#include "World/DungeonLayout.h"
#include "World/DungeonGenerator.h"
#include "gtest/gtest.h"
#include <vector>
#include <queue>
#include <utility>

using namespace Zorb::World;

namespace
{
    // tiny BFS helper for checking connectivity between two points
    bool IsReachable(const TileMap& map, int sx, int sy, int tx, int ty)
    {
        const int width = map.GetWidth();
        const int height = map.GetHeight();

        if (!map.IsWalkable(sx, sy) || !map.IsWalkable(tx, ty))
            return false;

        std::vector<bool> visited(static_cast<std::size_t>(width * height), false);
        auto index = [width](int x, int y)
            {
                return static_cast<std::size_t>(y * width + x);
            };

        std::queue<std::pair<int, int>> q;
        q.push({ sx, sy });
        visited[index(sx, sy)] = true;

        const int dx[4] = { -1, 1, 0, 0 };
        const int dy[4] = { 0, 0, -1, 1 };

        while (!q.empty())
        {
            auto [x, y] = q.front();
            q.pop();

            if (x == tx && y == ty)
                return true;

            for (int dir = 0; dir < 4; ++dir)
            {
                int nx = x + dx[dir];
                int ny = y + dy[dir];

                if (nx < 0 || ny < 0 || nx >= width || ny >= height)
                    continue;

                if (!map.IsWalkable(nx, ny))
                    continue;

                auto idx = index(nx, ny);
                if (visited[idx])
                    continue;

                visited[idx] = true;
                q.push({ nx, ny });
            }
        }

        return false;
    }
} // namespace

TEST(DungeonTileMapBuilderTests, BuildsTileMapWithLayoutSize)
{
    const int width = 40;
    const int height = 24;

    DungeonLayout layout(width, height);

    Room r{};
    r.id = static_cast<RoomId>(0);
    r.x = 10;
    r.y = 5;
    r.width = 8;
    r.height = 6;
    r.type = RoomType::Combat;

    layout.AddRoom(r);

    TileMap map = BuildTileMapFromLayout(layout);

    EXPECT_EQ(width, map.GetWidth());
    EXPECT_EQ(height, map.GetHeight());
}

TEST(DungeonTileMapBuilderTests, RoomAreaBecomesWalkableFloor)
{
    DungeonLayout layout(30, 20);

    Room r{};
    r.id = static_cast<RoomId>(0);
    r.x = 5;
    r.y = 4;
    r.width = 6;
    r.height = 5;
    r.type = RoomType::Combat;

    layout.AddRoom(r);

    TileMap map = BuildTileMapFromLayout(layout);

    // all tiles inside the room must be walkable and not a wall
    for (int y = r.y; y < r.y + r.height; ++y)
    {
        for (int x = r.x; x < r.x + r.width; ++x)
        {
            const Tile& t = map.GetTile(x, y);
            EXPECT_TRUE(t.walkable) << "Expected walkable tile at (" << x << "," << y << ")";
            EXPECT_NE(TileType::Wall, t.type) << "Room interior should not be a wall at (" << x << "," << y << ")";
        }
    }
}

TEST(DungeonTileMapBuilderTests, CorridorConnectsRoomsByWalkablePath)
{
    const int width = 40;
    const int height = 20;

    DungeonLayout layout(width, height);

    Room r1{};
    r1.id = static_cast<RoomId>(0);
    r1.x = 5;
    r1.y = 5;
    r1.width = 6;
    r1.height = 4;
    r1.type = RoomType::Start;
    layout.AddRoom(r1);

    Room r2{};
    r2.id = static_cast<RoomId>(1);
    r2.x = 20;
    r2.y = 8;
    r2.width = 6;
    r2.height = 4;
    r2.type = RoomType::Exit;
    layout.AddRoom(r2);

    layout.AddCorridor(r1.id, r2.id);

    TileMap map = BuildTileMapFromLayout(layout);

    // room centers(by integer center)
    int r1cx = r1.x + r1.width / 2;
    int r1cy = r1.y + r1.height / 2;
    int r2cx = r2.x + r2.width / 2;
    int r2cy = r2.y + r2.height / 2;

    EXPECT_TRUE(IsReachable(map, r1cx, r1cy, r2cx, r2cy))
        << "Rooms should be connected by a walkable corridor path";

    // corridor center leaves room 1 at x = r1.x + r1.width, still on the horizontal run
    const int corridorX = r1.x + r1.width;
    EXPECT_TRUE(map.IsWalkable(corridorX, r1cy));
    EXPECT_TRUE(map.IsWalkable(corridorX, r1cy - 1));
    EXPECT_TRUE(map.IsWalkable(corridorX, r1cy + 1));
}