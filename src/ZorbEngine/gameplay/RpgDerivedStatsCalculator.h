#pragma once
#include "Components.h"

namespace Zorb::Gameplay
{
    // calculates RpgDerivedStats from attributes, progression and owned perks
    // AttackPower base 5 + STR * 2 + level + BrutalStrikes bonus (level * 2)
    // CarryCapacity base 10 + STR * 2 + CON + StrongBack bonus (+10)
    // CritChance base 5% + (DEX - 5) * 1% + (LUCK - 5) * 0.5% + DeadlyPrecision (+10%)
    // clamped to [0.0, 0.75]
    // EvasionChance base 0% + (DEX - 5) * 1% + (LUCK - 5) * 0.5% + QuickReflexes (+10%)
    // clamped to [0.0, 0.60]
    // CritMultiplier base 1.5, +0.25 from DeadlyPrecision, +0.10 from BrutalStrikes
    // clamped to [1.0, 3.0]
    RpgDerivedStats ComputeDerivedStats(const RpgAttributes& attrs,
        const RpgProgression& prog,
        const OwnedPerks& perks) noexcept;
}