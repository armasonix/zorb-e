#include "pch.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::World;

TEST(FovGridTests, NewGridHasGivenSizeAndAllTilesUnseen)
{
    const int width = 10;
    const int height = 5;

    FovGrid grid(width, height);

    EXPECT_EQ(width, grid.GetWidth());
    EXPECT_EQ(height, grid.GetHeight());

    for (int y = 0; y < height; ++y)
    {
        for (int x = 0; x < width; ++x)
        {
            EXPECT_EQ(VisibilityState::Unseen, grid.GetState(x, y))
                << "Expected Unseen at (" << x << "," << y << ")";
        }
    }
}

TEST(FovGridTests, SetStateChangesCellWithinBounds)
{
    FovGrid grid(4, 3);

    // center tile
    const int x = 1;
    const int y = 1;

    EXPECT_EQ(VisibilityState::Unseen, grid.GetState(x, y));

    grid.SetState(x, y, VisibilityState::Visible);
    EXPECT_EQ(VisibilityState::Visible, grid.GetState(x, y));

    grid.SetState(x, y, VisibilityState::Explored);
    EXPECT_EQ(VisibilityState::Explored, grid.GetState(x, y));
}

TEST(FovGridTests, SetStateOutOfBoundsDoesNothingAndGetReturnsUnseen)
{
    FovGrid grid(3, 2);

    // obviously outside the boundaries
    grid.SetState(-1, 0, VisibilityState::Visible);
    grid.SetState(0, -1, VisibilityState::Visible);
    grid.SetState(3, 0, VisibilityState::Visible);
    grid.SetState(0, 2, VisibilityState::Visible);

    // inside the grid still unseen
    for (int y = 0; y < grid.GetHeight(); ++y)
    {
        for (int x = 0; x < grid.GetWidth(); ++x)
        {
            EXPECT_EQ(VisibilityState::Unseen, grid.GetState(x, y))
                << "Expected Unseen at (" << x << "," << y << ")";
        }
    }

    // get out-of-bounds returns Unseen
    EXPECT_EQ(VisibilityState::Unseen, grid.GetState(-1, 0));
    EXPECT_EQ(VisibilityState::Unseen, grid.GetState(3, 1));
}

TEST(FovGridTests, ClearVisibleDemotesVisibleToExplored)
{
    FovGrid grid(2, 2);

    // starting state all Unseen
    grid.SetState(0, 0, VisibilityState::Visible);
    grid.SetState(1, 0, VisibilityState::Explored);
    grid.SetState(0, 1, VisibilityState::Unseen);
    grid.SetState(1, 1, VisibilityState::Visible);

    grid.ClearVisible();

    EXPECT_EQ(VisibilityState::Explored, grid.GetState(0, 0))
        << "Visible must become Explored";
    EXPECT_EQ(VisibilityState::Explored, grid.GetState(1, 0))
        << "Explored must stay Explored";
    EXPECT_EQ(VisibilityState::Unseen, grid.GetState(0, 1))
        << "Unseen must stay Unseen";
    EXPECT_EQ(VisibilityState::Explored, grid.GetState(1, 1))
        << "Visible must become Explored";
}

TEST(FovGridTests, IsInBoundsWorksAsExpected)
{
    FovGrid grid(3, 2);

    EXPECT_TRUE(grid.IsInBounds(0, 0));
    EXPECT_TRUE(grid.IsInBounds(2, 1));

    EXPECT_FALSE(grid.IsInBounds(-1, 0));
    EXPECT_FALSE(grid.IsInBounds(0, -1));
    EXPECT_FALSE(grid.IsInBounds(3, 0));
    EXPECT_FALSE(grid.IsInBounds(0, 2));
}