#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/LocomotionSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(LocomotionSystemTests, MovesRegisteredEntityByVelocityAndDeltaTime)
{
    Registry registry;

    // create an entity with position and speed
    EntityId e = registry.CreateEntity();
    auto& pos = registry.AddComponent<Position>(e, Position{ 0.0f, 0.0f });
    registry.AddComponent<Velocity>(e, Velocity{ 10.0f, -5.0f });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LocomotionSystem>();

    system.RegisterEntity(e);

    // deltaTime = 0.1 -> dx = 1.0, dy = -0.5
    scheduler.UpdateAll(registry, 0.1f);

    EXPECT_FLOAT_EQ(1.0f, pos.x);
    EXPECT_FLOAT_EQ(-0.5f, pos.y);
}

TEST(LocomotionSystemTests, IgnoresEntitiesWithoutRequiredComponents)
{
    Registry registry;

    // entity without components
    EntityId e = registry.CreateEntity();

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<LocomotionSystem>();

    system.RegisterEntity(e);

    // if the component is missing, the system simply does nothing and does not crash.
    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.2f));
}