#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/DamageSystem.h"
#include "World/TileMap.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;
using namespace Zorb::World;

namespace
{
    class MutableFakeInputSource : public IInputSource
    {
    public:
        InputState state{};
        InputState GetState() const override { return state; }
    };

    struct TestWorld
    {
        TileMap map;
        Registry registry;
        EntityId player{};
        EntityId enemy{};
        EntityId neutral{};

        TestWorld()
            : map(TileMap::CreateRoom(10, 10))
        {
            // player at (5,5)
            player = registry.CreateEntity();
            registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
            registry.AddComponent<PlayerTag>(player, PlayerTag{});
            registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
            registry.AddComponent<PlayerAim>(player, PlayerAim{ CardinalDirection::Right });
            // cooldown component
            registry.AddComponent<AttackCooldown>(player, AttackCooldown{});

            // enemy at 6,5 right neighbor, walkable tile
            enemy = registry.CreateEntity();
            registry.AddComponent<Position>(enemy, Position{ 6.0f, 5.0f });
            registry.AddComponent<Health>(enemy, Health{ 10, 10 });
            registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

            // neutral at 4,5 left neighbor, walkable tile
            neutral = registry.CreateEntity();
            registry.AddComponent<Position>(neutral, Position{ 4.0f, 5.0f });
            registry.AddComponent<Health>(neutral, Health{ 10, 10 });
            registry.AddComponent<Faction>(neutral, Faction{ FactionType::Neutral });
        }
    };
}

TEST(PlayerAttackAutotargetCooldownTests, CooldownCapsHitFrequencyAndConsumesPress)
{
    TestWorld world;
    MutableFakeInputSource input;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3 /*damagePerHit*/, 1.1f /*meleeRange*/);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    attackSystem.SetInputSource(&input);
    attackSystem.SetTileMap(&world.map);
    attackSystem.RegisterPlayer(world.player);
    attackSystem.RegisterTarget(world.enemy);
    damageSystem.RegisterEntity(world.enemy);

    auto* health = world.registry.GetComponent<Health>(world.enemy);
    ASSERT_NE(nullptr, health);

    // first frame press attack -> one hit, cooldown starts
    input.state.attackHeld = true;
    scheduler.UpdateAll(world.registry, 0.016f); // frame 1
    EXPECT_EQ(7, health->current); // 10 - 3

    // next frames within cooldown: even on new presses, no new damage
    input.state.attackHeld = false;
    scheduler.UpdateAll(world.registry, 0.10f); // cooldown ticking
    input.state.attackHeld = true;
    scheduler.UpdateAll(world.registry, 0.10f); // still within 0.30s total
    EXPECT_EQ(7, health->current);

    // after enough time passes, next press should deal damage again
    input.state.attackHeld = false;
    scheduler.UpdateAll(world.registry, 0.20f); // total ~0.36s
    input.state.attackHeld = true;
    scheduler.UpdateAll(world.registry, 0.016f);
    EXPECT_EQ(4, health->current); // another 3 damage
}

TEST(PlayerAttackAutotargetCooldownTests, AutotargetUsesFacingAndHitsOnlyOneTarget)
{
    TestWorld world;
    MutableFakeInputSource input;

    // Put an additional enemy in range but not in facing direction (up)
    EntityId enemyUp = world.registry.CreateEntity();
    world.registry.AddComponent<Position>(enemyUp, Position{ 5.0f, 4.0f });
    world.registry.AddComponent<Health>(enemyUp, Health{ 10, 10 });
    world.registry.AddComponent<Faction>(enemyUp, Faction{ FactionType::Enemy });

    // player facing right
    auto* aim = world.registry.GetComponent<PlayerAim>(world.player);
    ASSERT_NE(nullptr, aim);
    aim->dir = CardinalDirection::Right;

    PlayerAttackSystem sys(/*damagePerHit*/ 3, /*meleeRange*/ 1.1f);
    sys.SetInputSource(&input);
    sys.SetTileMap(&world.map);
    sys.RegisterPlayer(world.player);
    sys.RegisterTarget(world.enemy);
    sys.RegisterTarget(enemyUp);

    input.state.attackHeld = true;
    sys.Update(world.registry, 0.016f);

    // only right enemy should be hit, not the one above
    EXPECT_TRUE(world.registry.HasComponent<Damage>(world.enemy));
    EXPECT_FALSE(world.registry.HasComponent<Damage>(enemyUp));
}

TEST(PlayerAttackAutotargetCooldownTests, NeutralWarningFirstPressNoDamageSecondPressWithinWindowDealsDamage)
{
    TestWorld world;
    MutableFakeInputSource input;

    SystemScheduler scheduler;
    auto& attackSystem = scheduler.AddSystem<PlayerAttackSystem>(3 /*damagePerHit*/, 1.1f /*meleeRange*/);
    auto& damageSystem = scheduler.AddSystem<DamageSystem>();

    attackSystem.SetInputSource(&input);
    attackSystem.SetTileMap(&world.map);
    attackSystem.RegisterPlayer(world.player);
    attackSystem.RegisterTarget(world.neutral);
    damageSystem.RegisterEntity(world.neutral);

    auto* healthNeutral = world.registry.GetComponent<Health>(world.neutral);
    ASSERT_NE(nullptr, healthNeutral);
    const int initialHp = healthNeutral->current;

    // Player facing left towards neutral
    auto* aim = world.registry.GetComponent<PlayerAim>(world.player);
    ASSERT_NE(nullptr, aim);
    aim->dir = CardinalDirection::Left;

    // first press: warning only, no damage
    input.state.attackHeld = true;
    scheduler.UpdateAll(world.registry, 0.016f);
    EXPECT_EQ(initialHp, healthNeutral->current);

    // short delay within warning window
    input.state.attackHeld = false;
    scheduler.UpdateAll(world.registry, 0.5f);

    // second press within 1.0s window: damage should be applied
    input.state.attackHeld = true;
    scheduler.UpdateAll(world.registry, 0.016f);
    EXPECT_EQ(initialHp - 3, healthNeutral->current);
}