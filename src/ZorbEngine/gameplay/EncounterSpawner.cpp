#include "pch.h"
#include "EncounterSpawner.h"
#include <algorithm>
#include <random>

namespace Zorb::Gameplay
{
    using Zorb::World::DungeonLayout;
    using Zorb::World::Room;
    using Zorb::World::RoomType;
    using Zorb::World::SpawnPoint;
    using Zorb::World::RoomId;

    namespace
    {
        int ComputeEnemyCountForRoom(const Room& room, const EncounterDefinition& def) noexcept
        {
            if (def.maxEnemies <= 0)
                return 0;

            // scaling: dangerTier directly increases enemy count
            int base = def.minEnemies + std::max(0, room.dangerTier);
            if (base < def.minEnemies)
                base = def.minEnemies;
            if (base > def.maxEnemies)
                base = def.maxEnemies;
            return base;
        }
    } // namespace

    std::vector<EncounterPlacement> EncounterSpawner::GeneratePlacements(
        const DungeonLayout& layout,
        std::uint32_t           seed,
        const EncounterDefinition& patrolTemplate)
    {
        std::vector<EncounterPlacement> result;

        const auto& rooms = layout.GetRooms();
        if (rooms.empty())
            return result;

        // RNG based on seed and stable room order
        std::minstd_rand rng(seed);

        for (const Room& room : rooms)
        {
            if (room.type == RoomType::Start || room.type == RoomType::Exit)
                continue;

            int enemyCount = ComputeEnemyCountForRoom(room, patrolTemplate);
            if (enemyCount <= 0)
                continue;

            // guard against degenerate tiny rooms
            if (room.width <= 0 || room.height <= 0)
                continue;

            EncounterPlacement enc;
            enc.kind = patrolTemplate.kind;
            enc.roomId = room.id;
            enc.enemySpawns.reserve(static_cast<std::size_t>(enemyCount));

            // center of the room in tile coordinates
            const int cx = room.x + room.width / 2;
            const int cy = room.y + room.height / 2;

            // uniform distribution over room interior
            std::uniform_int_distribution<int> distX(room.x, room.x + room.width - 1);
            std::uniform_int_distribution<int> distY(room.y, room.y + room.height - 1);

            // keep positions unique within the room to avoid stacked enemies
            for (int i = 0; i < enemyCount; ++i)
            {
                // rejection sampling until find a free tile or exhaust a small number of attempts
                bool placed = false;
                for (int attempt = 0; attempt < 8 && !placed; ++attempt)
                {
                    int ex = distX(rng);
                    int ey = distY(rng);

                    // forbid spawning exactly on the room center to keep it free for future spawn points
                    if (ex == cx && ey == cy)
                        continue;

                    bool occupied = false;
                    for (const auto& existing : enc.enemySpawns)
                    {
                        if (existing.x == ex && existing.y == ey)
                        {
                            occupied = true;
                            break;
                        }
                    }

                    if (!occupied)
                    {
                        enc.enemySpawns.push_back(SpawnPoint{ ex, ey });
                        placed = true;
                    }
                }

                // if failed to place distinct tiles, stop early
                if (!placed)
                    break;
            }

            // only keep encounters that have at least one valid enemy spawn
            if (!enc.enemySpawns.empty())
            {
                result.push_back(std::move(enc));
            }
        }

        return result;
    }
}