#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/FirearmShootSystem.h"
#include "Input/Input.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"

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

    struct FirearmTestRig
    {
        Registry registry;
        EntityId player{};
        EntityId enemy{};
        FovGrid fov{ 10, 10 };
        FakeInputSource input;
        SystemScheduler scheduler;
        FirearmShootSystem* system = nullptr;
    };

    FirearmTestRig BuildRig(float rateOfFire, bool supportsAuto, FireMode mode, int ammoCount)
    {
        FirearmTestRig rig;

        rig.player = rig.registry.CreateEntity();
        rig.registry.AddComponent<Position>(rig.player, Position{ 5.0f, 5.0f });
        rig.registry.AddComponent<Faction>(rig.player, Faction{ FactionType::Player });
        rig.registry.AddComponent<AmmoContainer>(rig.player, AmmoContainer{ AmmoKind::NineMm_Ball, ammoCount });
        rig.registry.AddComponent<FirearmStats>(
            rig.player, FirearmStats{ 5.0f, rateOfFire, supportsAuto, 0.0f, 0.0f });
        rig.registry.AddComponent<FireControlState>(rig.player, FireControlState{ 0.0f, mode });

        rig.enemy = rig.registry.CreateEntity();
        rig.registry.AddComponent<EnemyTag>(rig.enemy, EnemyTag{});
        rig.registry.AddComponent<Position>(rig.enemy, Position{ 7.0f, 5.0f });
        rig.registry.AddComponent<Health>(rig.enemy, Health{ 10, 10 });
        rig.registry.AddComponent<Faction>(rig.enemy, Faction{ FactionType::Enemy });

        rig.fov.SetState(7, 5, VisibilityState::Visible);

        rig.system = &rig.scheduler.AddSystem<FirearmShootSystem>();
        rig.system->SetInputSource(&rig.input);
        rig.system->SetFovGrid(&rig.fov);
        rig.system->RegisterShooter(rig.player);

        return rig;
    }

    int CountDamageRequests(Registry& registry)
    {
        int requestCount = 0;
        registry.ForEach<Projectile>(
            [&](EntityId, Projectile&)
            {
                requestCount++;
            });
        return requestCount;
    }
}

TEST(FirearmControlRofTests, SingleFiresOncePerPress)
{
    auto rig = BuildRig(4.0f, false, FireMode::Single, 3);

    rig.input.state.attackPressed = true;
    rig.input.state.attackHeld = true;
    rig.scheduler.UpdateAll(rig.registry, 0.016f);

    EXPECT_EQ(1, CountDamageRequests(rig.registry));

    rig.input.state.attackPressed = false;
    rig.input.state.attackHeld = true;
    rig.scheduler.UpdateAll(rig.registry, 0.25f);

    EXPECT_EQ(1, CountDamageRequests(rig.registry));

    auto* ammo = rig.registry.GetComponent<AmmoContainer>(rig.player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(2, ammo->count);
}

TEST(FirearmControlRofTests, AutoFiresDeterministicShots)
{
    auto runAuto = [](float dt, int steps)
        {
            auto rig = BuildRig(10.0f, true, FireMode::Auto, 100);
            rig.input.state.attackHeld = true;

            for (int i = 0; i < steps; ++i)
                rig.scheduler.UpdateAll(rig.registry, dt);

            return CountDamageRequests(rig.registry);
        };

    EXPECT_EQ(10, runAuto(0.1f, 10));
    EXPECT_EQ(10, runAuto(0.25f, 4));
}

TEST(FirearmControlRofTests, AutoDoesNotFireWhenAttackNotHeld)
{
    auto rig = BuildRig(10.0f, true, FireMode::Auto, 5);

    rig.input.state.attackHeld = false;
    rig.scheduler.UpdateAll(rig.registry, 1.0f);

    EXPECT_EQ(0, CountDamageRequests(rig.registry));

    auto* ammo = rig.registry.GetComponent<AmmoContainer>(rig.player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(5, ammo->count);
}

TEST(FirearmControlRofTests, RateOfFireZeroDoesNotShoot)
{
    auto rig = BuildRig(0.0f, false, FireMode::Single, 3);
    rig.input.state.attackPressed = true;

    rig.scheduler.UpdateAll(rig.registry, 0.016f);

    EXPECT_EQ(0, CountDamageRequests(rig.registry));

    auto* ammo = rig.registry.GetComponent<AmmoContainer>(rig.player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(3, ammo->count);
}