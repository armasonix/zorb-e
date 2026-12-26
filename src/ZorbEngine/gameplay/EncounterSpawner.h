#pragma once
#include <vector>
#include <cstdint>
#include "World/DungeonLayout.h"
#include "World/SpawnPoints.h"

namespace Zorb::Gameplay
{
    enum class EncounterKind
    {
        PatrolGroup,
        Ambush,
        MiniBoss
    };

    // static definition of how many enemies, which kind
    struct EncounterDefinition
    {
        EncounterKind kind = EncounterKind::PatrolGroup;

        int minEnemies = 0;
        int maxEnemies = 0;

        // factory for a simple patrol-group
        static EncounterDefinition MakeDefaultPatrolGroup() noexcept
        {
            EncounterDefinition def;
            def.kind = EncounterKind::PatrolGroup;
            def.minEnemies = 2;
            def.maxEnemies = 4;
            return def;
        }
    };

    // placement of one encounter instance in the world
    // which room it belongs to which tiles enemies should spawn on
    struct EncounterPlacement
    {
        EncounterKind kind = EncounterKind::PatrolGroup;
        Zorb::World::RoomId roomId = 0;
        std::vector<Zorb::World::SpawnPoint> enemySpawns;
    };

    // EncounterSpawner
    // uses a DungeonLayout and an explicit seed rooms and enemy spawn tiles for encounters
    class EncounterSpawner
    {
    public:
        // pure function given layout and seed, produces deterministic encounter placements for layout
        static std::vector<EncounterPlacement> GeneratePlacements(
            const Zorb::World::DungeonLayout& layout,
            std::uint32_t                      seed,
            const EncounterDefinition& patrolTemplate = EncounterDefinition::MakeDefaultPatrolGroup());
    };
}