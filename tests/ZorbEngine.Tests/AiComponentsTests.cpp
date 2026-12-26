#include "pch.h"
#include "gtest/gtest.h"
#include "ECS/Registry.h"
#include "gameplay/Components.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(AiComponentsTests, AiStateDefaultsToIdleAndZeroedTimers)
{
    AiState s{};

    EXPECT_EQ(AiStateKind::Idle, s.state);
    EXPECT_FLOAT_EQ(0.0f, s.timeInState);
    EXPECT_FLOAT_EQ(0.0f, s.lastKnownPlayerX);
    EXPECT_FLOAT_EQ(0.0f, s.lastKnownPlayerY);
}

TEST(AiComponentsTests, AiPerceptionDefaultsToReasonableRadiiAndFlags)
{
    AiPerception p{};

    EXPECT_GT(p.visionRadius, 0.0f);
    EXPECT_GT(p.hearingRadius, 0.0f);
    EXPECT_FALSE(p.seesPlayer);
    EXPECT_FALSE(p.heardNoiseRecently);
    EXPECT_FLOAT_EQ(0.0f, p.timeSinceLastSighting);
}

TEST(AiComponentsTests, AiComponentsCanBeRegisteredInRegistry)
{
    Registry registry;
    EntityId enemy = registry.CreateEntity();

    // add AI-related components to a single entity.
    auto& state = registry.AddComponent<AiState>(enemy);
    auto& perception = registry.AddComponent<AiPerception>(enemy);
    auto& group = registry.AddComponent<AiGroupId>(enemy);
    auto& route = registry.AddComponent<PatrolRoute>(enemy);

    (void)state;
    (void)perception;
    (void)group;
    (void)route;

    EXPECT_TRUE(registry.HasComponent<AiState>(enemy));
    EXPECT_TRUE(registry.HasComponent<AiPerception>(enemy));
    EXPECT_TRUE(registry.HasComponent<AiGroupId>(enemy));
    EXPECT_TRUE(registry.HasComponent<PatrolRoute>(enemy));

    // components should be retrievable and non-null.
    EXPECT_NE(nullptr, registry.GetComponent<AiState>(enemy));
    EXPECT_NE(nullptr, registry.GetComponent<AiPerception>(enemy));
    EXPECT_NE(nullptr, registry.GetComponent<AiGroupId>(enemy));
    EXPECT_NE(nullptr, registry.GetComponent<PatrolRoute>(enemy));
}
