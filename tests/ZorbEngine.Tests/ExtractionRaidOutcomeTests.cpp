#include "pch.h"
#include "Gameplay/ExtractionLoop.h"   // RaidOutcome / MakeRaidOutcomeFromExitFlags
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(ExtractionRaidOutcomeTests, ExitTileProducesExtractedOutcome)
{
    // reached extraction, player alive
    const bool reachedExtractionTile = true;
    const bool playerDied = false;

    RaidOutcome outcome = MakeRaidOutcomeFromExitFlags(reachedExtractionTile, playerDied);

    EXPECT_EQ(RaidOutcomeType::Extracted, outcome.type);
}

TEST(ExtractionRaidOutcomeTests, DeathProducesKilledOutcome)
{
    // player died, regardless of extraction
    const bool reachedExtractionTile = false;
    const bool playerDied = true;

    RaidOutcome outcome = MakeRaidOutcomeFromExitFlags(reachedExtractionTile, playerDied);

    EXPECT_EQ(RaidOutcomeType::Killed, outcome.type);
}

TEST(ExtractionRaidOutcomeTests, NeitherExitNorDeathProducesAbortedOutcome)
{
    const bool reachedExtractionTile = false;
    const bool playerDied = false;

    RaidOutcome outcome = MakeRaidOutcomeFromExitFlags(reachedExtractionTile, playerDied);

    EXPECT_EQ(RaidOutcomeType::Aborted, outcome.type);
}

TEST(ExtractionRaidOutcomeTests, DeathWinsIfBothFlagsAccidentallyTrue)
{
    // if both flags are ever true, death takes precedence
    const bool reachedExtractionTile = true;
    const bool playerDied = true;

    RaidOutcome outcome = MakeRaidOutcomeFromExitFlags(reachedExtractionTile, playerDied);

    EXPECT_EQ(RaidOutcomeType::Killed, outcome.type);
}