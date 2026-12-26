#include "pch.h"
#include "gtest/gtest.h"
#include "gameplay/Components.h"   // Health, StatusEffects, StatusEffectKind
#include "gameplay/HubRest.h"      // ApplyHubRest

using namespace Zorb::Gameplay;

namespace
{
    Health MakeHealth(int current, int max)
    {
        return Health(current, max);
    }

    StatusEffect MakeEffect(StatusEffectKind kind,
        float timeLeftSeconds,
        float intensity = 1.0f)
    {
        StatusEffect e{};
        e.kind = kind;
        e.timeLeftSeconds = timeLeftSeconds;
        e.intensity = intensity;
        return e;
    }
}

// HP moves towards the maximum, but does not go over or into the negative
TEST(HubRestTests, HealthMovesTowardsMaxAndClamps)
{
    Health health = MakeHealth(4, 10);
    StatusEffects status{};

    // 8 hours of rest in the hub
    ApplyHubRest(health, status, 8.0f);

    // HP should increase, but not exceed max
    EXPECT_GT(health.current, 4);
    EXPECT_LE(health.current, health.max);

    int afterFirstRest = health.current;

    // Repeat rest even closer to max, but not higher than max
    ApplyHubRest(health, status, 8.0f);

    EXPECT_GE(health.current, afterFirstRest);
    EXPECT_LE(health.current, health.max);
}

// short statuses are completed in one visit, long ones require several
TEST(HubRestTests, StatusEffectsTickDownAndExpire)
{
    Health health = MakeHealth(10, 10);
    StatusEffects status{};

    StatusEffect shortEffect =
        MakeEffect(StatusEffectKind::Poison, 2.0f * 3600.0f);    // 2 hours
    StatusEffect longEffect =
        MakeEffect(StatusEffectKind::Bleeding, 12.0f * 3600.0f); // 12 hours

    status.active.push_back(shortEffect);
    status.active.push_back(longEffect);

    // 8 hours of rest in the hub
    ApplyHubRest(health, status, 8.0f);

    // short effect should disappear, the long one should remain with a reduced timer
    ASSERT_EQ(1u, status.active.size());
    EXPECT_EQ(StatusEffectKind::Bleeding, status.active[0].kind);

    // 12h - 8h = 4h left
    EXPECT_NEAR(4.0f * 3600.0f, status.active[0].timeLeftSeconds, 0.1f);
    EXPECT_GT(status.active[0].timeLeftSeconds, 0.0f);
}

// when restHours <= 0 nothing changes
TEST(HubRestTests, ZeroOrNegativeRestHoursDoNothing)
{
    Health healthBefore = MakeHealth(5, 10);
    StatusEffects statusBefore{};

    statusBefore.active.push_back(
        MakeEffect(StatusEffectKind::Poison, 3600.0f)); // 1 hour

    Health health = healthBefore;
    StatusEffects status = statusBefore;

    ApplyHubRest(health, status, 0.0f);

    EXPECT_EQ(health.current, healthBefore.current);
    ASSERT_EQ(1u, status.active.size());
    EXPECT_FLOAT_EQ(status.active[0].timeLeftSeconds,
        statusBefore.active[0].timeLeftSeconds);

    ApplyHubRest(health, status, -5.0f);

    EXPECT_EQ(health.current, healthBefore.current);
    ASSERT_EQ(1u, status.active.size());
    EXPECT_FLOAT_EQ(status.active[0].timeLeftSeconds,
        statusBefore.active[0].timeLeftSeconds);
}