#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/EnemyRangedAttackSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(EnemyRangedAttackTests, DoesNotShootBeyondRange)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 20.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 1.0f, 1.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<AiPerception>(enemy, AiPerception{});
    registry.GetComponent<AiPerception>(enemy)->seesPlayer = true;
    RangedAttack ranged{};
    ranged.rangeTiles = 6.0f;
    ranged.timeUntilShot = 0.0f;
    registry.AddComponent<RangedAttack>(enemy, ranged);

    EnemyRangedAttackSystem system;
    system.SetPlayer(player);
    system.Update(registry, 0.1f);

    int shots = 0;
    registry.ForEach<Projectile>([&](EntityId, Projectile&) { shots++; });
    EXPECT_EQ(0, shots);
}