#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/CombatRng.h"
#include "Gameplay/Components.h"
#include "Gameplay/FirearmShootSystem.h"
#include "Gameplay/ProjectileSystem.h"
#include "Gameplay/DamageSystem.h"
#include "Input/Input.h"
#include "World/FovGrid.h"
#include "World/TileMap.h"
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
        CombatRng rng{ 0u };
    };

    FirearmTestRig BuildRig(float spreadHip, float spreadAim, int ammoCount, std::uint32_t seed)
    {
        FirearmTestRig rig;

        rig.player = rig.registry.CreateEntity();
        rig.registry.AddComponent<Position>(rig.player, Position{ 5.0f, 5.0f });
        rig.registry.AddComponent<Faction>(rig.player, Faction{ FactionType::Player });
        rig.registry.AddComponent<AmmoContainer>(rig.player, AmmoContainer{ AmmoKind::NineMm_Ball, ammoCount });
        rig.registry.AddComponent<FirearmStats>(
            rig.player, FirearmStats{ 5.0f, 1000.0f, false, spreadHip, spreadAim });
        rig.registry.AddComponent<FireControlState>(rig.player, FireControlState{ 0.0f, FireMode::Single });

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
        rig.system->SetRng(&rig.rng);
        rig.rng.SetSeed(seed);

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

    int DamageDealt(FirearmTestRig& rig);
}

TEST(GameplayAimAccuracyHookTests, AimIncreasesHitCountWithControlledRng)
{
    constexpr int kShots = 20;
    constexpr std::uint32_t kSeed = 123u;

    auto hipRig = BuildRig(0.8f, 0.2f, kShots, kSeed);
    hipRig.input.state.aimHeld = false;
    const int hipHits = DamageDealt(hipRig);

    auto aimRig = BuildRig(0.8f, 0.2f, kShots, kSeed);
    aimRig.input.state.aimHeld = true;
    const int aimHits = DamageDealt(aimRig);

    EXPECT_GT(aimHits, hipHits);
}

namespace
{
    int DamageDealt(FirearmTestRig& rig)
    {
        auto* health = rig.registry.GetComponent<Health>(rig.enemy);
        if (!health)
            return 0;
        health->current = 1000;
        health->max = 1000;

        Zorb::World::TileMap map = Zorb::World::TileMap::CreateRoom(20, 20);
        rig.scheduler.AddSystem<ProjectileSystem>(map);
        rig.scheduler.AddSystem<DamageSystem>();

        for (int i = 0; i < 20; ++i)
        {
            rig.input.state.attackPressed = true;
            rig.scheduler.UpdateAll(rig.registry, 0.05f);
            rig.input.state.attackPressed = false;
            for (int step = 0; step < 40; ++step)
                rig.scheduler.UpdateAll(rig.registry, 0.05f);
        }

        health = rig.registry.GetComponent<Health>(rig.enemy);
        if (!health)
            return 0;
        return 1000 - health->current;
    }
}

TEST(GameplayAimAccuracyHookTests, MissesStillConsumeAmmo)
{
    constexpr int kShots = 10;
    constexpr std::uint32_t kSeed = 42u;

    auto rig = BuildRig(0.9f, 0.2f, kShots, kSeed);
    rig.input.state.aimHeld = false;

    for (int i = 0; i < kShots; ++i)
    {
        rig.input.state.attackPressed = true;
        rig.scheduler.UpdateAll(rig.registry, 1.0f);
        rig.input.state.attackPressed = false;
    }

    auto* ammo = rig.registry.GetComponent<AmmoContainer>(rig.player);
    ASSERT_NE(nullptr, ammo);
    EXPECT_EQ(0, ammo->count);
}