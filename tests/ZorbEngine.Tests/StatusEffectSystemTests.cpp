#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/StatusEffectSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(StatusEffectSystemTests, AppliesPoisonDamageOverTime)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Health health{};
    health.current = 100;
    health.max = 100;
    registry.AddComponent<Health>(e, health);

    StatusEffects effects{};
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 5.0f;
    poison.intensity = 2.0f;
    effects.active.push_back(poison);
    registry.AddComponent<StatusEffects>(e, effects);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    const float dt = 1.0f;
    system.Update(registry, dt);

    auto* storedHealth = registry.GetComponent<Health>(e);
    auto* storedEffects = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, storedHealth);
    ASSERT_NE(nullptr, storedEffects);
    ASSERT_EQ(1u, storedEffects->active.size());

    // base 1 hp/sec * intensity 2 * 1s = 2 damage
    EXPECT_EQ(98, storedHealth->current);
    EXPECT_NEAR(4.0f, storedEffects->active[0].timeLeftSeconds, 1e-4f);
}

TEST(StatusEffectSystemTests, AppliesBleedingDamageOverTime)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Health health{};
    health.current = 100;
    health.max = 100;
    registry.AddComponent<Health>(e, health);

    StatusEffects effects{};
    StatusEffect bleeding{};
    bleeding.kind = StatusEffectKind::Bleeding;
    bleeding.timeLeftSeconds = 5.0f;
    bleeding.intensity = 1.0f;
    effects.active.push_back(bleeding);
    registry.AddComponent<StatusEffects>(e, effects);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    const float dt = 1.0f;
    system.Update(registry, dt);

    auto* storedHealth = registry.GetComponent<Health>(e);
    auto* storedEffects = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, storedHealth);
    ASSERT_NE(nullptr, storedEffects);
    ASSERT_EQ(1u, storedEffects->active.size());

    // base 3 hp/sec * intensity 1 * 1s = 3 damage
    EXPECT_EQ(97, storedHealth->current);
    EXPECT_NEAR(4.0f, storedEffects->active[0].timeLeftSeconds, 1e-4f);
}

TEST(StatusEffectSystemTests, RemovesExpiredEffects)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Health health{};
    health.current = 50;
    health.max = 50;
    registry.AddComponent<Health>(e, health);

    StatusEffects effects{};
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 1.0f;
    poison.intensity = 1.0f;
    effects.active.push_back(poison);
    registry.AddComponent<StatusEffects>(e, effects);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    const float dt = 2.0f;
    system.Update(registry, dt);

    auto* storedEffects = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, storedEffects);

    EXPECT_TRUE(storedEffects->active.empty());
}

TEST(StatusEffectSystemTests, DoesNothingWhenDeltaTimeNonPositive)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Health health{};
    health.current = 75;
    health.max = 75;
    registry.AddComponent<Health>(e, health);

    StatusEffects effects{};
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 5.0f;
    poison.intensity = 1.0f;
    effects.active.push_back(poison);
    registry.AddComponent<StatusEffects>(e, effects);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    system.Update(registry, 0.0f);
    system.Update(registry, -1.0f);

    auto* storedHealth = registry.GetComponent<Health>(e);
    auto* storedEffects = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, storedHealth);
    ASSERT_NE(nullptr, storedEffects);
    ASSERT_EQ(1u, storedEffects->active.size());

    EXPECT_EQ(75, storedHealth->current);
    EXPECT_NEAR(5.0f, storedEffects->active[0].timeLeftSeconds, 1e-4f);
}

TEST(StatusEffectSystemTests, IgnoresEntitiesWithoutStatusEffects)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Health health{};
    health.current = 100;
    health.max = 100;
    registry.AddComponent<Health>(e, health);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    system.Update(registry, 1.0f);

    auto* storedHealth = registry.GetComponent<Health>(e);
    ASSERT_NE(nullptr, storedHealth);
    EXPECT_EQ(100, storedHealth->current);
}

TEST(StatusEffectSystemTests, IgnoresDamageWhenHealthMissingButTicksDuration)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    StatusEffects effects{};
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 5.0f;
    poison.intensity = 1.0f;
    effects.active.push_back(poison);
    registry.AddComponent<StatusEffects>(e, effects);

    StatusEffectSystem system;
    system.RegisterEntity(e);

    const float dt = 1.0f;
    system.Update(registry, dt);

    auto* storedEffects = registry.GetComponent<StatusEffects>(e);
    ASSERT_NE(nullptr, storedEffects);
    ASSERT_EQ(1u, storedEffects->active.size());
    EXPECT_NEAR(4.0f, storedEffects->active[0].timeLeftSeconds, 1e-4f);
}