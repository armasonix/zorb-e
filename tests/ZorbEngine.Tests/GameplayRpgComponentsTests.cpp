#include "pch.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(RpgAttributesTests, DefaultsAreFive)
{
    RpgAttributes attrs;

    EXPECT_EQ(5, attrs.strength);
    EXPECT_EQ(5, attrs.dexterity);
    EXPECT_EQ(5, attrs.intellect);
    EXPECT_EQ(5, attrs.constitution);
    EXPECT_EQ(5, attrs.luck);
}

TEST(RpgAttributesTests, ClampKeepsAttributesInRange)
{
    RpgAttributes attrs;
    attrs.strength = -10;
    attrs.dexterity = 0;
    attrs.intellect = 5;
    attrs.constitution = 100;
    attrs.luck = 25;

    attrs.Clamp();

    EXPECT_EQ(1, attrs.strength);
    EXPECT_EQ(1, attrs.dexterity);
    EXPECT_EQ(5, attrs.intellect);
    EXPECT_EQ(20, attrs.constitution);
    EXPECT_EQ(20, attrs.luck);
}

TEST(RpgProgressionTests, DefaultsAreLevelOneWithXpToNext)
{
    RpgProgression prog;

    EXPECT_EQ(1, prog.level);
    EXPECT_EQ(0, prog.currentXp);
    EXPECT_EQ(RpgProgression::ComputeXpToNext(1), prog.xpToNext);
    EXPECT_EQ(40, prog.xpToNext); // explicit check for level 1
    EXPECT_EQ(0, prog.attributePoints);
    EXPECT_EQ(0, prog.perkPoints);
}

TEST(RpgProgressionTests, ComputeXpToNextMatchesCurve)
{
    EXPECT_EQ(40, RpgProgression::ComputeXpToNext(1)); // 40 + (1-1)*10
    EXPECT_EQ(50, RpgProgression::ComputeXpToNext(2)); // 40 + (2-1)*10
    EXPECT_EQ(60, RpgProgression::ComputeXpToNext(3));
    EXPECT_EQ(80, RpgProgression::ComputeXpToNext(5)); // 40 + 4*10
}

TEST(RpgProgressionTests, NormalizeClampsInvalidValues)
{
    RpgProgression prog;
    prog.level = -5;
    prog.currentXp = -10;
    prog.xpToNext = 0;
    prog.attributePoints = -3;
    prog.perkPoints = -7;

    prog.Normalize();

    EXPECT_GE(prog.level, 1);
    EXPECT_GE(prog.currentXp, 0);
    EXPECT_GE(prog.attributePoints, 0);
    EXPECT_GE(prog.perkPoints, 0);
    EXPECT_EQ(RpgProgression::ComputeXpToNext(prog.level), prog.xpToNext);
}

TEST(RpgDerivedStatsTests, DefaultsAreNeutral)
{
    RpgDerivedStats stats;

    EXPECT_EQ(0, stats.attackPower);
    EXPECT_FLOAT_EQ(0.0f, stats.critChance);
    EXPECT_FLOAT_EQ(1.5f, stats.critMultiplier);
    EXPECT_FLOAT_EQ(0.0f, stats.evasionChance);
    EXPECT_EQ(0, stats.carryCapacity);
}