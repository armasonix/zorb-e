#include "pch.h"
#include <SDL.h>
#include "PreRaidDiceGate.h"

using namespace Zorb;
using namespace Zorb::Gameplay;
using namespace Zorb::Render;
using namespace Zorb::Core;

bool Zorb::Demo::RunPreRaidDiceGate(
    Zorb::Platform::IWindow& window,
    SDL2RenderBackend& renderBackend,
    bool& quitApplication,
    RaidConfig& raidConfig,
    RunMetadata& runMetadata,
    const PerkDatabase& perkDb,
    const OwnedPerks& ownedPerks,
    RaidDiceRoll& outRaidRoll,
    RaidDiceModifierBreakdown& outDiceMods,
    int& outEffectiveTotal,
    RaidScenarioTier& outScenarioTier,
    RaidModifiers& outRaidMods)
{
    Zorb::Gameplay::RunPreRaidDiceGate(
        raidConfig,
        runMetadata,
        perkDb,
        ownedPerks);

    const RaidScenarioState& scenario = raidConfig.scenario;

    RaidDiceRoll             raidRoll = scenario.raidRoll;
    RaidDiceModifierBreakdown diceMods = scenario.diceMods;
    int                      effectiveTotal = scenario.effectiveTotal;
    RaidScenarioTier         scenarioTier = scenario.scenarioTier;
    RaidModifiers            raidMods = scenario.raidModifiers;

    outRaidRoll = raidRoll;
    outDiceMods = diceMods;
    outEffectiveTotal = effectiveTotal;
    outScenarioTier = scenarioTier;
    outRaidMods = raidMods;

    bool inScreen = true;
    while (inScreen && !quitApplication)
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
            {
                quitApplication = true;
                return false;
            }

            if (e.type == SDL_KEYDOWN)
            {
                switch (e.key.keysym.sym)
                {
                case SDLK_RETURN:
                case SDLK_SPACE:
                    inScreen = false;
                    break;

                case SDLK_ESCAPE:
                    return false;

                default:
                    break;
                }
            }
        }

        std::string title = "Zorb Demo - Pre-Raid Summary | ";
        title += "2d20 = ";
        title += std::to_string(raidRoll.d1);
        title += " + ";
        title += std::to_string(raidRoll.d2);
        title += " = ";
        title += std::to_string(raidRoll.rawTotal);
        title += " | mods: char=";
        title += std::to_string(diceMods.fromCharacterPerks);
        title += ", items=";
        title += std::to_string(diceMods.fromItemPerks);
        title += " | eff=";
        title += std::to_string(effectiveTotal);
        title += " | tier=";
        title += std::to_string(static_cast<int>(scenarioTier));
        title += "  (Enter: start, Esc: back to hub)";

        window.SetTitle(title);

        renderBackend.BeginFrame();
        renderBackend.Clear(Color::Black());

        Zorb::Platform::WindowSize size = window.GetSize();
        const float screenW = static_cast<float>(size.width);
        const float screenH = static_cast<float>(size.height);

        const float baseX = screenW * 0.5f - 260.0f;
        const float baseY = screenH * 0.5f - 40.0f;
        const float lineStep = 24.0f;

        Color textColor = Color::White();

        renderBackend.DrawText("Roll the Dice?", baseX, baseY + 0 * lineStep, textColor);

        {
            std::string line = "2d20: ";
            line += std::to_string(raidRoll.d1);
            line += " + ";
            line += std::to_string(raidRoll.d2);
            line += " = ";
            line += std::to_string(raidRoll.rawTotal);
            renderBackend.DrawText(line, baseX, baseY + 1 * lineStep, textColor);
        }

        {
            std::string line = "Mods: char=";
            line += std::to_string(diceMods.fromCharacterPerks);
            line += ", items=";
            line += std::to_string(diceMods.fromItemPerks);
            renderBackend.DrawText(line, baseX, baseY + 2 * lineStep, textColor);
        }

        {
            std::string line = "Effective total: ";
            line += std::to_string(effectiveTotal);
            line += "   Tier=";
            line += std::to_string(static_cast<int>(scenarioTier));
            renderBackend.DrawText(line, baseX, baseY + 3 * lineStep, textColor);
        }

        renderBackend.DrawText(
            "Enter: start raid    Esc: back to hub",
            baseX,
            baseY + 5 * lineStep,
            textColor);

        renderBackend.EndFrame();

        SDL_Delay(16);
    }

    return !quitApplication;
}