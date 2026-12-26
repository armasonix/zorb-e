#include "pch.h"
#include "Gameplay/Missions.h"
#include "World/DungeonGenerator.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(LocationSelectionAndRoutingTests, DefaultMissionListContainsThreeLocations)
{
    std::vector<MissionDescriptor> missions;
    BuildDefaultMissionList(missions);

    ASSERT_EQ(3u, missions.size());

    EXPECT_EQ(0, missions[0].id);
    EXPECT_STREQ("City Streets", missions[0].name);

    EXPECT_EQ(1, missions[1].id);
    EXPECT_STREQ("Forest Outskirts", missions[1].name);

    EXPECT_EQ(2, missions[2].id);
    EXPECT_STREQ("Abandoned Warehouse", missions[2].name);
}

TEST(LocationSelectionAndRoutingTests, DungeonRoutingParamsArePositiveAndDistinctPerMission)
{
    std::vector<MissionDescriptor> missions;
    BuildDefaultMissionList(missions);
    ASSERT_EQ(3u, missions.size());

    DungeonRoutingParams p0 = GetDungeonRoutingParams(missions[0]);
    DungeonRoutingParams p1 = GetDungeonRoutingParams(missions[1]);
    DungeonRoutingParams p2 = GetDungeonRoutingParams(missions[2]);

    // all sizes must be > 0
    EXPECT_GT(p0.mapWidth, 0);
    EXPECT_GT(p0.mapHeight, 0);
    EXPECT_GT(p1.mapWidth, 0);
    EXPECT_GT(p1.mapHeight, 0);
    EXPECT_GT(p2.mapWidth, 0);
    EXPECT_GT(p2.mapHeight, 0);

    // city Streets vs forest Outskirts
    EXPECT_FALSE(p0.mapWidth == p1.mapWidth &&
        p0.mapHeight == p1.mapHeight);

    // city Streets vs abandoned Warehouse
    EXPECT_FALSE(p0.mapWidth == p2.mapWidth &&
        p0.mapHeight == p2.mapHeight);

    // forest Outskirts vs abandoned Warehouse
    EXPECT_FALSE(p1.mapWidth == p2.mapWidth &&
        p1.mapHeight == p2.mapHeight);
}

TEST(LocationSelectionAndRoutingTests, UnknownMissionFallsBackToCityStreetsParams)
{
    MissionDescriptor unknown{};
    unknown.id = 999;
    unknown.name = "Unknown";

    MissionDescriptor city{};
    city.id = 0;
    city.name = "City Streets";

    DungeonRoutingParams pu = GetDungeonRoutingParams(unknown);
    DungeonRoutingParams pc = GetDungeonRoutingParams(city);

    EXPECT_EQ(pc.mapWidth, pu.mapWidth);
    EXPECT_EQ(pc.mapHeight, pu.mapHeight);
}

TEST(LocationSelectionAndRoutingTests, MissionsHaveDistinctPalettesAndRoomCounts)
{
    std::vector<MissionDescriptor> missions;
    BuildDefaultMissionList(missions);

    DungeonRoutingParams city = GetDungeonRoutingParams(missions[0]);
    DungeonRoutingParams forest = GetDungeonRoutingParams(missions[1]);
    DungeonRoutingParams warehouse = GetDungeonRoutingParams(missions[2]);

    EXPECT_NE(city.seedSalt, forest.seedSalt);
    EXPECT_NE(city.floorG, forest.floorG);
    EXPECT_NE(warehouse.maxRooms, forest.maxRooms);
    EXPECT_NE(MixMissionLevelSeed(100u, 0), MixMissionLevelSeed(100u, 1));
}

TEST(LocationSelectionAndRoutingTests, SameLevelSeedDifferentMissionsChangeLayout)
{
    Zorb::World::DungeonGeneratorConfig cfgA;
    Zorb::World::DungeonGeneratorConfig cfgB;
    DungeonRoutingParams city = GetDungeonRoutingParams(MissionDescriptor{ 0, "City Streets" });
    DungeonRoutingParams forest = GetDungeonRoutingParams(MissionDescriptor{ 1, "Forest Outskirts" });
    cfgA.minRooms = city.minRooms;
    cfgA.maxRooms = city.maxRooms;
    cfgB.minRooms = forest.minRooms;
    cfgB.maxRooms = forest.maxRooms;

    Zorb::World::DungeonGenerator genA(cfgA);
    Zorb::World::DungeonGenerator genB(cfgB);

    const std::uint32_t levelSeed = 4242u;
    auto layoutA = genA.Generate(city.mapWidth, city.mapHeight, MixMissionLevelSeed(levelSeed, 0));
    auto layoutB = genB.Generate(forest.mapWidth, forest.mapHeight, MixMissionLevelSeed(levelSeed, 1));

    EXPECT_NE(layoutA.GetWidth(), layoutB.GetWidth());
    EXPECT_NE(layoutA.GetRooms().size(), layoutB.GetRooms().size());
}