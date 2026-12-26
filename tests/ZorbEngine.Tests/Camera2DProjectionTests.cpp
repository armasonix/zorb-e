#include "pch.h"
#include "Render/Camera2D.h"
#include "gtest/gtest.h"

using namespace Zorb::Render;

TEST(Camera2DProjectionTests, TopDownGridToWorldMatchesTileScale)
{
    float wx = 0.0f;
    float wy = 0.0f;
    Camera2D cam;
    cam.projection = ProjectionMode::TopDown;

    GridToWorld(cam, 3.0f, 2.0f, 32.0f, 16.0f, wx, wy);

    EXPECT_FLOAT_EQ(96.0f, wx);
    EXPECT_FLOAT_EQ(32.0f, wy);
}

TEST(Camera2DProjectionTests, IsometricOriginIsZero)
{
    float wx = 0.0f;
    float wy = 0.0f;
    Camera2D cam;
    cam.projection = ProjectionMode::Isometric;

    GridToWorld(cam, 0.0f, 0.0f, 32.0f, 32.0f, wx, wy);

    EXPECT_FLOAT_EQ(0.0f, wx);
    EXPECT_FLOAT_EQ(0.0f, wy);
}

TEST(Camera2DProjectionTests, IsometricSkewsAlongBothAxes)
{
    float wx = 0.0f;
    float wy = 0.0f;
    Camera2D cam;
    cam.projection = ProjectionMode::Isometric;

    GridToWorld(cam, 2.0f, 1.0f, 32.0f, 32.0f, wx, wy);

    EXPECT_FLOAT_EQ(16.0f, wx);
    EXPECT_FLOAT_EQ(24.0f, wy);
}