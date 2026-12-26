#include "pch.h"
#include "World/DungeonLayout.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(WorldDungeonLayoutTests, NewLayoutHasGivenSizeAndNoRooms)
{
    DungeonLayout layout(50, 30);

    EXPECT_EQ(50, layout.GetWidth());
    EXPECT_EQ(30, layout.GetHeight());

    EXPECT_TRUE(layout.GetRooms().empty());
    EXPECT_TRUE(layout.GetCorridors().empty());
}

TEST(WorldDungeonLayoutTests, ConstructorRejectsNonPositiveSize)
{
    EXPECT_THROW(DungeonLayout(-1, 10), std::invalid_argument);
    EXPECT_THROW(DungeonLayout(10, 0), std::invalid_argument);
}

TEST(WorldDungeonLayoutTests, CanAddRoomsAndQueryById)
{
    DungeonLayout layout(100, 80);

    Room r1;
    r1.id = 1;
    r1.x = 10;
    r1.y = 5;
    r1.width = 8;
    r1.height = 6;
    r1.type = RoomType::Start;
    r1.dangerTier = 0;
    r1.lootTier = 1;
    r1.tags.push_back("start");

    Room r2;
    r2.id = 2;
    r2.x = 40;
    r2.y = 10;
    r2.width = 10;
    r2.height = 10;
    r2.type = RoomType::Exit;
    r2.dangerTier = 2;
    r2.lootTier = 3;
    r2.tags.push_back("exit");

    layout.AddRoom(r1);
    layout.AddRoom(r2);

    EXPECT_TRUE(layout.HasRoom(1));
    EXPECT_TRUE(layout.HasRoom(2));
    EXPECT_FALSE(layout.HasRoom(999));

    const Room* p1 = layout.GetRoomById(1);
    ASSERT_NE(nullptr, p1);
    EXPECT_EQ(RoomType::Start, p1->type);
    EXPECT_EQ(0, p1->dangerTier);
    EXPECT_EQ(1, p1->lootTier);
    ASSERT_EQ(1u, p1->tags.size());
    EXPECT_EQ(std::string("start"), p1->tags[0]);

    const Room* p2 = layout.GetRoomById(2);
    ASSERT_NE(nullptr, p2);
    EXPECT_EQ(RoomType::Exit, p2->type);
    EXPECT_EQ(2, p2->dangerTier);
    EXPECT_EQ(3, p2->lootTier);
}

TEST(WorldDungeonLayoutTests, GetRoomByIdReturnsNullForMissingId)
{
    DungeonLayout layout(30, 30);

    Room r;
    r.id = 42;
    layout.AddRoom(r);

    EXPECT_NE(nullptr, layout.GetRoomById(42));
    EXPECT_EQ(nullptr, layout.GetRoomById(7));
}

TEST(WorldDungeonLayoutTests, CorridorsDefineNeighbors)
{
    DungeonLayout layout(100, 100);

    Room r1; r1.id = 1;
    Room r2; r2.id = 2;
    Room r3; r3.id = 3;

    layout.AddRoom(r1);
    layout.AddRoom(r2);
    layout.AddRoom(r3);

    // corridors: 1-2, 2-3
    layout.AddCorridor(1, 2);
    layout.AddCorridor(2, 3);

    auto n1 = layout.GetNeighbors(1);
    auto n2 = layout.GetNeighbors(2);
    auto n3 = layout.GetNeighbors(3);

    ASSERT_EQ(1u, n1.size());
    EXPECT_EQ(2, n1[0]);

    ASSERT_EQ(2u, n2.size());
    // order is not strictly guaranteed, so check as a set
    EXPECT_TRUE((n2[0] == 1 && n2[1] == 3) ||
        (n2[0] == 3 && n2[1] == 1));

    ASSERT_EQ(1u, n3.size());
    EXPECT_EQ(2, n3[0]);
}