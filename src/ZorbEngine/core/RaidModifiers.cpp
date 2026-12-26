#include "pch.h"
#include "RaidModifiers.h"

namespace Zorb::Core
{
    RaidModifiers MakeRaidModifiers(RaidScenarioTier tier) noexcept
    {
        switch (tier)
        {
        case RaidScenarioTier::Catastrophic:
            // very punishing: harder enemies, worse survival, less loot, worse quality.
            return RaidModifiers
            {
                1.5f, 
                1.5f,
                1.5f,
                0.5f,
               -0.5f,
                1.5f
            };

        case RaidScenarioTier::Hard:
            return RaidModifiers
            {
                1.2f,
                1.2f,
                1.2f,
                0.8f,
               -0.25f,
                1.2f
            };

        case RaidScenarioTier::Normal:
            // neutral: everything is x1, no quality bias
            return RaidModifiers
            {
                1.0f,
                1.0f,
                1.0f,
                1.0f,
                0.0f,
                1.0f
            };

        case RaidScenarioTier::Favorable:
            return RaidModifiers
            {
                0.8f,
                0.9f,
                0.9f,
                1.2f,
                0.25f,
                0.9f
            };

        case RaidScenarioTier::Jackpot:
            return RaidModifiers
            {
                0.6f,
                0.8f,
                0.8f,
                1.5f,
                0.5f,
                0.8f
            };

        default:
            // fallback to Normal behaviour
            return RaidModifiers{};
        }
    }
}