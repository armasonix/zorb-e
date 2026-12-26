#include "pch.h"
#include "gtest/gtest.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerControlSystem.h"
#include "Input/Input.h"
#include "Input/EdgeInputSource.h"

using namespace Zorb::Gameplay;
using namespace Zorb::Input;

namespace
{
    class MutableFakeInputSource : public IInputSource
    {
    public:
        InputState state{};
        InputState GetState() const override { return state; }
    };
}

TEST(PlayerAimTests, AimDirFollowsMovementWhenAltNotHeld)
{
    Zorb::ECS::Registry registry;

    const auto player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<PlayerAim>(player, PlayerAim{}); // default dir

    MutableFakeInputSource inner;
    EdgeInputSource input(&inner);

    PlayerControlSystem sys(100.0f);
    sys.SetInputSource(&input);
    sys.RegisterPlayer(player);

    inner.state.moveRight = true;
    inner.state.aimHeld = false;

    sys.Update(registry, 0.016f);

    auto* aim = registry.GetComponent<PlayerAim>(player);
    ASSERT_NE(aim, nullptr);
    EXPECT_EQ(aim->dir, CardinalDirection::Right);
}

TEST(PlayerAimTests, AimDirDoesNotChangeWhileAltHeld)
{
    Zorb::ECS::Registry registry;

    const auto player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });

    MutableFakeInputSource inner;
    EdgeInputSource input(&inner);

    PlayerControlSystem sys(100.0f);
    sys.SetInputSource(&input);
    sys.RegisterPlayer(player);

    // try to move up while aiming -> should NOT change dir
    inner.state.moveUp = true;
    inner.state.aimHeld = true;

    sys.Update(registry, 0.016f);

    auto* aim = registry.GetComponent<PlayerAim>(player);
    ASSERT_NE(aim, nullptr);
    EXPECT_EQ(aim->dir, CardinalDirection::Right);
}