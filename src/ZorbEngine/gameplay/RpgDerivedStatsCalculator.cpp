#include "pch.h"
#include "RpgDerivedStatsCalculator.h"

namespace Zorb::Gameplay
{
    RpgDerivedStats ComputeDerivedStats(const RpgAttributes& attrsIn,
        const RpgProgression& progIn,
        const OwnedPerks& perks) noexcept
    {
        // work with local copies to apply Clamp/Normalize safely
        RpgAttributes   attrs = attrsIn;
        RpgProgression  prog = progIn;

        attrs.Clamp();
        prog.Normalize();

        RpgDerivedStats out{};

        int level = prog.level;
        if (level < 1)
            level = 1;

        // Attack power
        // base 5 + STR*2 + level
        int attack = 5 + attrs.strength * 2 + level;

        // BrutalStrikes: additional scaling with level
        if (perks.HasPerk(PerkId::BrutalStrikes))
        {
            attack += level * 2;
        }

        if (attack < 0)
            attack = 0;

        out.attackPower = attack;

        // Carry capacity
        // base 10 + STR*2 + CON
        int carry = 10 + attrs.strength * 2 + attrs.constitution;

        if (perks.HasPerk(PerkId::StrongBack))
        {
            carry += 10;
        }

        if (carry < 0)
            carry = 0;

        out.carryCapacity = carry;

        // Crit chance
        const float dexDelta = static_cast<float>(attrs.dexterity - 5);
        const float luckDelta = static_cast<float>(attrs.luck - 5);

        // base 5% + 1% per DEX above 5 + 0.5% per LUCK above 5
        float critChance = 0.05f
            + dexDelta * 0.01f
            + luckDelta * 0.005f;

        if (perks.HasPerk(PerkId::DeadlyPrecision))
        {
            critChance += 0.10f; // +10%
        }

        if (critChance < 0.0f)  critChance = 0.0f;
        if (critChance > 0.75f) critChance = 0.75f;

        out.critChance = critChance;

        // Evasion chance
        float evasion = dexDelta * 0.01f
            + luckDelta * 0.005f;

        if (perks.HasPerk(PerkId::QuickReflexes))
        {
            evasion += 0.10f; // +10%
        }

        if (evasion < 0.0f)  evasion = 0.0f;
        if (evasion > 0.60f) evasion = 0.60f;

        out.evasionChance = evasion;

        // Crit multiplier
        float critMult = 1.5f; // base

        if (perks.HasPerk(PerkId::DeadlyPrecision))
        {
            critMult += 0.25f;
        }

        if (perks.HasPerk(PerkId::BrutalStrikes))
        {
            critMult += 0.10f;
        }

        if (critMult < 1.0f) critMult = 1.0f;
        if (critMult > 3.0f) critMult = 3.0f;

        out.critMultiplier = critMult;

        return out;
    }
}