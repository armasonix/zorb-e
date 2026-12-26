#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/RpgWeaponDamage.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(RpgWeaponDamageTests, PureCalculatorUsesAttackPowerAndWeaponModifiers)
{
    RpgAttributes attrs{};
    attrs.strength = 10;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;

    RpgProgression prog{};
    prog.level = 3;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    prog.attributePoints = 0;
    prog.perkPoints = 0;

    OwnedPerks perks{};
    perks.AddPerk(PerkId::BrutalStrikes); // enhances attackPower

    EquippedWeapon weapon{};
    weapon.bonusDamage = 2;
    weapon.damageMultiplier = 1.5f;

    const int baseDamage = 5;

    int dmg = ComputeRpgWeaponDamage(baseDamage, attrs, prog, perks, weapon);

    // RpgDerivedStats:
    // attackPower = 5 + STR*2 + level + (BrutalStrikes ? level*2 : 0)
    //             = 5 + 20 + 3 + 6 = 34
    // damage formula:
    // dmg = baseDamage + attackPower * 0.5 + weapon.bonusDamage then * weapon.damageMultiplier
    // dmg = 5 + 34*0.5 + 2 = 5 + 17 + 2 = 24
    // 24 * 1.5 = 36
    EXPECT_EQ(36, dmg);
}

TEST(RpgWeaponDamageTests, PureCalculatorHasMinimumDamageOfOne)
{
    RpgAttributes attrs{};
    attrs.strength = 1;
    attrs.dexterity = 1;
    attrs.intellect = 1;
    attrs.constitution = 1;
    attrs.luck = 1;

    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);
    prog.attributePoints = 0;
    prog.perkPoints = 0;

    OwnedPerks perks{}; // without perks

    EquippedWeapon weapon{};
    weapon.bonusDamage = -100;
    weapon.damageMultiplier = 1.0f;

    const int baseDamage = 0;

    int dmg = ComputeRpgWeaponDamage(baseDamage, attrs, prog, perks, weapon);

    // due to the -100 bonus before clamping, the value will go into minus,
    // but result must be at least 1.
    EXPECT_EQ(1, dmg);
}

TEST(RpgWeaponDamageTests, RegistryHelperFallsBackToBaseDamageIfMissingComponents)
{
    Registry registry;

    EntityId attacker = registry.CreateEntity();
    // no RPG components/weapons

    const int baseDamage = 7;
    int dmg = ComputeRpgWeaponDamageFromRegistry(registry, attacker, baseDamage);

    EXPECT_EQ(baseDamage, dmg);
}

TEST(RpgWeaponDamageTests, RegistryHelperUsesRpgComponentsWhenPresent)
{
    Registry registry;

    EntityId attacker = registry.CreateEntity();

    RpgAttributes attrs{};
    attrs.strength = 10;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;
    registry.AddComponent<RpgAttributes>(attacker, attrs);

    RpgProgression prog{};
    prog.level = 3;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    prog.attributePoints = 0;
    prog.perkPoints = 0;
    registry.AddComponent<RpgProgression>(attacker, prog);

    OwnedPerks perks{};
    perks.AddPerk(PerkId::BrutalStrikes);
    registry.AddComponent<OwnedPerks>(attacker, perks);

    EquippedWeapon weapon{};
    weapon.bonusDamage = 2;
    weapon.damageMultiplier = 1.5f;
    registry.AddComponent<EquippedWeapon>(attacker, weapon);

    const int baseDamage = 5;

    int dmg = ComputeRpgWeaponDamageFromRegistry(registry, attacker, baseDamage);

    // expect the same result as in the first test 36
    EXPECT_EQ(36, dmg);
}