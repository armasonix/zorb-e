#include "pch.h"
#include "core/WorldTime.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

TEST(WorldTimeTests, StartsWithZeroTimeAndDefaultScale)
{
    WorldTime t;

    EXPECT_FLOAT_EQ(t.GetTotalSeconds(), 0.0f);
    EXPECT_FLOAT_EQ(t.GetTimeScale(), 1.0f);
    EXPECT_GT(t.GetMaxDeltaSeconds(), 0.0f);
}

TEST(WorldTimeTests, TickAccumulatesScaledTime)
{
    WorldTime t;
    t.SetTimeScale(1.0f);

    float scaled = t.Tick(0.5f); // 0.5 s real time

    EXPECT_FLOAT_EQ(scaled, 0.5f);
    EXPECT_NEAR(t.GetTotalSeconds(), 0.5f, 1e-6f);

    scaled = t.Tick(0.25f);
    EXPECT_FLOAT_EQ(scaled, 0.25f);
    EXPECT_NEAR(t.GetTotalSeconds(), 0.75f, 1e-6f);
}

TEST(WorldTimeTests, TickUsesTimeScaleMultiplier)
{
    WorldTime t;
    t.SetTimeScale(2.0f); // x2 speed

    float scaled = t.Tick(0.5f);

    EXPECT_FLOAT_EQ(scaled, 1.0f); // 0.5 * 2
    EXPECT_NEAR(t.GetTotalSeconds(), 1.0f, 1e-6f);
}

TEST(WorldTimeTests, NegativeTimeScaleIsClampedToZero)
{
    WorldTime t;
    t.SetTimeScale(-3.0f);

    EXPECT_FLOAT_EQ(t.GetTimeScale(), 0.0f);

    float scaled = t.Tick(1.0f);
    EXPECT_FLOAT_EQ(scaled, 0.0f);
    EXPECT_FLOAT_EQ(t.GetTotalSeconds(), 0.0f);
}

TEST(WorldTimeTests, MaxDeltaSecondsClampsLargeTicks)
{
    WorldTime t;
    t.SetTimeScale(1.0f);
    t.SetMaxDeltaSeconds(0.25f);

    float scaled = t.Tick(1.0f); // too large dt, should be clamped to 0.25

    EXPECT_FLOAT_EQ(scaled, 0.25f);
    EXPECT_NEAR(t.GetTotalSeconds(), 0.25f, 1e-6f);
}

TEST(WorldTimeTests, TickIgnoresNonPositiveDelta)
{
    WorldTime t;
    t.SetTimeScale(1.0f);

    float s1 = t.Tick(0.0f);
    float s2 = t.Tick(-0.5f);

    EXPECT_FLOAT_EQ(s1, 0.0f);
    EXPECT_FLOAT_EQ(s2, 0.0f);
    EXPECT_FLOAT_EQ(t.GetTotalSeconds(), 0.0f);
}

TEST(WorldTimeTests, ProvidesMinutesAndHoursHelpers)
{
    WorldTime t;
    t.SetTimeScale(1.0f);

    t.Tick(30.0f);     // 30s
    t.Tick(45.0f);     // total 75s

    EXPECT_NEAR(t.GetTotalSeconds(), 75.0f, 1e-6f);
    EXPECT_EQ(t.GetTotalMinutes(), 1);   // 75 / 60 = 1.x
    EXPECT_EQ(t.GetTotalHours(), 0);

    t.Tick(3600.0f);   // another hour

    EXPECT_EQ(t.GetTotalHours(), 1);
}