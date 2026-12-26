#pragma once
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/Missions.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "core/RunMetadata.h"

namespace Zorb::Demo
{
    // raid start log: run, depth, location, 2d20, modifiers, tier
    void LogRaidStart(
        const Zorb::Core::RunMetadata& runMetadata,
        const Zorb::Gameplay::RaidConfig& raidConfig,
        const Zorb::Core::RaidDiceRoll& raidRoll,
        const Zorb::Gameplay::RaidDiceModifierBreakdown& diceMods,
        int                                              effectiveTotal,
        Zorb::Core::RaidScenarioTier                     scenarioTier);

    // raid end log location, outcome, how many items were transferred/lost
    void LogRaidEnd(
        const Zorb::Gameplay::RaidConfig& raidConfig,
        const Zorb::Gameplay::RaidOutcome& outcome,
        const Zorb::Gameplay::StashTransferResult& transfer);
}