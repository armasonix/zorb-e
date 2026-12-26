#include "pch.h"
#include "World/DungeonLayout.h"
#include "World/DungeonGenerator.h"
#include "gtest/gtest.h"

#include <unordered_set>
#include <queue>

using namespace Zorb::World;

namespace
{
    bool IsConnected(const DungeonLayout& layout)
    {
        const auto& rooms = layout.GetRooms();
        if (rooms.empty())
            return true;

        std::unordered_set<RoomId> visited;
        std::queue<RoomId> q;

        RoomId start = rooms.front().id;
        visited.insert(start);
        q.push(start);

        while (!q.empty())
        {
            RoomId current = q.front();
            q.pop();

            for (RoomId neighbor : layout.GetNeighbors(current))
            {
                if (visited.insert(neighbor).second)
                {
                    q.push(neighbor);
                }
            }
        }

        return visited.size() == rooms.size();
    }
}

TEST(WorldDungeonGeneratorTests, GenerateCreatesRoomsWithinBounds)
{
    DungeonGeneratorConfig cfg;
    cfg.minRooms = 3;
    cfg.maxRooms = 3;
    cfg.minRoomSize = 4;
    cfg.maxRoomSize = 8;

    DungeonGenerator gen(cfg);

    const int width = 40;
    const int height = 24;

    DungeonLayout layout = gen.Generate(width, height, 42u);

    EXPECT_EQ(width, layout.GetWidth());
    EXPECT_EQ(height, layout.GetHeight());

    const auto& rooms = layout.GetRooms();
    ASSERT_FALSE(rooms.empty());
    EXPECT_GE(rooms.size(), static_cast<std::size_t>(cfg.minRooms));
    EXPECT_LE(rooms.size(), static_cast<std::size_t>(cfg.maxRooms));

    for (const Room& r : rooms)
    {
        EXPECT_GE(r.x, 0);
        EXPECT_GE(r.y, 0);
        EXPECT_GT(r.width, 0);
        EXPECT_GT(r.height, 0);
        EXPECT_LE(r.x + r.width, layout.GetWidth());
        EXPECT_LE(r.y + r.height, layout.GetHeight());
    }
}

TEST(WorldDungeonGeneratorTests, RoomsAreConnectedByCorridors)
{
    DungeonGeneratorConfig cfg;
    cfg.minRooms = 4;
    cfg.maxRooms = 4;
    cfg.minRoomSize = 4;
    cfg.maxRoomSize = 6;

    DungeonGenerator gen(cfg);

    DungeonLayout layout = gen.Generate(40, 24, 123u);

    const auto& rooms = layout.GetRooms();
    ASSERT_GE(rooms.size(), 2u);

    EXPECT_TRUE(IsConnected(layout));
}

TEST(WorldDungeonGeneratorTests, SameSeedProducesDeterministicLayout)
{
    DungeonGeneratorConfig cfg;
    cfg.minRooms = 3;
    cfg.maxRooms = 5;
    cfg.minRoomSize = 4;
    cfg.maxRoomSize = 6;

    DungeonGenerator gen(cfg);

    DungeonLayout a = gen.Generate(40, 24, 777u);
    DungeonLayout b = gen.Generate(40, 24, 777u);

    const auto& ra = a.GetRooms();
    const auto& rb = b.GetRooms();
    const auto& ca = a.GetCorridors();
    const auto& cb = b.GetCorridors();

    ASSERT_EQ(ra.size(), rb.size());
    ASSERT_EQ(ca.size(), cb.size());

    for (std::size_t i = 0; i < ra.size(); ++i)
    {
        EXPECT_EQ(ra[i].id, rb[i].id);
        EXPECT_EQ(ra[i].x, rb[i].x);
        EXPECT_EQ(ra[i].y, rb[i].y);
        EXPECT_EQ(ra[i].width, rb[i].width);
        EXPECT_EQ(ra[i].height, rb[i].height);
        EXPECT_EQ(ra[i].type, rb[i].type);
    }

    for (std::size_t i = 0; i < ca.size(); ++i)
    {
        EXPECT_EQ(ca[i].a, cb[i].a);
        EXPECT_EQ(ca[i].b, cb[i].b);
    }
}

TEST(WorldDungeonGeneratorTests, RoomsAreScatteredAcrossTheMap)
{
    DungeonGeneratorConfig cfg;
    cfg.minRooms = 8;
    cfg.maxRooms = 8;
    cfg.minRoomSize = 4;
    cfg.maxRoomSize = 6;

    DungeonGenerator gen(cfg);
    DungeonLayout layout = gen.Generate(64, 48, 99u);

    const auto& rooms = layout.GetRooms();
    ASSERT_GE(rooms.size(), 4u);

    bool differentY = false;
    for (std::size_t i = 1; i < rooms.size(); ++i)
    {
        if (rooms[i].y != rooms[0].y)
            differentY = true;
    }
    EXPECT_TRUE(differentY);
}