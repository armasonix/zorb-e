#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/DamageSystem.h"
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

        InputState GetState() const override
        {
            return state;
        }
    };
}

TEST(PlayerAttackSystemTests, CreatesDamageOnEnemyInMeleeRangeOnAttackPress)
{
    Registry registry;

    // player at 5,5
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });

    // aim + cooldown
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });
    registry.AddComponent<AttackCooldown>(player, AttackCooldown{});

    // enemy at 6,5 next tile
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FakeInputSource input;
    input.state.attackHeld = true;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3 /*damagePerHit*/, 1.1f /*meleeRange*/);
    attackSystem.SetInputSource(&input);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);
    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(10, 10);
    attackSystem.SetTileMap(&map);

    scheduler.UpdateAll(registry, 0.016f);

    auto* dmg = registry.GetComponent<Damage>(enemy);
    ASSERT_NE(nullptr, dmg);
    EXPECT_EQ(3, dmg->amount);

    // player should not take damage
    EXPECT_FALSE(registry.HasComponent<Damage>(player));
}

TEST(PlayerAttackSystemTests, DoesNotAttackEnemyOutOfRange)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });
    registry.AddComponent<AttackCooldown>(player, AttackCooldown{});

    // too far
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 10.0f, 10.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FakeInputSource input;
    input.state.attackHeld = true;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3, 1.1f);
    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(20, 20);
    attackSystem.SetTileMap(&map);
    attackSystem.SetInputSource(&input);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_FALSE(registry.HasComponent<Damage>(enemy));
}

TEST(PlayerAttackSystemTests, AppliesDamageOnlyOncePerKeyPress)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });

    // aim + cooldown with 0 cooldownSeconds for legacy behavior
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });
    auto& cd = registry.AddComponent<AttackCooldown>(player, AttackCooldown{});
    cd.cooldownSeconds = 0.0f;

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    auto& health = registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FakeInputSource input;

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(10, 10);

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3, 1.1f);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    attackSystem.SetInputSource(&input);
    attackSystem.SetTileMap(&map);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);
    damageSystem.RegisterEntity(enemy);

    // first frame init attack -> one blow
    input.state.attackHeld = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current); // 10 - 3

    // hold attack new frames should not cause damage
    scheduler.UpdateAll(registry, 0.016f);
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current);

    // release attack
    input.state.attackHeld = false;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current);

    // attack again one more blow
    input.state.attackHeld = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(4, health.current);
}