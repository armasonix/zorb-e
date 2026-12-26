#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/EnemyAttackSystem.h"
#include "Gameplay/DamageSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(EnemyAttackSystemTests, EnemyAdjacentToPlayerCreatesDamageOnPlayer)
{
    Registry registry;

    // player at 5,5
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    auto& playerHealth = registry.AddComponent<Health>(player, Health{ 10, 10 });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy at 6,5 next tile
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    SystemScheduler scheduler;
    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(2 /*damagePerHit*/, 1.1f /*meleeRange*/);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(enemy);
    damageSystem.RegisterEntity(player);

    // first update enemy must deal damage
    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(8, playerHealth.current);
    EXPECT_FALSE(registry.HasComponent<Damage>(player)); // DamageSystem has already applied damage
}

TEST(EnemyAttackSystemTests, EnemyTooFarFromPlayerDoesNotAttack)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    auto& playerHealth = registry.AddComponent<Health>(player, Health{ 10, 10 });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // enemy too far
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 5.0f, 5.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    SystemScheduler scheduler;
    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(2, 1.1f);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(enemy);
    damageSystem.RegisterEntity(player);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(10, playerHealth.current);
    EXPECT_FALSE(registry.HasComponent<Damage>(player));
}

TEST(EnemyAttackSystemTests, MultipleEnemiesCanDamagePlayer)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    auto& playerHealth = registry.AddComponent<Health>(player, Health{ 20, 20 });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // two enemies next to the player
    EntityId e1 = registry.CreateEntity();
    registry.AddComponent<Position>(e1, Position{ 6.0f, 5.0f });
    registry.AddComponent<EnemyTag>(e1, EnemyTag{});
    registry.AddComponent<Faction>(e1, Faction{ FactionType::Enemy });

    EntityId e2 = registry.CreateEntity();
    registry.AddComponent<Position>(e2, Position{ 5.0f, 6.0f });
    registry.AddComponent<EnemyTag>(e2, EnemyTag{});
    registry.AddComponent<Faction>(e2, Faction{ FactionType::Enemy });

    SystemScheduler scheduler;
    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(3, 1.1f);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(e1);
    enemyAttack.RegisterEnemy(e2);
    damageSystem.RegisterEntity(player);

    scheduler.UpdateAll(registry, 0.016f);

    // two hits by 3 -> 6 damage
    EXPECT_EQ(14, playerHealth.current);
}

TEST(EnemyAttackSystemTests, IgnoresWhenPlayerLacksHealthOrPosition)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    // only PlayerTag / Faction, without Health / Position
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    SystemScheduler scheduler;
    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(2, 1.1f);

    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(enemy);

    EXPECT_NO_FATAL_FAILURE(scheduler.UpdateAll(registry, 0.016f));
}