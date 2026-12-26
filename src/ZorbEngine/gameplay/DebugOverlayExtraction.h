#pragma once
#include <string>
#include <vector>
#include "ExtractionLoop.h"

namespace Zorb::Gameplay
{
    struct ExtractionOverlaySummary
    {
        std::vector<std::string> metaLines;
        std::vector<std::string> loadoutLines;
    };

    // build debug overlay Meta and Loadout sections
    // using extraction meta state and current raid config
    void BuildExtractionOverlaySummary(
        const ExtractionMetaState& meta,
        const RaidConfig* currentRaidConfig,
        ExtractionOverlaySummary& outSummary);
}