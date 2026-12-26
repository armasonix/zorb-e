#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/ProjectileSystem.h"
#include "World/TileMap.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;

TEST(ProjectileSystemTests, ProjectileHitsEnemyAndRequestsDamage)
{
    TileMap map(8, 8);
    Registry registry;

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 4.0f, 2.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });

    EntityId shot = registry.CreateEntity();
    registry.AddComponent<Position>(shot, Position{ 2.0f, 2.0f });
    registry.AddComponent<Projectile>(shot, Projectile{ 8.0f, 0.0f, 4, kInvalidEntityId, 6.0f });

    ProjectileSystem system(map);
    system.Update(registry, 0.25f);

    int requests = 0;
    registry.ForEach<DamageRequest>([&](EntityId, DamageRequest& request)
        {
            requests++;
            EXPECT_EQ(4, request.amount);
            EXPECT_EQ(enemy, request.target);
        });
    EXPECT_EQ(1, requests);
    EXPECT_EQ(nullptr, registry.GetComponent<Projectile>(shot));
}

TEST(ProjectileSystemTests, WallStopsProjectile)
{
    TileMap map(6, 6);
    map.SetTile(3, 2, TileType::Wall, false);

    Registry registry;
    EntityId shot = registry.CreateEntity();
    registry.AddComponent<Position>(shot, Position{ 2.0f, 2.0f });
    registry.AddComponent<Projectile>(shot, Projectile{ 4.0f, 0.0f, 2, kInvalidEntityId, 6.0f });

    ProjectileSystem system(map);
    system.Update(registry, 0.25f);

    EXPECT_EQ(nullptr, registry.GetComponent<Projectile>(shot));
    int requests = 0;
    registry.ForEach<DamageRequest>([&](EntityId, DamageRequest&) { requests++; });
    EXPECT_EQ(0, requests);
}

TEST(ProjectileSystemTests, EnemyShotDamagesPlayer)
{
    TileMap map(8, 8);
    Registry registry;

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 1.0f, 1.0f });

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Position>(player, Position{ 4.0f, 1.0f });
    registry.AddComponent<Health>(player, Health{ 20, 20 });

    EntityId shot = registry.CreateEntity();
    registry.AddComponent<Position>(shot, Position{ 2.0f, 1.0f });
    registry.AddComponent<Projectile>(shot, Projectile{ 8.0f, 0.0f, 5, enemy, 6.0f });

    ProjectileSystem system(map);
    system.Update(registry, 0.25f);

    int requests = 0;
    registry.ForEach<DamageRequest>([&](EntityId, DamageRequest& request)
        {
            requests++;
            EXPECT_EQ(player, request.target);
            EXPECT_EQ(enemy, request.source);
            EXPECT_EQ(5, request.amount);
        });
    EXPECT_EQ(1, requests);
}