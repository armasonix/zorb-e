#include "pch.h"
#include "core/RaidDice.h"
#include "gtest/gtest.h"

using Zorb::Core::RaidDiceRoll;
using Zorb::Core::RaidScenarioTier;
using Zorb::Core::MapTotalToScenario;
using Zorb::Core::MapRollToScenario;

TEST(CoreRaidDiceTests, MapTotalToScenarioReturnsValidTierForAllTotalsInRange)
{
    for (int total = 2; total <= 40; ++total)
    {
        RaidScenarioTier tier = MapTotalToScenario(total);

        switch (tier)
        {
        case RaidScenarioTier::Catastrophic:
        case RaidScenarioTier::Hard:
        case RaidScenarioTier::Normal:
        case RaidScenarioTier::Favorable:
        case RaidScenarioTier::Jackpot:
            // ok
            break;
        default:
            FAIL() << "Invalid tier returned for total = " << total;
        }
    }
}

TEST(CoreRaidDiceTests, MapTotalToScenarioRespectsTierBoundariesAndClamps)
{
    // lower & upper bounds for each tier
    EXPECT_EQ(RaidScenarioTier::Catastrophic, MapTotalToScenario(2));
    EXPECT_EQ(RaidScenarioTier::Catastrophic, MapTotalToScenario(8));

    EXPECT_EQ(RaidScenarioTier::Hard, MapTotalToScenario(9));
    EXPECT_EQ(RaidScenarioTier::Hard, MapTotalToScenario(16));

    EXPECT_EQ(RaidScenarioTier::Normal, MapTotalToScenario(17));
    EXPECT_EQ(RaidScenarioTier::Normal, MapTotalToScenario(24));

    EXPECT_EQ(RaidScenarioTier::Favorable, MapTotalToScenario(25));
    EXPECT_EQ(RaidScenarioTier::Favorable, MapTotalToScenario(32));

    EXPECT_EQ(RaidScenarioTier::Jackpot, MapTotalToScenario(33));
    EXPECT_EQ(RaidScenarioTier::Jackpot, MapTotalToScenario(40));

    // clamp below 2 to the same result as 2
    EXPECT_EQ(MapTotalToScenario(2), MapTotalToScenario(1));
    EXPECT_EQ(MapTotalToScenario(2), MapTotalToScenario(0));
    EXPECT_EQ(MapTotalToScenario(2), MapTotalToScenario(-100));

    // clamp above 40 to the same result as 40
    EXPECT_EQ(MapTotalToScenario(40), MapTotalToScenario(41));
    EXPECT_EQ(MapTotalToScenario(40), MapTotalToScenario(1000));
}

TEST(CoreRaidDiceTests, MapRollToScenarioUsesRawTotalConsistently)
{
    RaidDiceRoll roll{};

    for (int total = 2; total <= 40; ++total)
    {
        roll.rawTotal = total;

        RaidScenarioTier tierFromTotal = MapTotalToScenario(total);
        RaidScenarioTier tierFromRoll = MapRollToScenario(roll);

        EXPECT_EQ(tierFromTotal, tierFromRoll)
            << "Mismatch for rawTotal = " << total;
    }
}