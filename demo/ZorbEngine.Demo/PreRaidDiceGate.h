#pragma once
#include "Platform/Window.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/PerkTree.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "Render/SDL2RenderBackend.h"
#include "core/RunMetadata.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"

namespace Zorb::Demo
{
    bool RunPreRaidDiceGate(
        Zorb::Platform::IWindow& window,
        Zorb::Render::SDL2RenderBackend& renderBackend,
        bool& quitApplication,
        Zorb::Gameplay::RaidConfig& raidConfig,
        Zorb::Core::RunMetadata& runMetadata,
        const Zorb::Gameplay::PerkDatabase& perkDb,
        const Zorb::Gameplay::OwnedPerks& ownedPerks,
        Zorb::Core::RaidDiceRoll& outRaidRoll,
        Zorb::Gameplay::RaidDiceModifierBreakdown& outDiceMods,
        int& outEffectiveTotal,
        Zorb::Core::RaidScenarioTier& outScenarioTier,
        Zorb::Core::RaidModifiers& outRaidMods);
}