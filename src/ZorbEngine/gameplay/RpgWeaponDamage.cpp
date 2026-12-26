#include "pch.h"
#include "RpgWeaponDamage.h"
#include "RpgDerivedStatsCalculator.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    int ComputeRpgWeaponDamage(int baseDamage,
        const RpgAttributes& attrsIn,
        const RpgProgression& progIn,
        const OwnedPerks& perks,
        const EquippedWeapon& weapon) noexcept
    {
        // RpgDerivedStatsCalculator will automatically perform Clamp/Normalize on copies
        RpgDerivedStats stats = ComputeDerivedStats(attrsIn, progIn, perks);

        float dmg = static_cast<float>(baseDamage);

        // contribution from attackPower
        dmg += static_cast<float>(stats.attackPower) * 0.5f;

        // weapon modifiers
        dmg += static_cast<float>(weapon.bonusDamage);
        dmg *= weapon.damageMultiplier;

        if (dmg < 1.0f)
            dmg = 1.0f;
        if (dmg > 10000.0f)
            dmg = 10000.0f;

        return static_cast<int>(dmg + 0.5f);
    }

    int ComputeRpgWeaponDamageFromRegistry(Registry& registry,
        EntityId attackerId,
        int baseDamage) noexcept
    {
        auto* weapon = registry.GetComponent<EquippedWeapon>(attackerId);
        auto* attrs = registry.GetComponent<RpgAttributes>(attackerId);
        auto* prog = registry.GetComponent<RpgProgression>(attackerId);
        auto* perks = registry.GetComponent<OwnedPerks>(attackerId);

        // I. no RPG, no weapons pure baseDamage
        if (!weapon && !attrs && !prog && !perks)
            return baseDamage;

        // II. full RPG set + weapons full-fledged RPG formula
        if (weapon && attrs && prog && perks)
        {
            return ComputeRpgWeaponDamage(baseDamage,
                *attrs,
                *prog,
                *perks,
                *weapon);
        }

        // keep weapon-only behavior of PlayerAttackSystem
        if (weapon && (!attrs || !prog || !perks))
        {
            float scaled = static_cast<float>(baseDamage) * weapon->damageMultiplier;
            int   scaledInt = static_cast<int>(scaled);

            int finalDamage = scaledInt + weapon->bonusDamage;
            if (finalDamage < 0)
                finalDamage = 0;

            return finalDamage;
        }
        return baseDamage;
    }
}