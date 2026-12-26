#include "pch.h"

#include "platform/Window.h"
#include "platform/SDL2Window.h"

#include "gtest/gtest.h"
#include <SDL.h> // for SDL_Event and SDL_PushEvent

using namespace Zorb::Platform;

TEST(SDL2WindowTests, CreatesWindowWithGivenSize)
{
    WindowSize requested{ 800, 600 };

    SDL2Window window("Test Window", requested);
    WindowSize actual = window.GetSize();

    EXPECT_EQ(requested.width, actual.width);
    EXPECT_EQ(requested.height, actual.height);
}

TEST(SDL2WindowTests, ShouldCloseBecomesTrueOnQuitEvent)
{
    SDL2Window window("Test Window", { 640, 480 });

    SDL_Event e{};
    e.type = SDL_QUIT;

	// add event to SDL queue
    int rc = SDL_PushEvent(&e);
    ASSERT_GE(rc, 0) << "SDL_PushEvent failed: " << SDL_GetError();

    window.PumpEvents();

    EXPECT_TRUE(window.ShouldClose());
}