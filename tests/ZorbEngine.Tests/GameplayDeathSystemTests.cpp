#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DeathSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(DeathSystemTests, TagsEntityAsDeadWhenHealthZero)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    registry.AddComponent<Health>(e, Health{ 0, 10 });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DeathSystem>();
    system.RegisterEntity(e);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_TRUE(registry.HasComponent<DeadTag>(e));
}

TEST(DeathSystemTests, TagsEntityWhenHealthDropsToZero)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    auto& h = registry.AddComponent<Health>(e, Health{ 5, 5 });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DeathSystem>();
    system.RegisterEntity(e);

    // simulate that somewhere else health has dropped to zero
    h.current = 0;

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_TRUE(registry.HasComponent<DeadTag>(e));
}

TEST(DeathSystemTests, DoesNotCrashForAlreadyDeadEntities)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    registry.AddComponent<Health>(e, Health{ 0, 10 });
    registry.AddComponent<DeadTag>(e, DeadTag{});

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DeathSystem>();
    system.RegisterEntity(e);

    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.016f));
    EXPECT_TRUE(registry.HasComponent<DeadTag>(e));
}

TEST(DeathSystemTests, IgnoresEntitiesWithoutHealth)
{
    Registry registry;
    EntityId e = registry.CreateEntity();

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<DeathSystem>();
    system.RegisterEntity(e);

    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.016f));
    EXPECT_FALSE(registry.HasComponent<DeadTag>(e));
}