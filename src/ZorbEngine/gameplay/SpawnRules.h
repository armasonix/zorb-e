#pragma once
#include "Components.h"

namespace Zorb::Gameplay
{
    // high-level spawn policies for dungeon run
    // data/config layer no direct coupling to DungeonLayout/TileMap

    struct PlayerSpawnRule
    {
        bool preferDedicatedStartRoom = true;

        // if no dedicated start room is present allow any reasonable room as fallback
        bool fallbackToAnyRoom = true;
    };

    // Enemy spawn rules
    struct EnemySpawnRule
    {
        // base number of enemies per room when dangerTier = 0
        int baseEnemiesPerRoom = 1;

        // additional enemies for each dangerTier step
        int extraPerDangerTier = 1;

        // allowed range of spawn tiers
        EnemySpawnTier minTier = EnemySpawnTier::Easy;
        EnemySpawnTier maxTier = EnemySpawnTier::Hard;

        // linear dependence on dangerTier
        // dangerTier <= 0 treated as 0 without neg values
        [[nodiscard]] int ComputeEnemyCountForDanger(int dangerTier) const noexcept
        {
            if (dangerTier <= 0)
                return baseEnemiesPerRoom;

            return baseEnemiesPerRoom + extraPerDangerTier * dangerTier;
        }

        // clamping of shooting range into the allowed range
        [[nodiscard]] EnemySpawnTier ClampTier(EnemySpawnTier tier) const noexcept
        {
            const int t = static_cast<int>(tier);
            const int minT = static_cast<int>(minTier);
            const int maxT = static_cast<int>(maxTier);

            if (t < minT)
                return minTier;
            if (t > maxT)
                return maxTier;
            return tier;
        }
    };

    // Loot spawn rules
    struct LootSpawnRule
    {
        // base amount of loot per room when lootTier = 0
        int baseLootPerRoom = 1;

        // additional items for each lootTier step
        int extraPerLootTier = 1;

        [[nodiscard]] int ComputeLootCountForTier(int lootTier) const noexcept
        {
            if (lootTier <= 0)
                return baseLootPerRoom;

            return baseLootPerRoom + extraPerLootTier * lootTier;
        }
    };

    // Aggregate rules
    struct SpawnRules
    {
        PlayerSpawnRule player;
        EnemySpawnRule  enemies;
        LootSpawnRule   loot;

        [[nodiscard]] static SpawnRules CreateDefault() noexcept
        {
            return SpawnRules{};
        }
    };
}