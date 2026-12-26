#pragma once
#include <cstdint>
#include "Stash.h"
#include "Missions.h"
#include "RaidLoadout.h"
#include "RaidDiceModifiers.h"
#include "JigsawInventory.h"
#include "PerkTree.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "core/RunMetadata.h"


namespace Zorb::Core
{
    struct RunMetadata;
}

namespace Zorb::Gameplay
{
    enum class RaidOutcomeType
    {
        None,
        Extracted,
        Killed,
        Aborted
    };

    struct RaidOutcome
    {
        RaidOutcomeType type{ RaidOutcomeType::Aborted };
    };

    // helper map final raid flags -> RaidOutcome.
    // playerDied == true -> Killed
    // else if reachedExtractionTile == true -> Extracted
    // else -> Aborted (quit / disconnected / not started).
    RaidOutcome MakeRaidOutcomeFromExitFlags(bool reachedExtractionTile,
        bool playerDied) noexcept;

    // result of moving items from raid containers to stash
    struct StashTransferResult
    {
        // list of items the player finished the raid with contents of pockets or backpack
        std::vector<JigsawItemInstance> extractedItems;

        int itemsTransferred = 0;
        int itemsLost = 0;
    };

    // build StashTransferResult from a flat list of ItemKind values
    void BuildStashTransferFromInventory(
        const std::vector<ItemKind>& inventoryItems,
        StashTransferResult& outTransfer);

    struct RaidScenarioState
    {
        Zorb::Core::RaidDiceRoll      raidRoll;
        RaidDiceModifierBreakdown     diceMods;
        Zorb::Core::RaidScenarioTier  scenarioTier;
        Zorb::Core::RaidModifiers     raidModifiers;
        int                           effectiveTotal = 0;
    };

    // configuration for a single raid run location, loadout, scenario
    struct RaidConfig
    {
        int missionId = 0;

        MissionDescriptor mission{};
        RaidLoadout       loadout{};
        RaidScenarioState scenario{};
    };

    static constexpr int kMaxAcceptedQuests = 8;

    struct AcceptedHubQuest
    {
        int kind = 0;
        int giverId = 0;
    };

    // meta-layer state that persists across multiple raids in single session
    struct ExtractionMetaState
    {
        StashState      stash{};
        std::uint32_t   metaRunIndex = 0;     // number of completed raids
        std::uint32_t   totalItemsExtracted = 0;
        std::uint32_t   totalItemsLost = 0;
        RaidOutcomeType lastOutcome = RaidOutcomeType::None;
        int             credits = 100;
        int             questKills = 0;
        int             questKillGoal = 3;
        int             keysFound = 0;
        int             doorsOpened = 0;
        int             bossKilled = 0;
        int             artifactFound = 0;
        int             exitOpened = 0;
        bool            extractReady = false;
        AcceptedHubQuest acceptedQuests[kMaxAcceptedQuests]{};
        int             acceptedQuestCount = 0;
        int             turnedInQuestMask = 0;
    };

    bool RunHubSession(ExtractionMetaState& meta,
        RaidConfig& outConfig);

    RaidOutcome RunRaidSession(const ExtractionMetaState& meta,
        const RaidConfig& raidConfig,
        Zorb::Core::RunMetadata& runMetadata,
        StashTransferResult& outTransfer);

    // applies a finished raid outcome to meta state
    // metaRunIndex increments for any outcome
    // lastOutcome is updated
    // totalItemsExtracted and totalItemsLost only grow
    void ApplyRaidOutcomeToMeta(ExtractionMetaState& meta,
        const RaidOutcome& outcome,
        const StashTransferResult& transfer);

    // pre-raid dice gate
    // rolls 2d20 with RunMetadata/RaidDice
    // applies perk-based modifiers with RaidDiceModifierBreakdown
    // clamps effective total to [2..40]
    // maps to scenario tier and RaidModifiers
    // stores everything in raidConfig.scenario
    bool RunPreRaidDiceGate(RaidConfig& raidConfig,
        Zorb::Core::RunMetadata& runMetadata,
        const PerkDatabase& perkDb,
        const OwnedPerks& ownedPerks);
}