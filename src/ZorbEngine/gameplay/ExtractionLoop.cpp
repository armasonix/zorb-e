#include "pch.h"
#include <SDL.h>
#include "ExtractionLoop.h"
#include "RaidDiceModifiers.h"
#include "JigsawInventory.h"
#include "PerkTree.h"
#include "core/RunMetadata.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"

namespace Zorb::Gameplay
{
    void BuildStashTransferFromInventory(
        const std::vector<ItemKind>& inventoryItems,
        StashTransferResult& outTransfer)
    {
        outTransfer.extractedItems.clear();
        outTransfer.itemsTransferred = 0;
        outTransfer.itemsLost = 0;

        for (ItemKind kind : inventoryItems)
        {
            JigsawItemInstance inst{};
            inst.kind = kind;
            inst.shape = GetShapeForItemKind(kind);

            if (!inst.shape.IsValid() || inst.shape.IsEmpty())
            {
                // skip invalid zero-footprint items
                continue;
            }

            outTransfer.extractedItems.push_back(inst);
        }

        outTransfer.itemsTransferred =
            static_cast<int>(outTransfer.extractedItems.size());
    }

    bool RunHubSession(ExtractionMetaState& /*meta*/,
        RaidConfig& outConfig)
    {
        // minimal stub that always starts a raid with default config.
        outConfig = RaidConfig{};
        return true;
    }

    RaidOutcome RunRaidSession(const ExtractionMetaState& /*meta*/,
        const RaidConfig&          /*raidConfig*/,
        Zorb::Core::RunMetadata&   /*runMetadata*/,
        StashTransferResult& outTransfer)
    {
        // clears transfer stats and returns Aborted outcome
        outTransfer.itemsTransferred = 0;
        outTransfer.itemsLost = 0;

        RaidOutcome outcome{};
        outcome.type = RaidOutcomeType::Aborted;
        return outcome;
    }

    RaidOutcome MakeRaidOutcomeFromExitFlags(bool reachedExtractionTile,
        bool playerDied) noexcept
    {
        RaidOutcome result{};

        if (playerDied)
        {
            result.type = RaidOutcomeType::Killed;
        }
        else if (reachedExtractionTile)
        {
            result.type = RaidOutcomeType::Extracted;
        }
        else
        {
            result.type = RaidOutcomeType::Aborted;
        }

        return result;
    }

    void ApplyRaidOutcomeToMeta(ExtractionMetaState& meta,
        const RaidOutcome& outcome,
        const StashTransferResult& transfer)
    {
        if (outcome.type == RaidOutcomeType::None)
        {
            return;
        }

        meta.metaRunIndex += 1;
        meta.lastOutcome = outcome.type;

        if (transfer.itemsTransferred > 0)
        {
            meta.totalItemsExtracted += static_cast<std::uint32_t>(transfer.itemsTransferred);
        }

        if (transfer.itemsLost > 0)
        {
            meta.totalItemsLost += static_cast<std::uint32_t>(transfer.itemsLost);
        }


        switch (outcome.type)
        {
        case RaidOutcomeType::Extracted:
        {
            // on extract transfer loot from the raid to the meta.stash using jigsaw rules

            for (const JigsawItemInstance& item : transfer.extractedItems)
            {
                int placeX = 0;
                int placeY = 0;

                // if cant find place, item falls to the floor and gets lost
                if (!FindFreeSpot(meta.stash.grid, item, placeX, placeY))
                {
                    continue;
                }

                const int itemIndex = static_cast<int>(meta.stash.items.size());
                meta.stash.items.push_back(item);

                if (!Place(meta.stash.grid, meta.stash.items, itemIndex, placeX, placeY))
                {
                    meta.stash.items.pop_back();
                }
            }

            break;
        }

        case RaidOutcomeType::Killed:
        case RaidOutcomeType::Aborted:
            // upon death, all raid loot is lost stash does not change
            break;

        case RaidOutcomeType::None:
            break;
        }
    }

    bool RunPreRaidDiceGate(RaidConfig& raidConfig,
        Zorb::Core::RunMetadata& runMetadata,
        const PerkDatabase& perkDb,
        const OwnedPerks& ownedPerks)
    {
        using namespace Zorb::Core;

        // for repeated raids in one session use the current depth clamp to 1 for zero or neg values
        int depth = runMetadata.currentDepth;
        if (depth <= 0)
            depth = 1;

        RaidDiceRoll raidRoll =
            runMetadata.RollRaidDiceForDepth(depth);

        SDL_Log("[PRE-RAID] depth=%d seed=%u d1=%d d2=%d raw=%d",
            depth,
            runMetadata.GetRaidDiceSeed(depth),
            raidRoll.d1,
            raidRoll.d2,
            raidRoll.rawTotal);

        RaidDiceModifierBreakdown diceMods =
            ComputeRaidDiceModifierBreakdown(
                &ownedPerks,
                nullptr,   // no perks
                perkDb);

        int effectiveTotal = raidRoll.rawTotal + diceMods.Total();
        if (effectiveTotal < 2)  effectiveTotal = 2;
        if (effectiveTotal > 40) effectiveTotal = 40;

        RaidScenarioTier scenarioTier =
            MapTotalToScenario(effectiveTotal);

        RaidModifiers raidMods =
            MakeRaidModifiers(scenarioTier);

        raidConfig.scenario.raidRoll = raidRoll;
        raidConfig.scenario.diceMods = diceMods;
        raidConfig.scenario.effectiveTotal = effectiveTotal;
        raidConfig.scenario.scenarioTier = scenarioTier;
        raidConfig.scenario.raidModifiers = raidMods;

        return true;
    }
}