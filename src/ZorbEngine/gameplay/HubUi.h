#pragma once
#include "Components.h"
#include "Input/Input.h"
#include <optional>
#include <vector>

namespace Zorb::Gameplay
{
    enum class HubScreenKind
    {
        MainMenu,
        TradersList,
        TraderEntry
    };

    enum class HubMainMenuItem : int
    {
        Stash = 0,
        Loadout,
        Location,
        StartRaid,
        Traders,
        Quit,
        Count
    };

    enum class HubTraderEntryItem : int
    {
        Trade = 0,
        Quests,
        Back,
        Count
    };

    enum class HubUiAction
    {
        None,
        ShowTradeStub,
        ShowQuestsStub
    };

    struct HubUiState
    {
        HubScreenKind screen{ HubScreenKind::MainMenu };
        int mainMenuIndex{ 0 };
        int tradersListIndex{ 0 };
        int traderEntryIndex{ 0 };
        std::optional<NpcId> selectedTrader{};
    };

    HubUiAction StepHubUiState(HubUiState& state,
        const Zorb::Input::InputState& input,
        const std::vector<NpcIdentity>& traders);
}