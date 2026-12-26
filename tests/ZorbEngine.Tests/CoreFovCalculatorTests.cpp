#include "pch.h"
#include "core/FovCalculator.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

TEST(CoreFovCalculatorTests, AllTilesWithinRadiusBecomeVisibleInEmptyMap)
{
    const int width = 7;
    const int height = 7;

    FovCalculator fov(width, height);

    auto isOpaque = [](int /*x*/, int /*y*/) { return false; };

    const int cx = 3;
    const int cy = 3;
    const int radius = 3;

    fov.Compute(cx, cy, radius, isOpaque);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            int dx = x - cx;
            int dy = y - cy;
            int distSq = dx * dx + dy * dy;

            if (distSq <= radius * radius)
            {
                EXPECT_TRUE(fov.IsVisible(x, y))
                    << "Expected visible tile at (" << x << "," << y << ")";
            }
        }
    }
}

TEST(CoreFovCalculatorTests, WallBlocksTilesBehindIt)
{
    const int width = 7;
    const int height = 7;

    FovCalculator fov(width, height);

    const int ox = 1;
    const int oy = 3;
    const int radius = 10;

    // vertical wall at x = 3, y = 1..5
    auto isOpaque = [](int x, int y)
        {
            return x == 3 && y >= 1 && y <= 5;
        };

    fov.Compute(ox, oy, radius, isOpaque);

    // the wall itself should be visible
    EXPECT_TRUE(fov.IsVisible(3, 3));

    // the cell is behind the wall in a straight line - not visible
    EXPECT_FALSE(fov.IsVisible(5, 3));
}

TEST(CoreFovCalculatorTests, RadiusLimitsVisibility)
{
    const int width = 11;
    const int height = 11;

    FovCalculator fov(width, height);

    auto isOpaque = [](int /*x*/, int /*y*/) { return false; };

    const int cx = 5;
    const int cy = 5;
    const int radius = 2;

    fov.Compute(cx, cy, radius, isOpaque);

    // inside radius
    EXPECT_TRUE(fov.IsVisible(cx + 2, cy));
    // outside radius
    EXPECT_FALSE(fov.IsVisible(cx + 3, cy));
}

TEST(CoreFovCalculatorTests, OriginOutsideGridProducesNoVisibleTiles)
{
    const int width = 5;
    const int height = 5;

    FovCalculator fov(width, height);

    auto isOpaque = [](int /*x*/, int /*y*/) { return false; };

    fov.Compute(10, 10, 5, isOpaque);

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            EXPECT_FALSE(fov.IsVisible(x, y))
                << "Expected no visible tiles when origin is out of bounds";
        }
    }
}