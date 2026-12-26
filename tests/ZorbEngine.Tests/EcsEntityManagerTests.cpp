#include "pch.h"
#include "gtest/gtest.h"
#include "ECS/Entity.h"

using namespace Zorb;
using namespace Zorb::ECS;

TEST(EcsEntityManagerTests, NewlyCreatedManagerHasNoEntities)
{
    EntityManager manager;

    EXPECT_EQ(0u, manager.GetAliveCount());
}

TEST(EcsEntityManagerTests, CreateEntityReturnsAliveEntity)
{
    EntityManager manager;

    EntityId e = manager.CreateEntity();

    EXPECT_TRUE(manager.IsAlive(e));
    EXPECT_EQ(1u, manager.GetAliveCount());
}

TEST(EcsEntityManagerTests, DestroyEntityMarksItAsDeadAndDecrementsCount)
{
    EntityManager manager;

    EntityId e = manager.CreateEntity();
    ASSERT_TRUE(manager.IsAlive(e));
    ASSERT_EQ(1u, manager.GetAliveCount());

    manager.DestroyEntity(e);

    EXPECT_FALSE(manager.IsAlive(e));
    EXPECT_EQ(0u, manager.GetAliveCount());
}

TEST(EcsEntityManagerTests, ReusingEntityIndexBumpsGeneration)
{
    EntityManager manager;

    EntityId first = manager.CreateEntity();
    manager.DestroyEntity(first);

    EntityId second = manager.CreateEntity();

    // index can be reused, generation must change
    EXPECT_EQ(first.index, second.index);
    EXPECT_NE(first.generation, second.generation);

    EXPECT_FALSE(manager.IsAlive(first));
    EXPECT_TRUE(manager.IsAlive(second));
}

TEST(EcsEntityManagerTests, DestroyingInvalidOrDeadEntityIsSafe)
{
    EntityManager manager;

    EntityId e = manager.CreateEntity();
    manager.DestroyEntity(e);

    // re-deletion should not fail
    EXPECT_NO_THROW(manager.DestroyEntity(e));
}