#pragma once
#include <cstdint>
#include <vector>

namespace Zorb::Gameplay
{
    // mission/location descriptor used by hub and raid config
    struct MissionDescriptor
    {
        int         id = 0;        // stable id
        const char* name = nullptr; // location titles
    };

    // logical mission id for default list
    enum class MissionId : int
    {
        CityStreets = 0,
        ForestOutskirts = 1,
        AbandonedWarehouse = 2
    };

    // parameters dungeon generation for a chosen mission
    struct DungeonRoutingParams
    {
        int mapWidth = 0;
        int mapHeight = 0;
        int minRooms = 3;
        int maxRooms = 5;
        int minRoomSize = 4;
        int maxRoomSize = 8;
        float floorR = 0.2f;
        float floorG = 0.55f;
        float floorB = 0.2f;
        float wallR = 0.45f;
        float wallG = 0.12f;
        float wallB = 0.12f;
        std::uint32_t seedSalt = 0;
    };

    // build default mission list shown in hub
    void BuildDefaultMissionList(std::vector<MissionDescriptor>& outMissions);

    // return generation parameters map size... for mission
    // unknown ids fall back to City Streets
    DungeonRoutingParams GetDungeonRoutingParams(const MissionDescriptor& mission);

    // mixes a run level seed with mission so each location layout differs
    std::uint32_t MixMissionLevelSeed(std::uint32_t levelSeed, int missionId) noexcept;
}