#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerControlSystem.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;

namespace
{
    class FakeInputSource : public IInputSource
    {
    public:
        InputState state;

        explicit FakeInputSource(const InputState& s)
            : state(s)
        {}

        InputState GetState() const override
        {
            return state;
        }
    };
}

TEST(PlayerControlSystemTests, SetsVelocityBasedOnInputForRegisteredPlayer)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    auto& vel = registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    InputState input{};
    input.moveRight = true;

    FakeInputSource inputSource(input);

    PlayerControlSystem system(5.0f); // speed = 5 units/sec
    system.SetInputSource(&inputSource);
    system.RegisterPlayer(player);

	system.Update(registry, 0.016f); // deltaTime does not matter for velocity setting

    EXPECT_FLOAT_EQ(5.0f, vel.vx);
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
}

TEST(PlayerControlSystemTests, NoInputSourceKeepsVelocityZero)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    auto& vel = registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    PlayerControlSystem system(10.0f);
    system.RegisterPlayer(player);

    system.Update(registry, 0.016f);

    EXPECT_FLOAT_EQ(0.0f, vel.vx);
    EXPECT_FLOAT_EQ(0.0f, vel.vy);
}

TEST(PlayerControlSystemTests, DiagonalInputSetsBothVelocityComponents)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    auto& vel = registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    InputState input{};
    input.moveUp = true;
    input.moveLeft = true;

    FakeInputSource inputSource(input);

    PlayerControlSystem system(3.0f);
    system.SetInputSource(&inputSource);
    system.RegisterPlayer(player);

    system.Update(registry, 0.016f);

    EXPECT_FLOAT_EQ(-3.0f, vel.vx);
    EXPECT_FLOAT_EQ(-3.0f, vel.vy);
}