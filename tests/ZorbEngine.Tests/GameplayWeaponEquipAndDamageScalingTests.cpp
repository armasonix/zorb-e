#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/WeaponEquipSystem.h"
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

// check that WeaponEquipSystem takes weapons from the inventory and creates/updates EquippedWeapon
TEST(WeaponEquipSystemTests, EquipsSwordFromInventory)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // player has both a potion and a weapon
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});
    inventory.items.push_back(ItemKind::HealthPotion);
    inventory.items.push_back(ItemKind::Sword);

    SystemScheduler scheduler;
    auto& equipSystem = scheduler.AddSystem<WeaponEquipSystem>();
    equipSystem.RegisterPlayer(player);

    scheduler.UpdateAll(registry, 0.016f);

    auto* weapon = registry.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(nullptr, weapon);

    EXPECT_EQ(ItemKind::Sword, weapon->kind);
    EXPECT_EQ(2, weapon->bonusDamage); // see the mapping implementation for Sword
    EXPECT_FLOAT_EQ(1.0f, weapon->damageMultiplier);
}

// without EquippedWeapon, damage remains base.
TEST(WeaponDamageScalingTests, UsesBaseDamageWhenNoWeaponEquipped)
{
    Registry registry;

    // player
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });

    // cooldown with zero seconds
    auto& cd = registry.AddComponent<AttackCooldown>(player, AttackCooldown{});
    cd.cooldownSeconds = 0.0f;

    // enemy nearby
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    auto& enemyHealth = registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FakeInputSource input;
    input.state.attackHeld = true;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3 /* baseDamage */, 1.1f /* range */);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(10, 10);
    attackSystem.SetTileMap(&map);
    attackSystem.SetInputSource(&input);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);
    damageSystem.RegisterEntity(enemy);

    scheduler.UpdateAll(registry, 0.016f);

    // unarmed damage = 3
    EXPECT_EQ(7, enemyHealth.current);
}

// EquippedWeapon increases damage
TEST(WeaponDamageScalingTests, ScalesDamageWithEquippedWeapon)
{
    Registry registry;

    // player
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });

    // cooldown with zero seconds
    auto& cd = registry.AddComponent<AttackCooldown>(player, AttackCooldown{});
    cd.cooldownSeconds = 0.0f;

    // enemy nearby
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    auto& enemyHealth = registry.AddComponent<Health>(enemy, Health{ 20, 20 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    // equipped weapon: Axe type, multiplier 2.0, no bonus
    auto& weapon = registry.AddComponent<EquippedWeapon>(player, EquippedWeapon{});
    weapon.kind = ItemKind::Axe;
    weapon.bonusDamage = 0;
    weapon.damageMultiplier = 2.0f;

    FakeInputSource input;
    input.state.attackHeld = true;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(4 /* baseDamage */, 1.1f /* range */);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(10, 10);
    attackSystem.SetTileMap(&map);
    attackSystem.SetInputSource(&input);
    attackSystem.RegisterPlayer(player);
    attackSystem.RegisterTarget(enemy);
    damageSystem.RegisterEntity(enemy);

    scheduler.UpdateAll(registry, 0.016f);

    // baseDamage = 4, multiplier 2.0 -> total damage: 8
    EXPECT_EQ(12, enemyHealth.current);
}