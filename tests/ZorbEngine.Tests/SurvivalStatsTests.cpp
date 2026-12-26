#include "pch.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(SurvivalStatsTests, DefaultsAreWithinValidRange)
{
    SurvivalStats s;

    // default ranges: 0..100
    EXPECT_GE(s.hunger, 0.0f);
    EXPECT_LE(s.hunger, 100.0f);

    EXPECT_GE(s.thirst, 0.0f);
    EXPECT_LE(s.thirst, 100.0f);

    EXPECT_GE(s.stamina, 0.0f);
    EXPECT_LE(s.stamina, 100.0f);

    // NEW
    EXPECT_GE(s.fatigue, 0.0f);
    EXPECT_LE(s.fatigue, 100.0f);

    EXPECT_GE(s.temperature, 0.0f);
    EXPECT_LE(s.temperature, 100.0f);
}

TEST(SurvivalStatsTests, ClampSurvivalClampsOutOfRangeValues)
{
    SurvivalStats s;
    s.hunger = -10.0f; // too low
    s.thirst = 150.0f; // too high
    s.stamina = -5.0f; // too low

    // NEW
    s.fatigue = 999.0f; // too high
    s.temperature = -42.0f; // too low

    ClampSurvival(s);

    EXPECT_FLOAT_EQ(0.0f, s.hunger);
    EXPECT_FLOAT_EQ(100.0f, s.thirst);
    EXPECT_FLOAT_EQ(0.0f, s.stamina);

    // NEW
    EXPECT_FLOAT_EQ(100.0f, s.fatigue);
    EXPECT_FLOAT_EQ(0.0f, s.temperature);
}

TEST(SurvivalStatsTests, ThresholdHelpersDetectCriticalStates)
{
    SurvivalStats s;
    s.hunger = 85.0f;
    s.thirst = 90.0f;
    s.stamina = 10.0f;

    EXPECT_TRUE(IsStarving(s));
    EXPECT_TRUE(IsDehydrated(s));
    EXPECT_TRUE(IsExhausted(s));

    // after improving stats, thresholds should no longer trigger
    s.hunger = 30.0f;
    s.thirst = 40.0f;
    s.stamina = 80.0f;

    EXPECT_FALSE(IsStarving(s));
    EXPECT_FALSE(IsDehydrated(s));
    EXPECT_FALSE(IsExhausted(s));
}