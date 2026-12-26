#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "core/DebugOverlay.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Core;

TEST(GameplayDebugOverlayAiTests, AddsAiSectionWhenAiComponentsPresentOnPlayer)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 2.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });
    registry.AddComponent<Inventory>(player, Inventory{});
    registry.AddComponent<SurvivalStats>(player, SurvivalStats{});

    AiState aiState{};
    aiState.state = AiStateKind::Chase;
    aiState.timeInState = 1.5f;
    aiState.lastKnownPlayerX = 5.0f;
    aiState.lastKnownPlayerY = 7.0f;
    registry.AddComponent<AiState>(player, aiState);

    AiPerception perceive{};
    perceive.visionRadius = 6.0f;
    perceive.hearingRadius = 4.0f;
    perceive.seesPlayer = true;
    perceive.heardNoiseRecently = true;
    perceive.timeSinceLastSighting = 0.0f;
    registry.AddComponent<AiPerception>(player, perceive);

    AiGroupId group{};
    group.groupId = 42;
    registry.AddComponent<AiGroupId>(player, group);

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,   // runMetadata
        nullptr,   // fov
        nullptr,   // worldTime
        nullptr,   // raidRoll
        nullptr,   // raidMods
        nullptr,   // raidDiceMods
        nullptr);  // raidScenario

    const auto& sections = state.GetSections();
    const DebugOverlaySection* aiSection = nullptr;

    for (const auto& sec : sections)
    {
        if (sec.title == "AI")
        {
            aiSection = &sec;
            break;
        }
    }

    ASSERT_NE(nullptr, aiSection);
    ASSERT_GE(aiSection->lines.size(), 4u);

    const auto& l0 = aiSection->lines[0];
    EXPECT_NE(l0.find("State:"), std::string::npos);
    EXPECT_NE(l0.find("Chase"), std::string::npos);

    const auto& l1 = aiSection->lines[1];
    EXPECT_NE(l1.find("Vision:"), std::string::npos);
    EXPECT_NE(l1.find("r="), std::string::npos);
    EXPECT_NE(l1.find("sees=true"), std::string::npos);

    const auto& l2 = aiSection->lines[2];
    EXPECT_NE(l2.find("Hearing:"), std::string::npos);
    EXPECT_NE(l2.find("r="), std::string::npos);
    EXPECT_NE(l2.find("heard=true"), std::string::npos);

    bool foundLastSeen = false;
    bool foundGroup = false;

    for (const auto& line : aiSection->lines)
    {
        if (line.find("LastSeen:") != std::string::npos)
        {
            foundLastSeen = true;
            EXPECT_NE(line.find("(5,7)"), std::string::npos);
        }
        if (line.find("Group:") != std::string::npos)
        {
            foundGroup = true;
            EXPECT_NE(line.find("42"), std::string::npos);
        }
    }

    EXPECT_TRUE(foundLastSeen);
    EXPECT_TRUE(foundGroup);
}

TEST(GameplayDebugOverlayAiTests, DoesNotAddAiSectionWhenNoAiComponents)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,   // runMetadata
        nullptr,   // fov
        nullptr,   // worldTime
        nullptr,   // raidRoll
        nullptr,   // raidMods
        nullptr,   // raidDiceMods
        nullptr);  // raidScenario

    const auto& sections = state.GetSections();
    for (const auto& sec : sections)
    {
        EXPECT_NE("AI", sec.title);
    }
}