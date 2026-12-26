#include "pch.h"
#include "Gameplay/AiPerceptionSystem.h"
#include "World/LightLevelGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::World;
using namespace Zorb::Gameplay;

// detection distance while bright tiles keep full vision radius
TEST(StealthTuningTests, LightLevelRadiusFactorsMatchDesign)
{
    // bright light full radius, patrols should aggro from roughly 6-7 tiles
    // with default vision tuning
    EXPECT_FLOAT_EQ(
        1.0f,
        AiPerceptionSystem::Debug_GetLightLevelRadiusFactorForTests(LightLevel::Bright));

    // dim light moderately reduced radius between bright and dark
    EXPECT_FLOAT_EQ(
        0.75f,
        AiPerceptionSystem::Debug_GetLightLevelRadiusFactorForTests(LightLevel::Dim));

    // dark tiles strongly reduced detection distance, so the player can slip
    // past patrols at about half the bright radius when moving quiet
    EXPECT_FLOAT_EQ(
        0.5f,
        AiPerceptionSystem::Debug_GetLightLevelRadiusFactorForTests(LightLevel::Dark));
}