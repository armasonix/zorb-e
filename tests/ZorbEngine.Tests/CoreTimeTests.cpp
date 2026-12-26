#include "pch.h"
#include "core/Time.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

class FakeTimeSource : public ITimeSource
{
public:
    double currentSeconds = 0.0;

    double GetSeconds() const override
    {
        return currentSeconds;
    }
};

TEST(CoreTimeTests, InitialGameTimeIsZero)
{
    FakeTimeSource src;
    TimeController controller(src);

    const GameTime& t = controller.GetGameTime();
    EXPECT_FLOAT_EQ(0.0f, t.deltaSeconds);
    EXPECT_DOUBLE_EQ(0.0, t.totalSeconds);
    EXPECT_EQ(0u, t.frameNumber);
}

TEST(CoreTimeTests, FirstUpdateHasZeroDeltaAndDoesNotAdvanceTotals)
{
    FakeTimeSource src;
    src.currentSeconds = 5.0;

    TimeController controller(src);
    controller.Update(); // first call

    const GameTime& t = controller.GetGameTime();
    EXPECT_FLOAT_EQ(0.0f, t.deltaSeconds);
    EXPECT_DOUBLE_EQ(0.0, t.totalSeconds);
    EXPECT_EQ(0u, t.frameNumber);
}

TEST(CoreTimeTests, SubsequentUpdatesAccumulateDeltaAndFrames)
{
    FakeTimeSource src;
    src.currentSeconds = 0.0;

    TimeController controller(src);

	// first update: initialization without delta
    controller.Update();

	// second Update: 0.016 seconds later
    src.currentSeconds = 0.016;
    controller.Update();

    {
        const GameTime& t = controller.GetGameTime();
        EXPECT_FLOAT_EQ(0.016f, t.deltaSeconds);
        EXPECT_NEAR(0.016, t.totalSeconds, 1e-6);
        EXPECT_EQ(1u, t.frameNumber);
    }

	// third Update: 0.020 seconds later
    src.currentSeconds = 0.036;
    controller.Update();

    {
        const GameTime& t = controller.GetGameTime();
        EXPECT_FLOAT_EQ(0.020f, t.deltaSeconds);
        EXPECT_NEAR(0.036, t.totalSeconds, 1e-6);
        EXPECT_EQ(2u, t.frameNumber);
    }
}

TEST(CoreTimeTests, ResetBringsTimeBackToZero)
{
    FakeTimeSource src;
    src.currentSeconds = 0.0;

    TimeController controller(src);
    controller.Update(); // init
    src.currentSeconds = 1.0;
	controller.Update(); // some time passed

    controller.Reset();

    const GameTime& t = controller.GetGameTime();
    EXPECT_FLOAT_EQ(0.0f, t.deltaSeconds);
    EXPECT_DOUBLE_EQ(0.0, t.totalSeconds);
    EXPECT_EQ(0u, t.frameNumber);

	// after reset, time advances again
    src.currentSeconds = 2.0;
    controller.Update();

    const GameTime& t2 = controller.GetGameTime();
    EXPECT_FLOAT_EQ(0.0f, t2.deltaSeconds);
    EXPECT_DOUBLE_EQ(0.0, t2.totalSeconds);
    EXPECT_EQ(0u, t2.frameNumber);
}