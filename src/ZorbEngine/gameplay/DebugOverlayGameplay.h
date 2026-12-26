#pragma once
#include "ECS/Registry.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "ExtractionLoop.h"
#include "DebugOverlayExtraction.h"
#include "World/FovGrid.h"
#include "core/DebugOverlay.h"
#include "core/RunMetadata.h"
#include "core/WorldTime.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "RaidDiceModifiers.h"

namespace Zorb::Gameplay
{
    // Builds DebugOverlayState from game data
    // player HP / position / inventory / survival stats
    // runMetadata (run, depth, seed)
    // 2d20 raid roll + scenario modifiers
    // FOV statistics visible / explored
    // WorldTime seconds / minutes / hours

    void BuildGameplayDebugOverlay(
        Zorb::Core::DebugOverlayState& state,
        Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId playerId,
        const Zorb::Core::RunMetadata* runMetadata,
        const Zorb::World::FovGrid* fov,
        const Zorb::Core::WorldTime* worldTime,
        const Zorb::Core::RaidDiceRoll* raidRoll,
        const Zorb::Core::RaidModifiers* raidMods,
        const Zorb::Gameplay::RaidDiceModifierBreakdown* raidDiceMods,
        const Zorb::Core::RaidScenarioTier* raidScenario,
        int effectiveRaidTotal = 0);

    void FillExtractionOverlay(
        Zorb::Core::DebugOverlayState& state,
        const ExtractionMetaState& meta,
        const RaidConfig* currentRaidConfig);
}