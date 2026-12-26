#include "pch.h"
#include "core/RunMetadata.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

TEST(RunMetadataTests, DefaultConstructedHasDepthOneAndZeroSeed)
{
    RunMetadata meta;

    EXPECT_EQ(0, meta.runIndex);
    EXPECT_EQ(0u, meta.baseSeed);
    EXPECT_EQ(1, meta.currentDepth);

    auto s1 = meta.GetCurrentLevelSeed();
    auto s2 = meta.GetLevelSeed(1);
    EXPECT_EQ(s1, s2);
}

TEST(RunMetadataTests, SameRunIndexAndSeedProduceSameLevelSeeds)
{
    RunMetadata a(1, 123u);
    RunMetadata b(1, 123u);

    EXPECT_EQ(a.GetLevelSeed(1), b.GetLevelSeed(1));
    EXPECT_EQ(a.GetLevelSeed(5), b.GetLevelSeed(5));
}

TEST(RunMetadataTests, DifferentDepthsProduceDifferentSeeds)
{
    RunMetadata meta(1, 123u);

    auto s1 = meta.GetLevelSeed(1);
    auto s2 = meta.GetLevelSeed(2);

    EXPECT_NE(s1, s2);
}

TEST(RunMetadataTests, DifferentRunIndicesProduceDifferentSeeds)
{
    RunMetadata a(1, 123u);
    RunMetadata b(2, 123u);

    auto s1 = a.GetLevelSeed(3);
    auto s2 = b.GetLevelSeed(3);

    EXPECT_NE(s1, s2);
}

TEST(RunMetadataTests, AdvanceDepthUpdatesCurrentDepthAndSeedChanges)
{
    RunMetadata meta(5, 999u);

    auto s1 = meta.GetCurrentLevelSeed();
    meta.AdvanceDepth();

    EXPECT_EQ(2, meta.currentDepth);

    auto s2 = meta.GetCurrentLevelSeed();
    EXPECT_NE(s1, s2);
}

TEST(RunMetadataTests, NonPositiveDepthIsClampedToOne)
{
    RunMetadata meta(0, 42u);

    auto s1 = meta.GetLevelSeed(1);
    auto s2 = meta.GetLevelSeed(0);
    auto s3 = meta.GetLevelSeed(-5);

    EXPECT_EQ(s1, s2);
    EXPECT_EQ(s1, s3);
}

TEST(RunMetadataTests, CurrentLevelSeedFollowsDepthAdvances)
{
    RunMetadata meta(7, 2024u);

    // depth starts at 1.
    std::uint32_t s1 = meta.GetCurrentLevelSeed();
    EXPECT_EQ(s1, meta.GetLevelSeed(1));

    meta.AdvanceDepth(); // depth = 2
    std::uint32_t s2 = meta.GetCurrentLevelSeed();
    EXPECT_EQ(s2, meta.GetLevelSeed(2));
    EXPECT_NE(s1, s2);

    meta.AdvanceDepth(); // depth = 3
    std::uint32_t s3 = meta.GetCurrentLevelSeed();
    EXPECT_EQ(s3, meta.GetLevelSeed(3));
    EXPECT_NE(s2, s3);
}