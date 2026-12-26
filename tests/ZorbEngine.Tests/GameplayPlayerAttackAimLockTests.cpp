#include "pch.h"
#include "gtest/gtest.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Input/Input.h"
#include "World/TileMap.h"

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

    static Zorb::ECS::EntityId MakePlayer(Zorb::ECS::Registry& registry, float x, float y, CardinalDirection dir)
    {
        const auto e = registry.CreateEntity();
        registry.AddComponent<Position>(e, Position{ x, y });
        registry.AddComponent<PlayerTag>(e, PlayerTag{});
        registry.AddComponent<Faction>(e, Faction{ FactionType::Player });
        registry.AddComponent<PlayerAim>(e, PlayerAim{ dir });
        registry.AddComponent<AttackCooldown>(e, AttackCooldown{});
        return e;
    }

    static Zorb::ECS::EntityId MakeEnemy(Zorb::ECS::Registry& registry, float x, float y)
    {
        const auto e = registry.CreateEntity();
        registry.AddComponent<Position>(e, Position{ x, y });
        registry.AddComponent<Health>(e, Health{ 10, 10 });
        registry.AddComponent<Faction>(e, Faction{ FactionType::Enemy });
        return e;
    }
}

TEST(PlayerAttackAimLockTests, AimHeldPrefersTargetInAimDirection)
{
    Zorb::ECS::Registry registry;

    // Place inside room not on perimeter walls
    const auto player = MakePlayer(registry, 5.0f, 5.0f, CardinalDirection::Up);

    // Adjacent tiles inside the room
    const auto enemyUp = MakeEnemy(registry, 5.0f, 4.0f);
    const auto enemyRight = MakeEnemy(registry, 6.0f, 5.0f);

    MutableFakeInputSource input;
    input.state.attackPressed = true;

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(20, 20);

    PlayerAttackSystem sys(/*damagePerHit*/ 1, /*meleeRange*/ 2.0f);
    sys.SetInputSource(&input);
    sys.SetTileMap(&map);
    sys.RegisterPlayer(player);
    sys.RegisterTarget(enemyUp);
    sys.RegisterTarget(enemyRight);

    sys.Update(registry, 0.016f);

    EXPECT_TRUE(registry.HasComponent<Damage>(enemyUp));
    EXPECT_FALSE(registry.HasComponent<Damage>(enemyRight));
}

TEST(PlayerAttackAimLockTests, AimUsesDirectionForSingleTarget)
{
    Zorb::ECS::Registry registry;

    const auto player = MakePlayer(registry, 5.0f, 5.0f, CardinalDirection::Right);
    const auto enemyRight = MakeEnemy(registry, 6.0f, 5.0f);

    MutableFakeInputSource input;
    input.state.attackPressed = true;

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(20, 20);

    PlayerAttackSystem sys(/*damagePerHit*/ 1, /*meleeRange*/ 2.0f);
    sys.SetInputSource(&input);
    sys.SetTileMap(&map);
    sys.RegisterPlayer(player);
    sys.RegisterTarget(enemyRight);

    sys.Update(registry, 0.016f);

    EXPECT_TRUE(registry.HasComponent<Damage>(enemyRight));
}