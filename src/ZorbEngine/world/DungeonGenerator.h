#pragma once
#include "DungeonLayout.h"
#include "TileMap.h"
#include <cstdint>

namespace Zorb::World
{
    class TileMap; // fwd-dec

    struct DungeonGeneratorConfig
    {
        int minRooms = 3;
        int maxRooms = 5;
        int minRoomSize = 4;
        int maxRoomSize = 8;
        int borderMargin = 2;

        bool IsValid() const noexcept
        {
            if (minRooms <= 0) return false;
            if (maxRooms < minRooms) return false;
            if (minRoomSize <= 0) return false;
            if (maxRoomSize < minRoomSize) return false;
            return true;
        }
    };

    // builds TileMap from logical DungeonLayout
    TileMap BuildTileMapFromLayout(const DungeonLayout& layout);

    // top-level helper full dungeon generation pipeline
    // layout generation + tile map building
    TileMap GenerateDungeon(int width, int height);

    // simple deterministic room + corridor generator for high-level layout
    class DungeonGenerator
    {
    public:
        explicit DungeonGenerator(DungeonGeneratorConfig config = {});

        // generates dungeon layout for grid of size width x height
        // seed is accepted for future randomness currently generation is deterministic
        DungeonLayout Generate(int width, int height, std::uint32_t seed);

    private:
        DungeonGeneratorConfig m_config;
    };
}