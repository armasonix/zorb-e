#include "pch.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "gtest/gtest.h"
#include <vector>

using namespace Zorb::Gameplay;

namespace
{
    // simple test version of perk identifiers
    enum class TestPerkId
    {
        Positive,
        Negative
    };

    // test "OwnedPerks" - the owned field is sufficient
    struct TestOwnedPerks
    {
        std::vector<TestPerkId> owned;
    };

    // testing a perk definition with a single raidDiceDelta field
    struct TestPerkDefinition
    {
        int raidDiceDelta = 0;
    };

    // minimum perk base for testing
    struct TestPerkDatabase
    {
        TestPerkDefinition positive;
        TestPerkDefinition negative;

        const TestPerkDefinition* Find(TestPerkId id) const noexcept
        {
            switch (id)
            {
            case TestPerkId::Positive: return &positive;
            case TestPerkId::Negative: return &negative;
            default:                   return nullptr;
            }
        }
    };
} // namespace

TEST(GameplayRaidDiceModifierTests, NoPerksMeansZeroModifiers)
{
    TestPerkDatabase db;
    db.positive.raidDiceDelta = +3;
    db.negative.raidDiceDelta = -2;

    RaidDiceModifierBreakdown breakdown =
        ComputeRaidDiceModifierBreakdown<TestOwnedPerks, TestPerkDatabase>(
            nullptr,   // characterPerks
            nullptr,   // itemPerks
            db);

    EXPECT_EQ(0, breakdown.fromCharacterPerks);
    EXPECT_EQ(0, breakdown.fromItemPerks);
    EXPECT_EQ(0, breakdown.Total());
}

TEST(GameplayRaidDiceModifierTests, SinglePositivePerkAddsToCharacterBreakdown)
{
    TestPerkDatabase db;
    db.positive.raidDiceDelta = +3;
    db.negative.raidDiceDelta = -2;

    TestOwnedPerks charPerks;
    charPerks.owned.push_back(TestPerkId::Positive);

    RaidDiceModifierBreakdown breakdown =
        ComputeRaidDiceModifierBreakdown<TestOwnedPerks, TestPerkDatabase>(
            &charPerks,
            nullptr,
            db);

    EXPECT_EQ(+3, breakdown.fromCharacterPerks);
    EXPECT_EQ(0, breakdown.fromItemPerks);
    EXPECT_EQ(+3, breakdown.Total());
}

TEST(GameplayRaidDiceModifierTests, SingleNegativePerkSubtractsFromCharacterBreakdown)
{
    TestPerkDatabase db;
    db.positive.raidDiceDelta = +3;
    db.negative.raidDiceDelta = -4;

    TestOwnedPerks charPerks;
    charPerks.owned.push_back(TestPerkId::Negative);

    RaidDiceModifierBreakdown breakdown =
        ComputeRaidDiceModifierBreakdown<TestOwnedPerks, TestPerkDatabase>(
            &charPerks,
            nullptr,
            db);

    EXPECT_EQ(-4, breakdown.fromCharacterPerks);
    EXPECT_EQ(0, breakdown.fromItemPerks);
    EXPECT_EQ(-4, breakdown.Total());
}

TEST(GameplayRaidDiceModifierTests, CharacterAndItemPerksAreTrackedSeparately)
{
    TestPerkDatabase db;
    db.positive.raidDiceDelta = +5;
    db.negative.raidDiceDelta = -2;

    TestOwnedPerks charPerks;
    charPerks.owned.push_back(TestPerkId::Positive);

    TestOwnedPerks itemPerks;
    itemPerks.owned.push_back(TestPerkId::Negative);

    RaidDiceModifierBreakdown breakdown =
        ComputeRaidDiceModifierBreakdown<TestOwnedPerks, TestPerkDatabase>(
            &charPerks,
            &itemPerks,
            db);

    EXPECT_EQ(+5, breakdown.fromCharacterPerks);
    EXPECT_EQ(-2, breakdown.fromItemPerks);
    EXPECT_EQ(+3, breakdown.Total());
}

TEST(GameplayRaidDiceModifierTests, MultiplePerksAccumulateToSingleSum)
{
    TestPerkDatabase db;
    db.positive.raidDiceDelta = +3;
    db.negative.raidDiceDelta = -1;

    TestOwnedPerks charPerks;
    charPerks.owned.push_back(TestPerkId::Positive);
    charPerks.owned.push_back(TestPerkId::Positive);
    charPerks.owned.push_back(TestPerkId::Negative);

    RaidDiceModifierBreakdown breakdown =
        ComputeRaidDiceModifierBreakdown<TestOwnedPerks, TestPerkDatabase>(
            &charPerks,
            nullptr,
            db);

    // 3 + 3 - 1 = 5
    EXPECT_EQ(5, breakdown.fromCharacterPerks);
    EXPECT_EQ(0, breakdown.fromItemPerks);
    EXPECT_EQ(5, breakdown.Total());
}