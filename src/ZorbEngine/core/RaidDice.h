#pragma once

namespace Zorb::Core
{
    // result of a single 2d20 roll for a raid
    struct RaidDiceRoll
    {
        int d1 = 1;       // first d20, [1..20]
        int d2 = 1;       // second d20, [1..20]
        int rawTotal = 2; // d1 + d2, nominal [2..40]
    };

    // scenario tier effective dice total
    enum class RaidScenarioTier
    {
        Catastrophic,
        Hard,
        Normal,
        Favorable,
        Jackpot
    };

    // maps an integer total (nominal 2..40) into a scenario tier
    // values below 2 are treated as 2, values above 40 as 40.
    RaidScenarioTier MapTotalToScenario(int total) noexcept;

    // map a roll to a tier with rawTotal
    inline RaidScenarioTier MapRollToScenario(const RaidDiceRoll& roll) noexcept
    {
        return MapTotalToScenario(roll.rawTotal);
    }
}