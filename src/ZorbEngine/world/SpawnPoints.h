#pragma once
#include <vector>
#include <cstddef>

namespace Zorb::World
{
    class TileMap;

    struct SpawnPoint
    {
        int x = 0;
        int y = 0;
    };

    struct SpawnPoints
    {
        // player coords
        int playerX = 0;
        int playerY = 0;

        // list of enemy spawn points
        std::vector<SpawnPoint> enemySpawns;

        // creates set of default spawn points for given map
        // requires at least 3x3 tiles otherwise throws std::invalid_argument
        static SpawnPoints CreateDefault(const TileMap& map);
    };
}