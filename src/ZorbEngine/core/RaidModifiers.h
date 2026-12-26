#pragma once
#include "RaidDice.h"

namespace Zorb::Core
{
    // raid-level modifiers from scenario tier
    struct RaidModifiers
    {
        // enemy side
        float enemyCountMul = 1.0f; // enemy count on average
        float enemyHpMul = 1.0f; // enemy health scale
        float enemyDamageMul = 1.0f; // enemy damage scale

        // loot side
        float lootQuantityMul = 1.0f; // amount of loot
        float lootQualityBias = 0.0f; // bias to high-tier loot

        // survival side
        float survivalDecayMul = 1.0f; // hunger/thirst/fatigue/temperature scale
    };

    // maps a scenario tier to RaidModifiers configuration
    RaidModifiers MakeRaidModifiers(RaidScenarioTier tier) noexcept;
}