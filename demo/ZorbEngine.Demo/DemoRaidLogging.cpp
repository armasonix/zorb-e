#include "pch.h"
#include "DemoRaidLogging.h"
#include "core/Logger.h"
#include <string>

using namespace Zorb;
using namespace Zorb::Gameplay;
using namespace Zorb::Core;

namespace
{
    const char* OutcomeToString(RaidOutcomeType type)
    {
        switch (type)
        {
        case RaidOutcomeType::Extracted: return "Extracted";
        case RaidOutcomeType::Killed:    return "Killed";
        case RaidOutcomeType::Aborted:   return "Aborted";
        default:                         return "None";
        }
    }

    const char* LocationName(const RaidConfig& cfg)
    {
        if (cfg.mission.name && cfg.mission.name[0] != '\0')
            return cfg.mission.name;
        return "<none>";
    }
}

void Zorb::Demo::LogRaidStart(
    const RunMetadata& runMetadata,
    const RaidConfig& raidConfig,
    const RaidDiceRoll& raidRoll,
    const RaidDiceModifierBreakdown& diceMods,
    int                                  effectiveTotal,
    RaidScenarioTier                     scenarioTier)
{
    const char* locName = LocationName(raidConfig);

    LogInfo(
        "[RAID] start: run=" + std::to_string(runMetadata.runIndex)
        + " depth=" + std::to_string(runMetadata.currentDepth)
        + " loc=\"" + locName + "\""
        + " 2d20=" + std::to_string(raidRoll.d1) + "+" + std::to_string(raidRoll.d2)
        + "=" + std::to_string(raidRoll.rawTotal)
        + " mods(char=" + std::to_string(diceMods.fromCharacterPerks)
        + ",items=" + std::to_string(diceMods.fromItemPerks) + ")"
        + " eff=" + std::to_string(effectiveTotal)
        + " tier=" + std::to_string(static_cast<int>(scenarioTier)));
}

void Zorb::Demo::LogRaidEnd(
    const RaidConfig& raidConfig,
    const RaidOutcome& outcome,
    const StashTransferResult& transfer)
{
    const char* locName = LocationName(raidConfig);

    LogInfo(
        "[RAID] end: loc=\"" + std::string(locName) + "\""
        + " outcome=" + OutcomeToString(outcome.type)
        + " transferred=" + std::to_string(transfer.itemsTransferred)
        + " lost=" + std::to_string(transfer.itemsLost));
}
