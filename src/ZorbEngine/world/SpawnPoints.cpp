#include "pch.h"
#include "SpawnPoints.h"
#include "TileMap.h"

#include <stdexcept>

namespace Zorb::World
{
    SpawnPoints SpawnPoints::CreateDefault(const TileMap& map)
    {
        const int width = map.GetWidth();
        const int height = map.GetHeight();

        // minimal size is 3x3, otherwise there is no inner area
        if (width < 3 || height < 3)
        {
            throw std::invalid_argument("SpawnPoints::CreateDefault: map too small");
        }

        SpawnPoints result;

        // base point is center of map by tiles
        const int centerX = width / 2;
        const int centerY = height / 2;

        // CreateRoom is guaranteed to make interior tiles walkable
        int px = centerX;
        int py = centerY;

        if (!map.IsWalkable(px, py))
        {
            // example, try the next four cells in a cross
            const int offsets[4][2] = {
                {  1,  0 },
                { -1,  0 },
                {  0,  1 },
                {  0, -1 }
            };

            bool found = false;
            for (auto& off : offsets)
            {
                const int nx = px + off[0];
                const int ny = py + off[1];
                if (map.IsWalkable(nx, ny))
                {
                    px = nx;
                    py = ny;
                    found = true;
                    break;
                }
            }

            if (!found)
            {
                // if cant spawn anywhere at all consider the map invalid
                throw std::invalid_argument("SpawnPoints::CreateDefault: no walkable tile near center");
            }
        }

        result.playerX = px;
        result.playerY = py;

        // several enemies around player on adjacent tiles
        // check all positions through IsWalkable
        const SpawnPoint candidateOffsets[] = {
            { -2,  0 }, // left
            {  2,  0 }, // right
            {  0, -2 }, // top
            {  0,  2 }  // bottom
        };

        for (const auto& off : candidateOffsets)
        {
            const int ex = px + off.x;
            const int ey = py + off.y;

            if (map.IsWalkable(ex, ey))
            {
                result.enemySpawns.push_back(SpawnPoint{ ex, ey });
            }
        }

        return result;
    }
}