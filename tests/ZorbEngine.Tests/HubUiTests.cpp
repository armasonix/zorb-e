#include "pch.h"
#include "Gameplay/HubTradersRoster.h"
#include "Gameplay/HubUi.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;
using namespace Zorb::Input;

TEST(HubUiTests, HubUi_WhenSelectTradersFromMainMenu_OpensTradersList)
{
    HubUiState state{};
    state.mainMenuIndex = static_cast<int>(HubMainMenuItem::Traders);

    InputState input{};
    input.confirmPressed = true;

    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::TradersList, state.screen);
    EXPECT_EQ(HubUiAction::None, action);
}

TEST(HubUiTests, HubUi_WhenSelectTraderFromList_OpensTraderEntryWithThatNpcId)
{
    HubUiState state{};
    state.screen = HubScreenKind::TradersList;
    state.tradersListIndex = 1;

    InputState input{};
    input.confirmPressed = true;

    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::TraderEntry, state.screen);
    ASSERT_TRUE(state.selectedTrader.has_value());
    EXPECT_EQ(traders[1].id, state.selectedTrader.value());
    EXPECT_EQ(HubUiAction::None, action);
}

TEST(HubUiTests, HubUi_WhenPressEscInTradersList_ReturnsToMainMenu)
{
    HubUiState state{};
    state.screen = HubScreenKind::TradersList;

    InputState input{};
    input.cancelPressed = true;

    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::MainMenu, state.screen);
    EXPECT_EQ(HubUiAction::None, action);
}

TEST(HubUiTests, HubUi_WhenPressEscInTraderEntry_ReturnsToTradersList)
{
    HubUiState state{};
    state.screen = HubScreenKind::TraderEntry;
    state.selectedTrader = NpcId{ 2001 };

    InputState input{};
    input.cancelPressed = true;

    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::TradersList, state.screen);
    EXPECT_EQ(HubUiAction::None, action);
}

TEST(HubUiTests, HubUi_WhenSelectTradeFromEntry_ReturnsTradeAction)
{
    HubUiState state{};
    state.screen = HubScreenKind::TraderEntry;
    state.traderEntryIndex = static_cast<int>(HubTraderEntryItem::Trade);

    InputState input{};
    input.confirmPressed = true;

    const std::vector<NpcIdentity> traders = BuildHubTradersRoster();

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::TraderEntry, state.screen);
    EXPECT_EQ(HubUiAction::ShowTradeStub, action);
}

TEST(HubUiTests, HubUi_WhenTradersListEmpty_IgnoresMovementAndConfirm)
{
    HubUiState state{};
    state.screen = HubScreenKind::TradersList;
    state.tradersListIndex = 2;

    InputState input{};
    input.moveUp = true;
    input.confirmPressed = true;

    const std::vector<NpcIdentity> traders{};

    HubUiAction action = StepHubUiState(state, input, traders);

    EXPECT_EQ(HubScreenKind::TradersList, state.screen);
    EXPECT_FALSE(state.selectedTrader.has_value());
    EXPECT_EQ(2, state.tradersListIndex);
    EXPECT_EQ(HubUiAction::None, action);
}