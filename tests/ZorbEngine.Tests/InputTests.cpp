#include "pch.h"
#include "Input/Input.h"
#include "Input/SDL2InputSource.h"
#include "Input/EdgeInputSource.h"
#include "gtest/gtest.h"
#include <SDL.h>

using namespace Zorb::Input;

TEST(InputStateTests, DefaultsAreFalse)
{
    InputState s;

    EXPECT_FALSE(s.moveUp);
    EXPECT_FALSE(s.moveDown);
    EXPECT_FALSE(s.moveLeft);
    EXPECT_FALSE(s.moveRight);
    EXPECT_FALSE(s.confirm);
    EXPECT_FALSE(s.cancel);
    EXPECT_FALSE(s.attackHeld);

    EXPECT_FALSE(s.useConsumable);
    EXPECT_FALSE(s.toggleDebugOverlay);
    EXPECT_FALSE(s.sprint);
    EXPECT_FALSE(s.toggleSneak);

    EXPECT_FALSE(s.aimHeld);

    EXPECT_FALSE(s.confirmPressed);
    EXPECT_FALSE(s.cancelPressed);
    EXPECT_FALSE(s.attackPressed);
    EXPECT_FALSE(s.useConsumablePressed);
    EXPECT_FALSE(s.toggleDebugOverlayPressed);
    EXPECT_FALSE(s.toggleSneakPressed);
}

TEST(InputStateTests, ResetClearsAllFlags)
{
    InputState s;
    s.moveUp = s.moveDown = s.moveLeft = s.moveRight = true;
    s.confirm = s.cancel = true;
    s.attackHeld = true;

    s.useConsumable = true;
    s.toggleDebugOverlay = true;
    s.sprint = true;
    s.toggleSneak = true;

    s.aimHeld = true;

    s.confirmPressed = true;
    s.cancelPressed = true;
    s.attackPressed = true;
    s.useConsumablePressed = true;
    s.toggleDebugOverlayPressed = true;
    s.toggleSneakPressed = true;

    s.Reset();

    EXPECT_FALSE(s.moveUp);
    EXPECT_FALSE(s.moveDown);
    EXPECT_FALSE(s.moveLeft);
    EXPECT_FALSE(s.moveRight);
    EXPECT_FALSE(s.confirm);
    EXPECT_FALSE(s.cancel);
    EXPECT_FALSE(s.attackHeld);

    EXPECT_FALSE(s.useConsumable);
    EXPECT_FALSE(s.toggleDebugOverlay);
    EXPECT_FALSE(s.sprint);
    EXPECT_FALSE(s.toggleSneak);

    EXPECT_FALSE(s.aimHeld);

    EXPECT_FALSE(s.confirmPressed);
    EXPECT_FALSE(s.cancelPressed);
    EXPECT_FALSE(s.attackPressed);
    EXPECT_FALSE(s.useConsumablePressed);
    EXPECT_FALSE(s.toggleDebugOverlayPressed);
    EXPECT_FALSE(s.toggleSneakPressed);
}

class FakeInputSource : public IInputSource
{
public:
    InputState state;

    explicit FakeInputSource(const InputState& s)
        : state(s)
    {}

    InputState GetState() const override
    {
        return state;
    }
};

TEST(InputSourceTests, FakeInputSourceReturnsConfiguredState)
{
    InputState s;
    s.moveUp = true;
    s.moveRight = true;
    s.confirm = true;

    FakeInputSource src(s);

    InputState result = src.GetState();

    EXPECT_TRUE(result.moveUp);
    EXPECT_FALSE(result.moveDown);
    EXPECT_FALSE(result.moveLeft);
    EXPECT_TRUE(result.moveRight);
    EXPECT_TRUE(result.confirm);
    EXPECT_FALSE(result.cancel);
}

TEST(InputStateTests, EqualityIncludesAttackFlag)
{
    InputState a{};
    InputState b{};

    a.attackHeld = true;
    b.attackHeld = true;
    EXPECT_TRUE(a == b);

    b.attackHeld = false;
    EXPECT_FALSE(a == b);
}

TEST(InputStateTests, EqualityIncludesAimHeldFlag)
{
    InputState a{};
    InputState b{};

    a.aimHeld = true;
    b.aimHeld = true;
    EXPECT_TRUE(a == b);

    b.aimHeld = false;
    EXPECT_FALSE(a == b);
}

TEST(EdgeInputSourceTests, AttackPressedFiresOnRisingEdgeOnly)
{
    InputState base{};
    FakeInputSource inner(base);
    EdgeInputSource edge(&inner);

    // frame 1 up
    inner.state.attackHeld = false;
    {
        const InputState s = edge.GetState();
        EXPECT_FALSE(s.attackHeld);
        EXPECT_FALSE(s.attackPressed);
    }

    // frame 2 down -> up edge
    inner.state.attackHeld = true;
    {
        const InputState s = edge.GetState();
        EXPECT_TRUE(s.attackHeld);
        EXPECT_TRUE(s.attackPressed);
    }

    // frame 3 still down
    inner.state.attackHeld = true;
    {
        const InputState s = edge.GetState();
        EXPECT_TRUE(s.attackHeld);
        EXPECT_FALSE(s.attackPressed);
    }

    // frame 4 released
    inner.state.attackHeld = false;
    {
        const InputState s = edge.GetState();
        EXPECT_FALSE(s.attackHeld);
        EXPECT_FALSE(s.attackPressed);
    }
}

TEST(EdgeInputSourceTests, ToggleSneakPressedFiresOnRisingEdgeOnly)
{
    InputState base{};
    FakeInputSource inner(base);
    EdgeInputSource edge(&inner);

    inner.state.toggleSneak = false;
    EXPECT_FALSE(edge.GetState().toggleSneakPressed);

    inner.state.toggleSneak = true;
    EXPECT_TRUE(edge.GetState().toggleSneakPressed);

    inner.state.toggleSneak = true;
    EXPECT_FALSE(edge.GetState().toggleSneakPressed);

    inner.state.toggleSneak = false;
    EXPECT_FALSE(edge.GetState().toggleSneakPressed);
}

TEST(SDL2InputSourceTests, GetStateDoesNotCrashAfterSDLInit)
{
    // guarantee SDL initialization for the keyboard
    if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
    {
        ASSERT_EQ(0, SDL_InitSubSystem(SDL_INIT_VIDEO)) << SDL_GetError();
    }

    SDL2InputSource src;

    InputState state = src.GetState();
    (void)state;

    SUCCEED();
}