#include "pch.h"
#include "World/DungeonLayout.h"
#include "Gameplay/EncounterSpawner.h"
#include "core/RunMetadata.h"
#include "gtest/gtest.h"

using namespace Zorb::World;
using namespace Zorb::Gameplay;
using Zorb::Core::RunMetadata;

namespace
{
    DungeonLayout MakeSimpleThreeRoomLayout()
    {
        DungeonLayout layout(40, 24);

        Room start{};
        start.id = 0;
        start.x = 2;
        start.y = 8;
        start.width = 6;
        start.height = 4;
        start.type = RoomType::Start;
        start.dangerTier = 0;
        start.lootTier = 0;
        layout.AddRoom(start);

        Room combat{};
        combat.id = 1;
        combat.x = 14;
        combat.y = 6;
        combat.width = 8;
        combat.height = 6;
        combat.type = RoomType::Combat;
        combat.dangerTier = 1;
        combat.lootTier = 1;
        layout.AddRoom(combat);

        Room exit{};
        exit.id = 2;
        exit.x = 28;
        exit.y = 10;
        exit.width = 6;
        exit.height = 4;
        exit.type = RoomType::Exit;
        exit.dangerTier = 2;
        exit.lootTier = 2;
        layout.AddRoom(exit);

        // simple chain, like in the generator: Start-Combat-Exit
        layout.AddCorridor(start.id, combat.id);
        layout.AddCorridor(combat.id, exit.id);

        return layout;
    }
}

TEST(EncounterSpawnerTests, SameSeedAndLayoutProduceIdenticalPlacements)
{
    DungeonLayout layout = MakeSimpleThreeRoomLayout();

    RunMetadata metaA(1, 123u);
    RunMetadata metaB(1, 123u);

    // level seed as a base for EncounterSpawner so that the seed is tied to the run
    std::uint32_t seedA = metaA.GetLevelSeed(1);
    std::uint32_t seedB = metaB.GetLevelSeed(1);

    auto placementsA = EncounterSpawner::GeneratePlacements(layout, seedA);
    auto placementsB = EncounterSpawner::GeneratePlacements(layout, seedB);

    ASSERT_EQ(placementsA.size(), placementsB.size());

    for (std::size_t i = 0; i < placementsA.size(); ++i)
    {
        const auto& ea = placementsA[i];
        const auto& eb = placementsB[i];

        EXPECT_EQ(ea.kind, eb.kind);
        EXPECT_EQ(ea.roomId, eb.roomId);
        ASSERT_EQ(ea.enemySpawns.size(), eb.enemySpawns.size());

        for (std::size_t j = 0; j < ea.enemySpawns.size(); ++j)
        {
            EXPECT_EQ(ea.enemySpawns[j].x, eb.enemySpawns[j].x);
            EXPECT_EQ(ea.enemySpawns[j].y, eb.enemySpawns[j].y);
        }
    }
}

TEST(EncounterSpawnerTests, DifferentSeedsLikelyChangePlacements)
{
    DungeonLayout layout = MakeSimpleThreeRoomLayout();

    RunMetadata metaA(1, 123u);
    RunMetadata metaB(1, 456u);

    std::uint32_t seedA = metaA.GetLevelSeed(1);
    std::uint32_t seedB = metaB.GetLevelSeed(1);

    auto placementsA = EncounterSpawner::GeneratePlacements(layout, seedA);
    auto placementsB = EncounterSpawner::GeneratePlacements(layout, seedB);

    // determinism has already been verified; it is enough here that with other seeds
    // for same layout, either the rooms or the positions will often differ
    if (placementsA.size() == placementsB.size() && !placementsA.empty())
    {
        bool anyDifference = false;

        for (std::size_t i = 0; i < placementsA.size(); ++i)
        {
            const auto& ea = placementsA[i];
            const auto& eb = placementsB[i];

            if (ea.roomId != eb.roomId || ea.kind != eb.kind ||
                ea.enemySpawns.size() != eb.enemySpawns.size())
            {
                anyDifference = true;
                break;
            }

            for (std::size_t j = 0; j < ea.enemySpawns.size(); ++j)
            {
                if (ea.enemySpawns[j].x != eb.enemySpawns[j].x ||
                    ea.enemySpawns[j].y != eb.enemySpawns[j].y)
                {
                    anyDifference = true;
                    break;
                }
            }

            if (anyDifference)
                break;
        }

        EXPECT_TRUE(anyDifference);
    }
    // if EncounterSpawner decides not to spawn anything at all empty vectors,
    // test will still be valid not require differences in this case
}

TEST(EncounterSpawnerTests, EnemySpawnsStayInsideRoomBoundsAndSkipStartExitRooms)
{
    DungeonLayout layout = MakeSimpleThreeRoomLayout();

    RunMetadata meta(1, 999u);
    std::uint32_t seed = meta.GetLevelSeed(1);

    auto placements = EncounterSpawner::GeneratePlacements(layout, seed);

    for (const auto& enc : placements)
    {
        const Room* room = layout.GetRoomById(enc.roomId);
        ASSERT_NE(nullptr, room);

        // spawn only PatrolGroup in combat rooms
        EXPECT_NE(RoomType::Start, room->type);
        EXPECT_NE(RoomType::Exit, room->type);

        for (const auto& sp : enc.enemySpawns)
        {
            EXPECT_GE(sp.x, room->x);
            EXPECT_LT(sp.x, room->x + room->width);
            EXPECT_GE(sp.y, room->y);
            EXPECT_LT(sp.y, room->y + room->height);
        }
    }
}