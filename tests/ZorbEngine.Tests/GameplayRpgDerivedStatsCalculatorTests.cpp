#include "pch.h"
#include "Gameplay/Components.h"
#include "Gameplay/RpgDerivedStatsCalculator.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(RpgDerivedStatsCalculatorTests, UsesBaseAttributesAndLevelWithoutPerks)
{
    RpgAttributes attrs{};
    attrs.strength = 5;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;

    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);
    prog.attributePoints = 0;
    prog.perkPoints = 0;

    OwnedPerks perks{};

    RpgDerivedStats stats = ComputeDerivedStats(attrs, prog, perks);

    // attackPower = 5 + STR*2 + level = 5 + 10 + 1 = 16
    EXPECT_EQ(16, stats.attackPower);

    // carryCapacity = 10 + STR*2 + CON = 10 + 10 + 5 = 25
    EXPECT_EQ(25, stats.carryCapacity);

    // critChance: base 5%, no modifiers
    EXPECT_NEAR(0.05f, stats.critChance, 1e-4f);

    // base crit multiplier
    EXPECT_NEAR(1.5f, stats.critMultiplier, 1e-4f);

    // no evasion from attributes in this neutral case
    EXPECT_NEAR(0.0f, stats.evasionChance, 1e-4f);
}

TEST(RpgDerivedStatsCalculatorTests, StrongBackIncreasesCarryCapacityOnly)
{
    RpgAttributes attrs{};
    attrs.strength = 5;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;

    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);

    OwnedPerks perks{};
    perks.AddPerk(PerkId::StrongBack);

    RpgDerivedStats stats = ComputeDerivedStats(attrs, prog, perks);

    // carryCapacity = base 25 + 10 from StrongBack = 35
    EXPECT_EQ(35, stats.carryCapacity);

    // other stats unchanged vs base case
    EXPECT_EQ(16, stats.attackPower);
    EXPECT_NEAR(0.05f, stats.critChance, 1e-4f);
    EXPECT_NEAR(1.5f, stats.critMultiplier, 1e-4f);
    EXPECT_NEAR(0.0f, stats.evasionChance, 1e-4f);
}

TEST(RpgDerivedStatsCalculatorTests, BrutalStrikesBoostsAttackAndCritMultiplier)
{
    RpgAttributes attrs{};
    attrs.strength = 10;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;

    RpgProgression prog{};
    prog.level = 3; // affects attack scaling with BrutalStrikes
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);

    OwnedPerks perks{};
    perks.AddPerk(PerkId::BrutalStrikes);

    RpgDerivedStats stats = ComputeDerivedStats(attrs, prog, perks);

    // attackPower = 5 + STR*2 + level + BrutalBonus(level*2)
    //            = 5 + 20 + 3 + 6 = 34
    EXPECT_EQ(34, stats.attackPower);

    // carryCapacity = 10 + STR*2 + CON = 10 + 20 + 5 = 35
    EXPECT_EQ(35, stats.carryCapacity);

    // crit multiplier: 1.5 base + 0.10 from BrutalStrikes
    EXPECT_NEAR(1.6f, stats.critMultiplier, 1e-4f);

    // crit chance & evasion still neutral with DEX=5, LUCK=5
    EXPECT_NEAR(0.05f, stats.critChance, 1e-4f);
    EXPECT_NEAR(0.0f, stats.evasionChance, 1e-4f);
}

TEST(RpgDerivedStatsCalculatorTests, QuickReflexesAndDeadlyPrecisionAffectCritAndEvasion)
{
    RpgAttributes attrs{};
    attrs.strength = 5;
    attrs.dexterity = 10; // +5 over baseline
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 8;  // +3 over baseline

    RpgProgression prog{};
    prog.level = 4;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(4);

    OwnedPerks perks{};
    perks.AddPerk(PerkId::QuickReflexes);
    perks.AddPerk(PerkId::DeadlyPrecision);

    RpgDerivedStats stats = ComputeDerivedStats(attrs, prog, perks);

    // DEX delta = 5, LUCK delta = 3
    // critChance = 0.05 + 5*0.01 + 3*0.005 + 0.10 (DeadlyPrecision)
    //            = 0.05 + 0.05 + 0.015 + 0.10 = 0.215
    EXPECT_NEAR(0.215f, stats.critChance, 1e-4f);

    // evasion = 5*0.01 + 3*0.005 + 0.10 (QuickReflexes)
    //         = 0.05 + 0.015 + 0.10 = 0.165
    EXPECT_NEAR(0.165f, stats.evasionChance, 1e-4f);

    // crit multiplier = 1.5 + 0.25 (DeadlyPrecision)
    EXPECT_NEAR(1.75f, stats.critMultiplier, 1e-4f);

    // attackPower uses STR + level only (no BrutalStrikes here)
    // attackPower = 5 + STR*2 + level = 5 + 10 + 4 = 19
    EXPECT_EQ(19, stats.attackPower);
}

TEST(RpgDerivedStatsCalculatorTests, ClampsCritAndEvasionAtReasonableCaps)
{
    RpgAttributes attrs{};
    attrs.strength = 5;
    attrs.dexterity = 50; // will be clamped to 20 by RpgAttributes::Clamp
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 50; // will be clamped to 20 as well

    RpgProgression prog{};
    prog.level = 10;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(10);

    OwnedPerks perks{};
    perks.AddPerk(PerkId::QuickReflexes);
    perks.AddPerk(PerkId::DeadlyPrecision);

    RpgDerivedStats stats = ComputeDerivedStats(attrs, prog, perks);

    // after Clamp(): DEX=20, LUCK=20:
    // dexDelta = 15, luckDelta = 15
    // rawCrit = 0.05 + 15*0.01 + 15*0.005 + 0.10 = 0.375
    // rawEvasion = 15*0.01 + 15*0.005 + 0.10 = 0.325
    EXPECT_NEAR(0.375f, stats.critChance, 1e-4f);
    EXPECT_NEAR(0.325f, stats.evasionChance, 1e-4f);

    // still ensure caps are respected (i.e. never exceed them)
    EXPECT_LE(stats.critChance, 0.75f);
    EXPECT_LE(stats.evasionChance, 0.60f);
}