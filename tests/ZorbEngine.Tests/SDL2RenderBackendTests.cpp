#include "pch.h"

#include "Platform/SDL2Window.h"
#include "Render/SDL2RenderBackend.h"

#include "gtest/gtest.h"
#include <SDL.h>

using namespace Zorb::Platform;
using namespace Zorb::Render;

TEST(SDL2RenderBackendTests, CreatesRendererForGivenWindow)
{
    WindowSize size{ 640, 480 };
    SDL2Window window("Render Test", size);

    SDL2RenderBackend backend(window.GetNativeHandle());

    EXPECT_NE(nullptr, backend.GetNativeRenderer());
}

TEST(SDL2RenderBackendTests, ClearSetsRendererDrawColor)
{
    WindowSize size{ 320, 240 };
    SDL2Window window("Render Test Clear", size);
    SDL2RenderBackend backend(window.GetNativeHandle());

    Color c{ 0.25f, 0.5f, 0.75f, 1.0f };

    backend.BeginFrame();
    backend.Clear(c);
    backend.EndFrame();

    SDL_Renderer* renderer = backend.GetNativeRenderer();
    ASSERT_NE(nullptr, renderer);

    Uint8 r = 0, g = 0, b = 0, a = 0;
    SDL_GetRenderDrawColor(renderer, &r, &g, &b, &a);

    auto toByte = [](float v) -> Uint8
        {
            int value = static_cast<int>(v * 255.0f + 0.5f);
            if (value < 0) value = 0;
            if (value > 255) value = 255;
            return static_cast<Uint8>(value);
        };

    EXPECT_EQ(toByte(c.r), r);
    EXPECT_EQ(toByte(c.g), g);
    EXPECT_EQ(toByte(c.b), b);
    EXPECT_EQ(toByte(c.a), a);
}

TEST(SDL2RenderBackendTests, DrawFilledRectDoesNotCrash)
{
    WindowSize size{ 200, 200 };
    SDL2Window window("Render Test Rect", size);
    SDL2RenderBackend backend(window.GetNativeHandle());

    RectF rect{ 10.0f, 20.0f, 50.0f, 40.0f };
    Color c{ 1.0f, 0.0f, 0.0f, 1.0f };

    backend.BeginFrame();
    backend.DrawFilledRect(rect, c);
    backend.EndFrame();

    SUCCEED();
}