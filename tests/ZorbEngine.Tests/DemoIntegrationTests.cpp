#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerControlSystem.h"
#include "Gameplay/ChasePlayerSystem.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/EnemyAttackSystem.h"
#include "Gameplay/DamageSystem.h"
#include "Gameplay/DeathSystem.h"
#include "Gameplay/PlayerHudSystem.h"
#include "Gameplay/GameFlowSystem.h"
#include "Gameplay/EnemyPrefab.h"
#include "World/TileMap.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;
using namespace Zorb::Input;

TEST(DemoIntegrationTests, FullSystemPipelineInitializesAndUpdatesWithoutCrash)
{
    Registry registry;
    SystemScheduler scheduler;

    // basic input mock
    class FakeInput : public IInputSource
    {
    public:
        InputState GetState() const override { return InputState{}; }
    } input;

    // simple map and entities
    TileMap map = TileMap::CreateRoom(10, 10);

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<Velocity>(player, Velocity{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    EntityId enemy = CreateEnemy(registry, 2.0f, 2.0f, 5);

    // systems pipeline
    auto& playerControl = scheduler.AddSystem<PlayerControlSystem>(5.0f);
    playerControl.SetInputSource(&input);
    playerControl.RegisterPlayer(player);

    auto& chase = scheduler.AddSystem<ChasePlayerSystem>(3.0f);
    chase.RegisterPlayer(player);
    chase.RegisterEnemy(enemy);

    auto& playerAttack = scheduler.AddSystem<PlayerAttackSystem>(2, 1.1f);
    playerAttack.SetInputSource(&input);
    playerAttack.RegisterPlayer(player);
    playerAttack.RegisterTarget(enemy);

    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(1, 1.1f);
    enemyAttack.RegisterPlayer(player);
    enemyAttack.RegisterEnemy(enemy);

    auto& damageSystem = scheduler.AddSystem<DamageSystem>();
    damageSystem.RegisterEntity(player);
    damageSystem.RegisterEntity(enemy);

    auto& deathSystem = scheduler.AddSystem<DeathSystem>();
    deathSystem.RegisterEntity(player);
    deathSystem.RegisterEntity(enemy);

    GameFlowState flow;
    auto& flowSystem = scheduler.AddSystem<GameFlowSystem>(flow);
    flowSystem.SetInputSource(&input);
    flowSystem.RegisterPlayer(player);

    // act
    EXPECT_NO_THROW(scheduler.UpdateAll(registry, 0.016f));
}