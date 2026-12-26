#include "pch.h"
#include "Gameplay/Components.h"
#include "Gameplay/InteractionRange.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(GameplayInteractableRangeTests, InRangeWhenManhattanDistanceWithinRadius)
{
    Position player{ 5.0f, 5.0f };
    Position npc{ 6.0f, 5.0f };

    EXPECT_TRUE(IsWithinInteractRange(player, npc, 1.1f));
}

TEST(GameplayInteractableRangeTests, OutOfRangeWhenManhattanDistanceExceedsRadius)
{
    Position player{ 5.0f, 5.0f };
    Position npc{ 7.0f, 5.0f };

    EXPECT_FALSE(IsWithinInteractRange(player, npc, 1.1f));
}