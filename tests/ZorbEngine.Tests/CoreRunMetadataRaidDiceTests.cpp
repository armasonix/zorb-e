#include "pch.h"
#include "core/RunMetadata.h"
#include "core/RaidDice.h"
#include "gtest/gtest.h"

using Zorb::Core::RunMetadata;
using Zorb::Core::RaidDiceRoll;

TEST(CoreRunMetadataRaidDiceTests, RollsStayInRangeAndVaryAcrossCalls)
{
    RunMetadata run;

    const int depth = 1;

    const auto first = run.RollRaidDiceForDepth(depth);

    auto assertInRange = [](const auto& r)
        {
            EXPECT_GE(r.d1, 1);
            EXPECT_LE(r.d1, 20);
            EXPECT_GE(r.d2, 1);
            EXPECT_LE(r.d2, 20);
            EXPECT_EQ(r.rawTotal, r.d1 + r.d2);
            EXPECT_GE(r.rawTotal, 2);
            EXPECT_LE(r.rawTotal, 40);
        };

    assertInRange(first);

    bool sawDifferent = false;

    // Large enough to be practically non-flaky for "random each call" behavior
    for (int i = 0; i < 64; ++i)
    {
        const auto r = run.RollRaidDiceForDepth(depth);
        assertInRange(r);

        if (r.d1 != first.d1 || r.d2 != first.d2)
        {
            sawDifferent = true;
        }
    }

    EXPECT_TRUE(sawDifferent);
}

TEST(CoreRunMetadataRaidDiceTests, DifferentDepthOrRunIndexProduceDifferentSeeds)
{
    RunMetadata metaA(1, 123u);
    RunMetadata metaB(2, 123u);

    std::uint32_t seedA_depth1 = metaA.GetRaidDiceSeed(1);
    std::uint32_t seedA_depth2 = metaA.GetRaidDiceSeed(2);
    std::uint32_t seedB_depth1 = metaB.GetRaidDiceSeed(1);

    // depth influences seed
    EXPECT_NE(seedA_depth1, seedA_depth2);

    // runIndex influences seed
    EXPECT_NE(seedA_depth1, seedB_depth1);
}

TEST(CoreRunMetadataRaidDiceTests, RollsAreInExpectedRange)
{
    RunMetadata meta(3, 999u);

    for (int depth = 1; depth <= 5; ++depth)
    {
        RaidDiceRoll roll = meta.RollRaidDiceForDepth(depth);

        // each die is 1..20
        EXPECT_GE(roll.d1, 1);
        EXPECT_LE(roll.d1, 20);

        EXPECT_GE(roll.d2, 1);
        EXPECT_LE(roll.d2, 20);

        // rawTotal = d1 + d2 and 2..40
        EXPECT_EQ(roll.rawTotal, roll.d1 + roll.d2);
        EXPECT_GE(roll.rawTotal, 2);
        EXPECT_LE(roll.rawTotal, 40);
    }
}