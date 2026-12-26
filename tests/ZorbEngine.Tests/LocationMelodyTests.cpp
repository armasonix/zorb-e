#include "pch.h"
#include "Audio/LocationMelody.h"
#include "gtest/gtest.h"

using namespace Zorb::Audio;

TEST(LocationMelodyTests, EachLocationHasADistinctSixteenStepPattern)
{
    const LocationMelody city = MakeLocationMelody(0);
    const LocationMelody forest = MakeLocationMelody(1);
    const LocationMelody warehouse = MakeLocationMelody(2);

    EXPECT_EQ(16, LocationMelody::kSteps);
    EXPECT_NE(city.steps[0].leadHz, forest.steps[0].leadHz);
    EXPECT_NE(city.steps[0].leadHz, warehouse.steps[0].leadHz);
    EXPECT_NE(forest.steps[0].bassHz, warehouse.steps[0].bassHz);
    EXPECT_NE(city.samplesPerStep, forest.samplesPerStep);
    EXPECT_NE(forest.samplesPerStep, warehouse.samplesPerStep);
    EXPECT_NE(city.steps[0].duty, warehouse.steps[0].duty);
}