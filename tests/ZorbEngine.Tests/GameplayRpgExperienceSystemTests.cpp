#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/RpgExperienceSystem.h"
#include "core/RunMetadata.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using Zorb::Core::RunMetadata;

TEST(RpgExperienceSystemTests, GrantsXpWhenEnemyIsDead)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});
    registry.AddComponent<RpgProgression>(player, RpgProgression{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy, DeadTag{});

    RunMetadata meta(1, 123u);
    meta.currentDepth = 1;

    RpgExperienceSystem system;
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetRunMetadata(&meta);

    system.Update(registry, 0.016f);

    auto* prog = registry.GetComponent<RpgProgression>(player);
    ASSERT_NE(nullptr, prog);

    // depth 1: base XP 15, INT=5 => multiplier 1.0 => 15 XP
    EXPECT_EQ(1, prog->level);
    EXPECT_EQ(15, prog->currentXp);
    EXPECT_EQ(RpgProgression::ComputeXpToNext(1), prog->xpToNext);
}

TEST(RpgExperienceSystemTests, IntellectIncreasesXpGain)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    RpgAttributes attrs{};
    attrs.intellect = 10; // +5% XP
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, attrs);
    registry.AddComponent<RpgProgression>(player, RpgProgression{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy, DeadTag{});

    RunMetadata meta(1, 123u);
    meta.currentDepth = 1;

    RpgExperienceSystem system;
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetRunMetadata(&meta);

    system.Update(registry, 0.016f);

    auto* prog = registry.GetComponent<RpgProgression>(player);
    ASSERT_NE(nullptr, prog);

    // depth 1: 15 * 1.05 = 15.75 -> round = 16
    EXPECT_EQ(16, prog->currentXp);
}

TEST(RpgExperienceSystemTests, LevelsUpAndAwardsPointsWhenXpThresholdReached)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);
    prog.attributePoints = 0;
    prog.perkPoints = 0;
    registry.AddComponent<RpgProgression>(player, prog);

    RunMetadata meta(1, 123u);
    meta.currentDepth = 1; // 15 XP per enemy

    RpgExperienceSystem system;
    system.RegisterPlayer(player);
    system.SetRunMetadata(&meta);

    // three dead enemies at depth 1 -> 3 * 15 = 45 XP
    EntityId enemy1 = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy1, EnemyTag{});
    registry.AddComponent<Faction>(enemy1, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy1, DeadTag{});
    system.RegisterEnemy(enemy1);

    EntityId enemy2 = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy2, EnemyTag{});
    registry.AddComponent<Faction>(enemy2, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy2, DeadTag{});
    system.RegisterEnemy(enemy2);

    EntityId enemy3 = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy3, EnemyTag{});
    registry.AddComponent<Faction>(enemy3, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy3, DeadTag{});
    system.RegisterEnemy(enemy3);

    system.Update(registry, 0.016f);

    auto* p = registry.GetComponent<RpgProgression>(player);
    ASSERT_NE(nullptr, p);

    // L1 -> L2: need 40 XP. We got 45 => level 2, 5 XP overflow.
    EXPECT_EQ(2, p->level);
    EXPECT_EQ(5, p->currentXp);
    EXPECT_EQ(RpgProgression::ComputeXpToNext(2), p->xpToNext);
    EXPECT_EQ(2, p->attributePoints); // +2 per level
    EXPECT_EQ(1, p->perkPoints);      // +1 per level
}

TEST(RpgExperienceSystemTests, GrantsXpOnlyOncePerEnemy)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});
    registry.AddComponent<RpgProgression>(player, RpgProgression{});

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });
    registry.AddComponent<DeadTag>(enemy, DeadTag{});

    RunMetadata meta(1, 123u);
    meta.currentDepth = 1;

    RpgExperienceSystem system;
    system.RegisterPlayer(player);
    system.RegisterEnemy(enemy);
    system.SetRunMetadata(&meta);

    system.Update(registry, 0.016f);
    system.Update(registry, 0.016f); // must not double-count XP

    auto* prog = registry.GetComponent<RpgProgression>(player);
    ASSERT_NE(nullptr, prog);

    EXPECT_EQ(15, prog->currentXp); // still only one enemy worth of XP
}