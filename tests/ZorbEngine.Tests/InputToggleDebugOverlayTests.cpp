#include "pch.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::Input;

namespace
{
    // Helper that mimics what main.cpp does for debug overlay edge detection
    class DebugOverlayToggleHelper
    {
    public:
        bool wasTogglePressedLastFrame = false;
        bool overlayVisible = false;

        void ProcessFrame(const InputState& input)
        {
            const bool toggleNow = input.toggleDebugOverlay;
            const bool toggleEdge = toggleNow && !wasTogglePressedLastFrame;
            wasTogglePressedLastFrame = toggleNow;

            if (toggleEdge)
            {
                overlayVisible = !overlayVisible;
            }
        }
    };
}

TEST(InputToggleDebugOverlayTests, DefaultInputStateHasToggleDebugOverlayFalse)
{
    InputState state{};
    EXPECT_FALSE(state.toggleDebugOverlay);
    EXPECT_FALSE(state.useConsumable);
}

TEST(InputToggleDebugOverlayTests, ResetClearsToggleAndUseConsumable)
{
    InputState state{};
    state.moveUp = true;
    state.useConsumable = true;
    state.toggleDebugOverlay = true;

    state.Reset();

    EXPECT_FALSE(state.moveUp);
    EXPECT_FALSE(state.useConsumable);
    EXPECT_FALSE(state.toggleDebugOverlay);
}

TEST(InputToggleDebugOverlayTests, ToggleEdgeDetectionFlipsVisibilityOnPress)
{
    DebugOverlayToggleHelper helper;
    InputState state{};

    // initial overlay hidden
    EXPECT_FALSE(helper.overlayVisible);

    // frame 1 no key
    state.toggleDebugOverlay = false;
    helper.ProcessFrame(state);
    EXPECT_FALSE(helper.overlayVisible);

    // frame 2 press rising edge
    state.toggleDebugOverlay = true;
    helper.ProcessFrame(state);
    EXPECT_TRUE(helper.overlayVisible); // became visible

    // frame 3 still holding the key no new edge
    state.toggleDebugOverlay = true;
    helper.ProcessFrame(state);
    EXPECT_TRUE(helper.overlayVisible); // still visible

    // frame 4 release
    state.toggleDebugOverlay = false;
    helper.ProcessFrame(state);
    EXPECT_TRUE(helper.overlayVisible); // unchanged

    // frame 5 press again -> hide
    state.toggleDebugOverlay = true;
    helper.ProcessFrame(state);
    EXPECT_FALSE(helper.overlayVisible);
}