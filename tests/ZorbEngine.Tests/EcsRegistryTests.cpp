#include "pch.h"
#include "ECS/Entity.h"
#include "ECS/Registry.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;

struct Position
{
    int x;
    int y;
};

struct Velocity
{
    float vx;
    float vy;
};

TEST(EcsRegistryTests, NewRegistryHasNoEntities)
{
    Registry registry;

    EXPECT_EQ(0u, registry.GetEntityManager().GetAliveCount());
}

TEST(EcsRegistryTests, CanCreateEntityAndAddComponent)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(e));
    EXPECT_FALSE(registry.HasComponent<Position>(e));

    Position& p = registry.AddComponent<Position>(e, 5, 10);

    EXPECT_EQ(5, p.x);
    EXPECT_EQ(10, p.y);
    EXPECT_TRUE(registry.HasComponent<Position>(e));

    Position* pPtr = registry.GetComponent<Position>(e);
    ASSERT_NE(nullptr, pPtr);
    EXPECT_EQ(5, pPtr->x);
    EXPECT_EQ(10, pPtr->y);
}

TEST(EcsRegistryTests, RemoveComponentMakesHasFalseAndGetNull)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    registry.AddComponent<Position>(e, 1, 2);
    ASSERT_TRUE(registry.HasComponent<Position>(e));

    registry.RemoveComponent<Position>(e);

    EXPECT_FALSE(registry.HasComponent<Position>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Position>(e));
}

TEST(EcsRegistryTests, DestroyEntityRemovesComponentsAndMarksEntityDead)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    registry.AddComponent<Position>(e, 3, 4);

    ASSERT_TRUE(registry.GetEntityManager().IsAlive(e));
    ASSERT_TRUE(registry.HasComponent<Position>(e));

    registry.DestroyEntity(e);

    EXPECT_FALSE(registry.GetEntityManager().IsAlive(e));
    EXPECT_FALSE(registry.HasComponent<Position>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Position>(e));
}

TEST(EcsRegistryTests, EntityCanHaveMultipleComponentTypes)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    ASSERT_TRUE(registry.GetEntityManager().IsAlive(e));

    auto& p = registry.AddComponent<Position>(e, 1, 2);
    auto& v = registry.AddComponent<Velocity>(e, 3.0f, 4.0f);

    EXPECT_TRUE(registry.HasComponent<Position>(e));
    EXPECT_TRUE(registry.HasComponent<Velocity>(e));

    auto* pPtr = registry.GetComponent<Position>(e);
    auto* vPtr = registry.GetComponent<Velocity>(e);

    ASSERT_NE(nullptr, pPtr);
    ASSERT_NE(nullptr, vPtr);

    EXPECT_EQ(1, pPtr->x);
    EXPECT_EQ(2, pPtr->y);
    EXPECT_FLOAT_EQ(3.0f, vPtr->vx);
    EXPECT_FLOAT_EQ(4.0f, vPtr->vy);

    registry.DestroyEntity(e);

    EXPECT_FALSE(registry.GetEntityManager().IsAlive(e));
    EXPECT_FALSE(registry.HasComponent<Position>(e));
    EXPECT_FALSE(registry.HasComponent<Velocity>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Position>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Velocity>(e));
}

TEST(EcsRegistryTests, RemovingMissingComponentIsSafeNoCrashAndNoStateChange)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    ASSERT_TRUE(registry.GetEntityManager().IsAlive(e));

    // entity has no Position yet
    EXPECT_FALSE(registry.HasComponent<Position>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Position>(e));

    // removing a non-existent component should be a no-op
    EXPECT_NO_THROW(registry.RemoveComponent<Position>(e));

    EXPECT_FALSE(registry.HasComponent<Position>(e));
    EXPECT_EQ(nullptr, registry.GetComponent<Position>(e));
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(e));
}