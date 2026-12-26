#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(StatusEffectsComponentTests, DefaultStatusEffectsHaveNoActiveEntries)
{
    StatusEffects effects{};
    EXPECT_TRUE(effects.active.empty());
}

TEST(StatusEffectsComponentTests, StatusEffectCanBeConfiguredAsPoison)
{
    StatusEffect effect{};
    effect.kind = StatusEffectKind::Poison;
    effect.timeLeftSeconds = 5.0f;
    effect.intensity = 2.0f;

    EXPECT_EQ(StatusEffectKind::Poison, effect.kind);
    EXPECT_FLOAT_EQ(5.0f, effect.timeLeftSeconds);
    EXPECT_FLOAT_EQ(2.0f, effect.intensity);
}

TEST(StatusEffectsComponentTests, DefaultsForTimeAndIntensityAreReasonable)
{
    StatusEffect effect{};
    effect.kind = StatusEffectKind::Bleeding;

    EXPECT_EQ(StatusEffectKind::Bleeding, effect.kind);
    EXPECT_FLOAT_EQ(0.0f, effect.timeLeftSeconds);
    EXPECT_FLOAT_EQ(1.0f, effect.intensity);
}

TEST(StatusEffectsComponentTests, CanAttachStatusEffectsToEntity)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    StatusEffects effects{};
    registry.AddComponent<StatusEffects>(e, effects);

    auto* stored = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, stored);
    EXPECT_TRUE(stored->active.empty());

    // push multiple effects into the components vector
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 3.5f;
    poison.intensity = 1.5f;

    StatusEffect bleeding{};
    bleeding.kind = StatusEffectKind::Bleeding;
    bleeding.timeLeftSeconds = 10.0f;
    bleeding.intensity = 1.0f;

    stored->active.push_back(poison);
    stored->active.push_back(bleeding);

    ASSERT_EQ(2u, stored->active.size());
    EXPECT_EQ(StatusEffectKind::Poison, stored->active[0].kind);
    EXPECT_EQ(StatusEffectKind::Bleeding, stored->active[1].kind);
}