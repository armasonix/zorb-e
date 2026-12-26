#include "pch.h"
#include "World/LightLevelGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(LightLevelGridTests, NewGridHasGivenSizeAndDefaultsToBright)
{
    const int width = 4;
    const int height = 3;

    LightLevelGrid grid(width, height);

    EXPECT_EQ(width, grid.GetWidth());
    EXPECT_EQ(height, grid.GetHeight());

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            EXPECT_EQ(LightLevel::Bright, grid.GetLevel(x, y))
                << "Expected Bright at (" << x << "," << y << ")";
        }
    }
}

TEST(LightLevelGridTests, SetLevelChangesCellWithinBounds)
{
    LightLevelGrid grid(2, 2);

    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(1, 1));

    grid.SetLevel(1, 1, LightLevel::Dim);
    EXPECT_EQ(LightLevel::Dim, grid.GetLevel(1, 1));

    grid.SetLevel(1, 1, LightLevel::Dark);
    EXPECT_EQ(LightLevel::Dark, grid.GetLevel(1, 1));
}

TEST(LightLevelGridTests, OutOfBoundsAccessIsSafeAndReturnsBright)
{
    LightLevelGrid grid(2, 1);

    // out-of-bounds writes are ignored
    grid.SetLevel(-1, 0, LightLevel::Dark);
    grid.SetLevel(2, 0, LightLevel::Dark);
    grid.SetLevel(0, -1, LightLevel::Dark);
    grid.SetLevel(0, 1, LightLevel::Dark);

    // in-bounds tiles still default Bright
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(0, 0));
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(1, 0));

    // out-of-bounds reads are treated as Bright neutral detection distance
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(-1, 0));
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(2, 0));
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(0, -1));
    EXPECT_EQ(LightLevel::Bright, grid.GetLevel(0, 1));
}