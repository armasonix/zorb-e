#pragma once
#include "Components.h"
#include "ECS/Entity.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    // computes effective melee damage for a weapon attack, using
    // base damage from weapon/system
    // RPG attributes / progression / perks with RpgDerivedStats
    // equippedWeapon bonusDamage and damageMultiplier
    // attackPower = RpgDerivedStats::attackPower
    // dmg = baseDamage + attackPower * 0.5 + weapon.bonusDamage
    // dmg *= weapon.damageMultiplier dmg is clamped to [1, 10000] and rounded to nearest int  
    int ComputeRpgWeaponDamage(int baseDamage,
        const RpgAttributes& attrs,
        const RpgProgression& prog,
        const OwnedPerks& perks,
        const EquippedWeapon& weapon) noexcept;

    // helper pulls RPG components from Registry
    // if required components are missing returns baseDamage
    int ComputeRpgWeaponDamageFromRegistry(Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId attackerId,
        int baseDamage) noexcept;
}