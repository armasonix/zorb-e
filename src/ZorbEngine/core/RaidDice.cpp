#include "pch.h"
#include "RaidDice.h"

namespace Zorb::Core
{
    RaidScenarioTier MapTotalToScenario(int total) noexcept
    {
        // clamp to [2, 40]
        if (total < 2)
            total = 2;
        else if (total > 40)
            total = 40;

        // 2-8   -> catastrophic
        // 9-16  -> hard
        // 17-24 -> normal
        // 25-32 -> favorable
        // 33-40 -> jackpot

        if (total <= 8)
            return RaidScenarioTier::Catastrophic;
        if (total <= 16)
            return RaidScenarioTier::Hard;
        if (total <= 24)
            return RaidScenarioTier::Normal;
        if (total <= 32)
            return RaidScenarioTier::Favorable;

        return RaidScenarioTier::Jackpot;
    }
}