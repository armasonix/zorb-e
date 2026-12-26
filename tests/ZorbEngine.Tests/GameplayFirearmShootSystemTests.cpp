#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/FirearmShootSystem.h"
#include "Input/EdgeInputSource.h"
#include "Input/Input.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"
#include <cmath>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;
using namespace Zorb::World;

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

    class InputConsumeSystem final : public Zorb::ECS::ISystem
    {
    public:
        void SetInputSource(IInputSource* source) noexcept
        {
            m_input = source;
        }

        void Update(Registry& /*registry*/, float /*deltaTime*/) override
        {
            if (m_input)
            {
                (void)m_input->GetState();
            }
        }

    private:
        IInputSource* m_input = nullptr;
    };
}

TEST(FirearmShootSystemTests, VisibleTargetInRangeConsumesAmmoAndCreatesDamageRequest)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 2 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 5.0f, 4.0f, false, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Single });

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 7.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FovGrid fov(10, 10);
    fov.SetState(7, 5, VisibilityState::Visible);

    FakeInputSource input;
    input.state.attackPressed = true;

    SystemScheduler scheduler;
    auto& shootSystem = scheduler.AddSystem<FirearmShootSystem>();
    shootSystem.SetInputSource(&input);
    shootSystem.SetFovGrid(&fov);
    shootSystem.RegisterShooter(player);

    scheduler.UpdateAll(registry, 0.016f);

    auto* ammo = registry.GetComponent<AmmoContainer>(player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(1, ammo->count);

    int shotCount = 0;
    registry.ForEach<Projectile>(
        [&](EntityId, Projectile& shot)
        {
            shotCount++;
            EXPECT_EQ(3, shot.damage);
            EXPECT_EQ(player, shot.owner);
            EXPECT_GT(shot.vx, 0.0f);
        });
    EXPECT_EQ(1, shotCount);
}

TEST(FirearmShootSystemTests, SingleFireUsesHeldEdgeEvenWhenAnotherSystemReadsInput)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 1 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 5.0f, 4.0f, false, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Single });

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 7.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FovGrid fov(10, 10);
    fov.SetState(7, 5, VisibilityState::Visible);

    FakeInputSource input;
    input.state.attackHeld = true;

    EdgeInputSource edge(&input);

    SystemScheduler scheduler;
    auto& consumeSystem = scheduler.AddSystem<InputConsumeSystem>();
    consumeSystem.SetInputSource(&edge);

    auto& shootSystem = scheduler.AddSystem<FirearmShootSystem>();
    shootSystem.SetInputSource(&edge);
    shootSystem.SetFovGrid(&fov);
    shootSystem.RegisterShooter(player);

    scheduler.UpdateAll(registry, 0.016f);

    auto* ammo = registry.GetComponent<AmmoContainer>(player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(0, ammo->count);

    int shotCount = 0;
    registry.ForEach<Projectile>(
        [&](EntityId, Projectile&)
        {
            shotCount++;
        });
    EXPECT_EQ(1, shotCount);
}

TEST(FirearmShootSystemTests, DoesNotShootWhenTargetNotVisible)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 1 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 5.0f, 4.0f, false, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Single });

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 7.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FovGrid fov(10, 10);
    fov.SetState(7, 5, VisibilityState::Explored);

    FakeInputSource input;
    input.state.attackPressed = true;

    SystemScheduler scheduler;
    auto& shootSystem = scheduler.AddSystem<FirearmShootSystem>();
    shootSystem.SetInputSource(&input);
    shootSystem.SetFovGrid(&fov);
    shootSystem.RegisterShooter(player);

    scheduler.UpdateAll(registry, 0.016f);

    auto* ammo = registry.GetComponent<AmmoContainer>(player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(1, ammo->count);

    int requestCount = 0;
    registry.ForEach<DamageRequest>(
        [&](EntityId, DamageRequest&)
        {
            requestCount++;
        });
    EXPECT_EQ(0, requestCount);
}

TEST(FirearmShootSystemTests, DoesNotShootWhenAmmoEmpty)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 0 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 5.0f, 4.0f, false, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Single });

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 7.0f, 5.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FovGrid fov(10, 10);
    fov.SetState(7, 5, VisibilityState::Visible);

    FakeInputSource input;
    input.state.attackPressed = true;

    SystemScheduler scheduler;
    auto& shootSystem = scheduler.AddSystem<FirearmShootSystem>();
    shootSystem.SetInputSource(&input);
    shootSystem.SetFovGrid(&fov);
    shootSystem.RegisterShooter(player);

    scheduler.UpdateAll(registry, 0.016f);

    auto* ammo = registry.GetComponent<AmmoContainer>(player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(0, ammo->count);

    int requestCount = 0;
    registry.ForEach<DamageRequest>(
        [&](EntityId, DamageRequest&)
        {
            requestCount++;
        });
    EXPECT_EQ(0, requestCount);
}

TEST(FirearmShootSystemTests, PicksLowerEntityIdWhenTargetsAreEquidistant)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 1 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 5.0f, 4.0f, false, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Single });

    EntityId enemyA = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemyA, EnemyTag{});
    registry.AddComponent<Position>(enemyA, Position{ 7.0f, 5.0f });
    registry.AddComponent<Health>(enemyA, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemyA, Faction{ FactionType::Enemy });

    EntityId enemyB = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemyB, EnemyTag{});
    registry.AddComponent<Position>(enemyB, Position{ 5.0f, 7.0f });
    registry.AddComponent<Health>(enemyB, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemyB, Faction{ FactionType::Enemy });

    FovGrid fov(10, 10);
    fov.SetState(7, 5, VisibilityState::Visible);
    fov.SetState(5, 7, VisibilityState::Visible);

    FakeInputSource input;
    input.state.attackPressed = true;

    SystemScheduler scheduler;
    auto& shootSystem = scheduler.AddSystem<FirearmShootSystem>();
    shootSystem.SetInputSource(&input);
    shootSystem.SetFovGrid(&fov);
    shootSystem.RegisterShooter(player);

    scheduler.UpdateAll(registry, 0.016f);

    int shotCount = 0;
    float vx = 0.0f;
    float vy = 0.0f;
    registry.ForEach<Projectile>(
        [&](EntityId, Projectile& shot)
        {
            shotCount++;
            vx = shot.vx;
            vy = shot.vy;
        });

    ASSERT_EQ(1, shotCount);
    EXPECT_GT(std::fabs(vx), std::fabs(vy));
}

TEST(FirearmShootSystemTests, AutoModeDoesNotExceedRateOfFire)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 10 });
    registry.AddComponent<FirearmStats>(player, FirearmStats{ 8.0f, 2.0f, true, 0.0f, 0.0f });
    registry.AddComponent<FireControlState>(player, FireControlState{ 0.0f, FireMode::Auto });

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<Position>(enemy, Position{ 3.0f, 1.0f });
    registry.AddComponent<Health>(enemy, Health{ 10, 10 });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    FovGrid fov(8, 8);
    fov.SetState(3, 1, VisibilityState::Visible);

    FakeInputSource input;
    input.state.attackHeld = true;

    FirearmShootSystem shoot;
    shoot.SetInputSource(&input);
    shoot.SetFovGrid(&fov);
    shoot.RegisterShooter(player);

    shoot.Update(registry, 0.1f);
    int first = 0;
    registry.ForEach<Projectile>([&](EntityId, Projectile&) { first++; });
    EXPECT_EQ(1, first);

    shoot.Update(registry, 0.1f);
    int second = 0;
    registry.ForEach<Projectile>([&](EntityId, Projectile&) { second++; });
    EXPECT_EQ(1, second);
}