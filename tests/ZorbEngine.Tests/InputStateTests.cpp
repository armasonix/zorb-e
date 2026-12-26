#include "pch.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::Input;

TEST(InputStateTests, ToggleDebugOverlayIsFalseByDefault)
{
    InputState s{};
    EXPECT_FALSE(s.toggleDebugOverlay);
}