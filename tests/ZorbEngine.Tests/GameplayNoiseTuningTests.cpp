#include "pch.h"
#include "Gameplay/NoiseModel.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

// walking footsteps small radius
// running footsteps noticeably larger radius
// attacks at least as loud as running
TEST(NoiseTuningTests, FootstepsAndAttacksHaveTieredRadiiAndStrength)
{
    const NoiseEvent walk = MakeFootstepNoise(1.0f, 2.0f, false);
    const NoiseEvent run = MakeFootstepNoise(1.0f, 2.0f, true);
    const NoiseEvent atk = MakeAttackNoise(1.0f, 2.0f);

    // coordinates are forwarded
    EXPECT_FLOAT_EQ(1.0f, walk.x);
    EXPECT_FLOAT_EQ(2.0f, walk.y);

    // strength tuning current
    EXPECT_FLOAT_EQ(0.5f, walk.strength);

    // tiering running is louder/further than walking attacks are at least as loud/far as running
    EXPECT_GT(run.radius, walk.radius);
    EXPECT_GE(atk.radius, run.radius);

    EXPECT_GE(run.strength, walk.strength);
    EXPECT_GE(atk.strength, run.strength);

    // sanity radii must be positive
    EXPECT_GT(walk.radius, 0.0f);
    EXPECT_GT(run.radius, 0.0f);
    EXPECT_GT(atk.radius, 0.0f);
}

// walking local, a few tiles
// running mid-range, clearly noticeable by nearby groups
// attacks similar or slightly stronger than running, but not global
TEST(NoiseTuningTests, NoiseRadiiStayWithinReasonableBounds)
{
    auto walk = MakeFootstepNoise(0.0f, 0.0f, false);
    auto run = MakeFootstepNoise(0.0f, 0.0f, true);
    auto attack = MakeAttackNoise(0.0f, 0.0f);

    EXPECT_GE(walk.radius, 2.0f);
    EXPECT_LE(walk.radius, 4.0f);

    EXPECT_GE(run.radius, 4.0f);
    EXPECT_LE(run.radius, 8.0f);

    EXPECT_GE(attack.radius, 4.0f);
    EXPECT_LE(attack.radius, 8.0f);
}