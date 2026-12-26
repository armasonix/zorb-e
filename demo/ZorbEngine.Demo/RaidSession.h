#pragma once
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/Components.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "Gameplay/Missions.h"
#include "Platform/Window.h"
#include "Render/SDL2RenderBackend.h"
#include "Render/DebugOverlayRenderer.h"
#include "Audio/SDLAudioBackend.h"
#include "Audio/AudioBackend.h"
#include "Input/Input.h"
#include "core/DebugOverlay.h"
#include "core/RunMetadata.h"
#include "core/WorldTime.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"

namespace Zorb::Demo
{
    Zorb::Gameplay::RaidOutcome RunRaidSession(
        Zorb::Platform::IWindow& window,
        int                                      windowWidth,
        int                                      windowHeight,
        Zorb::Render::SDL2RenderBackend& renderBackend,
        Zorb::Audio::SDLAudioBackend& audioBackend,
        Zorb::Input::IInputSource& inputSource,
        Zorb::Core::DebugOverlayState& debugOverlayState,
        Zorb::Render::DebugOverlayRenderer& debugOverlayRenderer,
        bool& quitApplication,
        Zorb::Gameplay::ExtractionMetaState& extractionMeta,
        Zorb::Gameplay::RaidConfig& raidConfig,
        Zorb::Core::RunMetadata& runMetadata,
        Zorb::Core::WorldTime& worldTime,
        const Zorb::Core::RaidDiceRoll& raidRoll,
        const Zorb::Gameplay::RaidDiceModifierBreakdown& diceMods,
        int                                      effectiveTotal,
        Zorb::Core::RaidScenarioTier             scenarioTier,
        Zorb::Core::RaidModifiers                raidMods,
        Zorb::Gameplay::RpgAttributes& rpgStateAttrs,
        Zorb::Gameplay::RpgProgression& rpgStateProg,
        Zorb::Gameplay::OwnedPerks& rpgStatePerks,
        Zorb::Gameplay::Health& hubHealth,
        Zorb::Gameplay::StatusEffects& hubStatus,
        bool& hubHealthInitialized,
        Zorb::Gameplay::StashTransferResult& outTransfer);
}