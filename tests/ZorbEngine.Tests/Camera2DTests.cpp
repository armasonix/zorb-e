#include "pch.h"
#include "Render/Camera2D.h"
#include "gtest/gtest.h"

using namespace Zorb::Render;

TEST(Camera2DTests, WorldToScreenIdentityWhenCameraAtOrigin)
{
    Camera2D cam;
    cam.x = 0.0f;
    cam.y = 0.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    RectF world{ 100.0f, 50.0f, 32.0f, 32.0f };

    RectF screen = WorldToScreen(cam, world);

    EXPECT_FLOAT_EQ(100.0f, screen.x);
    EXPECT_FLOAT_EQ(50.0f, screen.y);
    EXPECT_FLOAT_EQ(32.0f, screen.width);
    EXPECT_FLOAT_EQ(32.0f, screen.height);
}

TEST(Camera2DTests, WorldToScreenShiftsByCameraPosition)
{
    Camera2D cam;
    cam.x = 50.0f;
    cam.y = 20.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    RectF world{ 100.0f, 50.0f, 32.0f, 32.0f };

    RectF screen = WorldToScreen(cam, world);

	// camera at (50,20)
    // world (100,50) -> screen (50,30)
    EXPECT_FLOAT_EQ(50.0f, screen.x);
    EXPECT_FLOAT_EQ(30.0f, screen.y);
    EXPECT_FLOAT_EQ(32.0f, screen.width);
    EXPECT_FLOAT_EQ(32.0f, screen.height);
}

TEST(Camera2DTests, ScreenToWorldIsInverseOfWorldToScreen)
{
    Camera2D cam;
    cam.x = 120.0f;
    cam.y = 80.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    RectF world{ 150.0f, 110.0f, 16.0f, 16.0f };

    RectF screen = WorldToScreen(cam, world);
    RectF world2 = ScreenToWorld(cam, screen);

    EXPECT_FLOAT_EQ(world.x, world2.x);
    EXPECT_FLOAT_EQ(world.y, world2.y);
    EXPECT_FLOAT_EQ(world.width, world2.width);
    EXPECT_FLOAT_EQ(world.height, world2.height);
}