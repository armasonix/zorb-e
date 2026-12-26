#include "pch.h"
#include "DebugOverlayExtraction.h"
#include "Stash.h"
#include "JigsawInventory.h"
#include "RaidLoadout.h"
#include <sstream>

namespace Zorb::Gameplay
{
    using Zorb::Gameplay::JigsawGrid;
    using Zorb::Gameplay::JigsawGridSlot;

    namespace
    {
        const char* ToString(RaidOutcomeType outcome)
        {
            switch (outcome)
            {
            case RaidOutcomeType::Extracted: return "Extracted";
            case RaidOutcomeType::Killed:    return "Killed";
            case RaidOutcomeType::Aborted:   return "Aborted";
            default:                         return "None";
            }
        }

        std::string FormatStashLine(const StashState& stash)
        {
            const JigsawGrid& grid = stash.grid;
            const int cellsTotal = grid.width * grid.height;

            int cellsUsed = 0;
            if (grid.IsValid())
            {
                for (const auto& slot : grid.slots)
                {
                    if (slot.occupied)
                        ++cellsUsed;
                }
            }

            const std::size_t items = stash.items.size();

            std::ostringstream oss;
            oss << "Stash     : used=" << cellsUsed << "/" << cellsTotal
                << ", items=" << items;
            return oss.str();
        }

        std::string FormatLastLootLine(const ExtractionMetaState& meta)
        {
            std::ostringstream oss;
            oss << "Last loot : transferred=" << meta.totalItemsExtracted
                << ", lost=" << meta.totalItemsLost;
            return oss.str();
        }

        void AppendMetaLines(const ExtractionMetaState& meta,
            std::vector<std::string>& dst)
        {
            std::ostringstream ossRun;
            ossRun << "Run#      : " << meta.metaRunIndex;
            dst.push_back(ossRun.str());

            dst.push_back(FormatStashLine(meta.stash));

            std::ostringstream ossOutcome;
            ossOutcome << "Last raid : " << ToString(meta.lastOutcome);
            dst.push_back(ossOutcome.str());

            dst.push_back(FormatLastLootLine(meta));
        }

        std::string FormatContainerLine(const char* label,
            const ContainerInstance& c)
        {
            std::ostringstream oss;
            oss << label << " : ";
            if (!c.grid.IsValid() || c.grid.width <= 0 || c.grid.height <= 0)
            {
                oss << "none";
                return oss.str();
            }

            oss << c.grid.width << "x" << c.grid.height
                << " cells, items=" << c.items.size();
            return oss.str();
        }

        void AppendLoadoutLines(const RaidConfig* cfg,
            std::vector<std::string>& dst)
        {
            if (!cfg)
                return;

            const RaidLoadout& l = cfg->loadout;

            std::string locationName = "<none>";
            if (cfg->mission.name && cfg->mission.name[0] != '\0')
                locationName = cfg->mission.name;

            std::ostringstream ossLoc;
            ossLoc << "Location : " << locationName;
            dst.push_back(ossLoc.str());

            dst.push_back(FormatContainerLine("Backpack", l.backpack));
            dst.push_back(FormatContainerLine("ChestRig", l.chestRig));
            dst.push_back(FormatContainerLine("Pockets ", l.pockets));
        }
    } // namespace

    void BuildExtractionOverlaySummary(
        const ExtractionMetaState& meta,
        const RaidConfig* currentRaidConfig,
        ExtractionOverlaySummary& outSummary)
    {
        outSummary.metaLines.clear();
        outSummary.loadoutLines.clear();

        AppendMetaLines(meta, outSummary.metaLines);
        AppendLoadoutLines(currentRaidConfig, outSummary.loadoutLines);
    }
}