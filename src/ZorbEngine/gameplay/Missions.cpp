#include "pch.h"
#include "Missions.h"

namespace Zorb::Gameplay
{
    namespace
    {
        MissionDescriptor MakeMission(MissionId id)
        {
            MissionDescriptor d{};
            d.id = static_cast<int>(id);

            switch (id)
            {
            case MissionId::CityStreets:
                d.name = "City Streets";
                break;

            case MissionId::ForestOutskirts:
                d.name = "Forest Outskirts";
                break;

            case MissionId::AbandonedWarehouse:
                d.name = "Abandoned Warehouse";
                break;
            }

            return d;
        }

        DungeonRoutingParams MakeRoutingFor(MissionId id)
        {
            DungeonRoutingParams p{};

            switch (id)
            {
            case MissionId::CityStreets:
                p.mapWidth = 96;
                p.mapHeight = 72;
                p.minRooms = 12;
                p.maxRooms = 18;
                p.minRoomSize = 5;
                p.maxRoomSize = 9;
                p.floorR = 0.42f;
                p.floorG = 0.44f;
                p.floorB = 0.48f;
                p.wallR = 0.22f;
                p.wallG = 0.24f;
                p.wallB = 0.30f;
                p.seedSalt = 0xC171u;
                break;

            case MissionId::ForestOutskirts:
                p.mapWidth = 120;
                p.mapHeight = 88;
                p.minRooms = 16;
                p.maxRooms = 24;
                p.minRoomSize = 4;
                p.maxRoomSize = 7;
                p.floorR = 0.16f;
                p.floorG = 0.42f;
                p.floorB = 0.18f;
                p.wallR = 0.10f;
                p.wallG = 0.24f;
                p.wallB = 0.10f;
                p.seedSalt = 0xF045u;
                break;

            case MissionId::AbandonedWarehouse:
                p.mapWidth = 88;
                p.mapHeight = 64;
                p.minRooms = 10;
                p.maxRooms = 15;
                p.minRoomSize = 7;
                p.maxRoomSize = 12;
                p.floorR = 0.40f;
                p.floorG = 0.30f;
                p.floorB = 0.16f;
                p.wallR = 0.28f;
                p.wallG = 0.18f;
                p.wallB = 0.12f;
                p.seedSalt = 0xA9E2u;
                break;
            }

            return p;
        }

        MissionId MissionIdFromInt(int id)
        {
            switch (id)
            {
            case 0:  return MissionId::CityStreets;
            case 1:  return MissionId::ForestOutskirts;
            case 2:  return MissionId::AbandonedWarehouse;
            default: return MissionId::CityStreets;
            }
        }
    }

    void BuildDefaultMissionList(std::vector<MissionDescriptor>& outMissions)
    {
        outMissions.clear();
        outMissions.reserve(3);

        outMissions.push_back(MakeMission(MissionId::CityStreets));
        outMissions.push_back(MakeMission(MissionId::ForestOutskirts));
        outMissions.push_back(MakeMission(MissionId::AbandonedWarehouse));
    }

    DungeonRoutingParams GetDungeonRoutingParams(const MissionDescriptor& mission)
    {
        MissionId id = MissionIdFromInt(mission.id);
        return MakeRoutingFor(id);
    }

    std::uint32_t MixMissionLevelSeed(std::uint32_t levelSeed, int missionId) noexcept
    {
        const DungeonRoutingParams params = GetDungeonRoutingParams(
            MissionDescriptor{ missionId, nullptr });
        std::uint32_t mixed = levelSeed ^ params.seedSalt;
        mixed ^= static_cast<std::uint32_t>(missionId) * 0x9E3779B9u;
        return mixed;
    }
}