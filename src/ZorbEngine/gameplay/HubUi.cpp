#include "pch.h"
#include "HubUi.h"

namespace Zorb::Gameplay
{
    namespace
    {
        int WrapIndex(int index, int count) noexcept
        {
            if (count <= 0)
            {
                return 0;
            }

            while (index < 0)
            {
                index += count;
            }

            while (index >= count)
            {
                index -= count;
            }

            return index;
        }
    }

    HubUiAction StepHubUiState(HubUiState& state,
        const Zorb::Input::InputState& input,
        const std::vector<NpcIdentity>& traders)
    {
        HubUiAction action = HubUiAction::None;

        switch (state.screen)
        {
        case HubScreenKind::MainMenu:
        {
            const int menuCount = static_cast<int>(HubMainMenuItem::Count);
            if (input.moveUp)
            {
                state.mainMenuIndex = WrapIndex(state.mainMenuIndex - 1, menuCount);
            }
            if (input.moveDown)
            {
                state.mainMenuIndex = WrapIndex(state.mainMenuIndex + 1, menuCount);
            }

            if (input.confirmPressed)
            {
                if (state.mainMenuIndex ==
                    static_cast<int>(HubMainMenuItem::Traders))
                {
                    state.screen = HubScreenKind::TradersList;
                    state.tradersListIndex = 0;
                    state.traderEntryIndex = 0;
                    state.selectedTrader.reset();
                }
            }
            break;
        }
        case HubScreenKind::TradersList:
        {
            const int traderCount = static_cast<int>(traders.size());
            if (input.moveUp && traderCount > 0)
            {
                state.tradersListIndex =
                    WrapIndex(state.tradersListIndex - 1, traderCount);
            }
            if (input.moveDown && traderCount > 0)
            {
                state.tradersListIndex =
                    WrapIndex(state.tradersListIndex + 1, traderCount);
            }

            if (input.confirmPressed && traderCount > 0)
            {
                const int idx = WrapIndex(state.tradersListIndex, traderCount);
                state.selectedTrader = traders[static_cast<std::size_t>(idx)].id;
                state.traderEntryIndex = 0;
                state.screen = HubScreenKind::TraderEntry;
            }
            else if (input.cancelPressed)
            {
                state.screen = HubScreenKind::MainMenu;
            }
            break;
        }
        case HubScreenKind::TraderEntry:
        {
            const int entryCount = static_cast<int>(HubTraderEntryItem::Count);
            if (input.moveUp)
            {
                state.traderEntryIndex =
                    WrapIndex(state.traderEntryIndex - 1, entryCount);
            }
            if (input.moveDown)
            {
                state.traderEntryIndex =
                    WrapIndex(state.traderEntryIndex + 1, entryCount);
            }

            if (input.confirmPressed)
            {
                if (state.traderEntryIndex ==
                    static_cast<int>(HubTraderEntryItem::Trade))
                {
                    action = HubUiAction::ShowTradeStub;
                }
                else if (state.traderEntryIndex ==
                    static_cast<int>(HubTraderEntryItem::Quests))
                {
                    action = HubUiAction::ShowQuestsStub;
                }
                else if (state.traderEntryIndex ==
                    static_cast<int>(HubTraderEntryItem::Back))
                {
                    state.screen = HubScreenKind::TradersList;
                }
            }
            else if (input.cancelPressed)
            {
                state.screen = HubScreenKind::TradersList;
            }
            break;
        }
        }

        return action;
    }
}