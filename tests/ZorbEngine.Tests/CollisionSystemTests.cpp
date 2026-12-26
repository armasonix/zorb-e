#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/CollisionSystem.h"
#include "World/TileMap.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(CollisionSystemTests, MovesIntoEmptyTile)
{
	// map 3x3 with all walkable tiles
    TileMap map(3, 3);

    Registry registry;
    EntityId e = registry.CreateEntity();

    auto& pos = registry.AddComponent<Position>(e, Position{ 1.0f, 1.0f });
    auto& vel = registry.AddComponent<Velocity>(e, Velocity{ 1.0f, 0.0f });

    CollisionSystem system(map);
    system.RegisterEntity(e);

	// deltaTime = 1.0 -> trt offset (1.0, 0.0)
    system.Update(registry, 1.0f);

    EXPECT_FLOAT_EQ(2.0f, pos.x);
    EXPECT_FLOAT_EQ(1.0f, pos.y);
}

TEST(CollisionSystemTests, BlocksMovementIntoWallTile)
{
	// map 3x3 with a wall at (1,1)
    TileMap map(3, 3);
    map.SetTile(1, 1, TileType::Wall, false);

    Registry registry;
    EntityId e = registry.CreateEntity();

	auto& pos = registry.AddComponent<Position>(e, Position{ 1.0f, 0.0f }); // under wall
	auto& vel = registry.AddComponent<Velocity>(e, Velocity{ 0.0f, 1.0f }); // moving down

    CollisionSystem system(map);
    system.RegisterEntity(e);

	// deltaTime = 1.0 -> "new" position would be (1.0, 1.0) which is a wall
    system.Update(registry, 1.0f);

	// expected to stay in place
    EXPECT_FLOAT_EQ(1.0f, pos.x);
    EXPECT_FLOAT_EQ(0.0f, pos.y);
}

TEST(CollisionSystemTests, DoesNothingIfEntityHasNoVelocityOrPosition)
{
    TileMap map(2, 2);
    Registry registry;

    EntityId e = registry.CreateEntity();
	// without Position and Velocity components

    CollisionSystem system(map);
    system.RegisterEntity(e);

    EXPECT_NO_FATAL_FAILURE(system.Update(registry, 1.0f));
}