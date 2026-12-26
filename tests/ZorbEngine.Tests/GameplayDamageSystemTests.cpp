#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DamageSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(DamageSystemTests, AppliesDamageAndClampsAtZero)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    auto& h = registry.AddComponent<Health>(e, Health{ 10, 10 });
    registry.AddComponent<Damage>(e, Damage{ 3 });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DamageSystem>();
    system.RegisterEntity(e);

    // first run: 10 -> 7
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, h.current);

    // second run: damage again 10
    registry.AddComponent<Damage>(e, Damage{ 10 });
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(0, h.current);
}

TEST(DamageSystemTests, RemovesDamageComponentAfterApplying)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    registry.AddComponent<Health>(e, Health{ 5, 5 });
    registry.AddComponent<Damage>(e, Damage{ 2 });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DamageSystem>();
    system.RegisterEntity(e);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_FALSE(registry.HasComponent<Damage>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Damage>(e));
}

TEST(DamageSystemTests, IgnoresEntitiesWithoutHealthOrDamage)
{
    Registry registry;

    EntityId onlyHealth = registry.CreateEntity();
    registry.AddComponent<Health>(onlyHealth, Health{ 10, 10 });

    EntityId onlyDamage = registry.CreateEntity();
    registry.AddComponent<Damage>(onlyDamage, Damage{ 5 });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DamageSystem>();
    system.RegisterEntity(onlyHealth);
    system.RegisterEntity(onlyDamage);

    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.016f));

    // health not change, Damage of an entity without Health is not touch
    auto* h = registry.GetComponent<Health>(onlyHealth);
    ASSERT_NE(nullptr, h);
    EXPECT_EQ(10, h->current);
    EXPECT_TRUE(registry.HasComponent<Damage>(onlyDamage));
}

TEST(DamageSystemTests, AppliesAndClearsDamageRequestEvent)
{
    Registry registry;

    EntityId target = registry.CreateEntity();
    auto& health = registry.AddComponent<Health>(target, Health{ 10, 10 });

    EntityId source = registry.CreateEntity();

    EntityId requestEntity = registry.CreateEntity();
    registry.AddComponent<DamageRequest>(requestEntity,
        DamageRequest{ 4, source, target });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DamageSystem>();

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(6, health.current);
    EXPECT_FALSE(registry.HasComponent<DamageRequest>(requestEntity));
    EXPECT_FALSE(registry.GetEntityManager().IsAlive(requestEntity));
}