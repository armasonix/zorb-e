#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/WorldSnapshot.h"
#include "Gameplay/Components.h"
#include "ECS/Registry.h"
#include "core/WorldTime.h"

using namespace Zorb::Gameplay;
using namespace Zorb::ECS;
using Zorb::Core::WorldTime;

namespace
{
    constexpr float kEpsilon = 0.0001f;

    bool FloatEq(float a, float b, float eps = kEpsilon)
    {
        return std::fabs(a - b) <= eps;
    }
}

TEST(WorldSnapshotTests, SaveAndLoadPlayerWorldStateRoundTrip)
{
    Registry registry;

    // original world setup

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player);

    auto& pos = registry.AddComponent<Position>(player);
    pos.x = 2.5f;
    pos.y = 3.5f;

    auto& hp = registry.AddComponent<Health>(player, 75, 100);
    ASSERT_EQ(75, hp.current);
    ASSERT_EQ(100, hp.max);

    auto& surv = registry.AddComponent<SurvivalStats>(player);
    surv.hunger = 25.0f;
    surv.thirst = 10.0f;
    surv.stamina = 80.0f;
    surv.fatigue = 5.0f;
    surv.temperature = 37.0f;

    auto& status = registry.AddComponent<StatusEffects>(player);
    StatusEffect eff;
    eff.kind = StatusEffectKind::Bleeding;
    eff.timeLeftSeconds = 30.0f;
    eff.intensity = 1.5f;
    status.active.push_back(eff);

    auto& diseases = registry.AddComponent<Diseases>(player);
    Disease dis;
    dis.kind = DiseaseKind::Infection;
    dis.timeSinceInfectionSeconds = 60.0f;
    dis.severity = 0.4f;
    diseases.active.push_back(dis);

    auto& inv = registry.AddComponent<Inventory>(player);
    inv.items.push_back(ItemKind::HealthPotion);
    inv.items.push_back(ItemKind::Sword);
    inv.items.push_back(ItemKind::FoodRation);

    auto& weap = registry.AddComponent<EquippedWeapon>(player);
    weap.kind = ItemKind::Sword;
    weap.bonusDamage = 2;
    weap.damageMultiplier = 1.5f;

    WorldTime worldTime;
    worldTime.SetMaxDeltaSeconds(0.5f);
    worldTime.SetTimeScale(1.0f);
    worldTime.Tick(1.0f); // accumulate some totalSeconds

    const float originalSeconds = worldTime.GetTotalSeconds();
    ASSERT_GT(originalSeconds, 0.0f);

    // save to buffer

    std::vector<std::uint8_t> buffer;
    bool saved = SaveWorldToBuffer(registry, player, worldTime, buffer);
    ASSERT_TRUE(saved);
    ASSERT_FALSE(buffer.empty());

    // new world, load from buffer

    Registry registry2;
    EntityId player2 = registry2.CreateEntity();
    registry2.AddComponent<PlayerTag>(player2);

    // attach components with different initial values to ensure they get overwritten
    auto& pos2 = registry2.AddComponent<Position>(player2);
    pos2.x = 0.0f;
    pos2.y = 0.0f;

    auto& hp2 = registry2.AddComponent<Health>(player2, 10, 50);
    auto& surv2 = registry2.AddComponent<SurvivalStats>(player2);
    surv2.hunger = 0.0f;
    surv2.thirst = 0.0f;
    surv2.stamina = 0.0f;
    surv2.fatigue = 0.0f;
    surv2.temperature = 0.0f;

    auto& status2 = registry2.AddComponent<StatusEffects>(player2);
    auto& diseases2 = registry2.AddComponent<Diseases>(player2);
    auto& inv2 = registry2.AddComponent<Inventory>(player2);
    inv2.items.push_back(ItemKind::WaterBottle);

    auto& weap2 = registry2.AddComponent<EquippedWeapon>(player2);
    weap2.kind = ItemKind::HealthPotion;
    weap2.bonusDamage = 0;
    weap2.damageMultiplier = 1.0f;

    WorldTime worldTime2;
    worldTime2.SetMaxDeltaSeconds(1.0f);
    worldTime2.SetTimeScale(0.5f);

    bool loaded = LoadWorldFromBuffer(registry2, player2, worldTime2, buffer);
    ASSERT_TRUE(loaded);

    // verify player state

    const auto* loadedPos = registry2.GetComponent<Position>(player2);
    ASSERT_NE(nullptr, loadedPos);
    EXPECT_TRUE(FloatEq(loadedPos->x, 2.5f));
    EXPECT_TRUE(FloatEq(loadedPos->y, 3.5f));

    const auto* loadedHp = registry2.GetComponent<Health>(player2);
    ASSERT_NE(nullptr, loadedHp);
    EXPECT_EQ(75, loadedHp->current);
    EXPECT_EQ(100, loadedHp->max);

    const auto* loadedSurv = registry2.GetComponent<SurvivalStats>(player2);
    ASSERT_NE(nullptr, loadedSurv);
    EXPECT_TRUE(FloatEq(loadedSurv->hunger, 25.0f));
    EXPECT_TRUE(FloatEq(loadedSurv->thirst, 10.0f));
    EXPECT_TRUE(FloatEq(loadedSurv->stamina, 80.0f));
    EXPECT_TRUE(FloatEq(loadedSurv->fatigue, 5.0f));
    EXPECT_TRUE(FloatEq(loadedSurv->temperature, 37.0f));

    const auto* loadedStatus = registry2.GetComponent<StatusEffects>(player2);
    ASSERT_NE(nullptr, loadedStatus);
    ASSERT_EQ(1u, loadedStatus->active.size());
    EXPECT_EQ(StatusEffectKind::Bleeding, loadedStatus->active[0].kind);
    EXPECT_TRUE(FloatEq(loadedStatus->active[0].timeLeftSeconds, 30.0f));
    EXPECT_TRUE(FloatEq(loadedStatus->active[0].intensity, 1.5f));

    const auto* loadedDiseases = registry2.GetComponent<Diseases>(player2);
    ASSERT_NE(nullptr, loadedDiseases);
    ASSERT_EQ(1u, loadedDiseases->active.size());
    EXPECT_EQ(DiseaseKind::Infection, loadedDiseases->active[0].kind);
    EXPECT_TRUE(FloatEq(loadedDiseases->active[0].timeSinceInfectionSeconds, 60.0f));
    EXPECT_TRUE(FloatEq(loadedDiseases->active[0].severity, 0.4f));

    const auto* loadedInv = registry2.GetComponent<Inventory>(player2);
    ASSERT_NE(nullptr, loadedInv);
    ASSERT_EQ(3u, loadedInv->items.size());
    EXPECT_EQ(ItemKind::HealthPotion, loadedInv->items[0]);
    EXPECT_EQ(ItemKind::Sword, loadedInv->items[1]);
    EXPECT_EQ(ItemKind::FoodRation, loadedInv->items[2]);

    const auto* loadedWeap = registry2.GetComponent<EquippedWeapon>(player2);
    ASSERT_NE(nullptr, loadedWeap);
    EXPECT_EQ(ItemKind::Sword, loadedWeap->kind);
    EXPECT_EQ(2, loadedWeap->bonusDamage);
    EXPECT_TRUE(FloatEq(1.5f, loadedWeap->damageMultiplier));

    // verify world time

    EXPECT_TRUE(FloatEq(worldTime2.GetTotalSeconds(), originalSeconds));
    EXPECT_TRUE(FloatEq(worldTime2.GetTimeScale(), worldTime.GetTimeScale()));
    EXPECT_TRUE(FloatEq(worldTime2.GetMaxDeltaSeconds(), worldTime.GetMaxDeltaSeconds()));
}

TEST(WorldSnapshotTests, EnemyAiStateRoundTripsThroughWorldSnapshot)
{
    Registry registry;

    // player required for snapshot API
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player);
    auto& playerPos = registry.AddComponent<Position>(player);
    playerPos.x = 1.0f;
    playerPos.y = 1.0f;
    registry.AddComponent<Health>(player, Health{ 50, 100 });

    // enemy with AI components
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    auto& enemyPos = registry.AddComponent<Position>(enemy, Position{ 5.0f, 6.0f });
    auto& enemyState = registry.AddComponent<AiState>(enemy, AiState{});
    auto& enemyPerception = registry.AddComponent<AiPerception>(enemy, AiPerception{});
    auto& enemyRoute = registry.AddComponent<PatrolRoute>(enemy, PatrolRoute{});

    // patrol with two waypoints, current index = 1
    enemyRoute.waypoints.push_back(PatrolWaypoint{ 4, 4 });
    enemyRoute.waypoints.push_back(PatrolWaypoint{ 8, 8 });
    enemyRoute.currentIndex = 1;
    enemyRoute.loop = true;

    enemyState.state = AiStateKind::Chase;
    enemyState.timeInState = 1.5f;
    enemyState.lastKnownPlayerX = 10.0f;
    enemyState.lastKnownPlayerY = 11.0f;

    enemyPerception.visionRadius = 7.5f;
    enemyPerception.hearingRadius = 3.5f;
    enemyPerception.seesPlayer = true;
    enemyPerception.heardNoiseRecently = true;
    enemyPerception.timeSinceLastSighting = 0.25f;

    WorldTime worldTime;
    worldTime.SetMaxDeltaSeconds(0.25f);
    worldTime.SetTimeScale(1.0f);
    worldTime.Tick(0.5f);

    std::vector<std::uint8_t> buffer;
    ASSERT_TRUE(SaveWorldToBuffer(registry, player, worldTime, buffer));
    ASSERT_FALSE(buffer.empty());

    // new registry rebuild minimal equivalent world & enemy layout

    Registry registry2;

    EntityId player2 = registry2.CreateEntity();
    registry2.AddComponent<PlayerTag>(player2);
    auto& playerPos2 = registry2.AddComponent<Position>(player2);
    playerPos2.x = 0.0f;
    playerPos2.y = 0.0f;
    registry2.AddComponent<Health>(player2, Health{ 10, 100 });

    EntityId enemy2 = registry2.CreateEntity();
    registry2.AddComponent<EnemyTag>(enemy2, EnemyTag{});
    auto& enemyPos2 = registry2.AddComponent<Position>(enemy2, Position{ 5.0f, 6.0f });
    auto& enemyState2 = registry2.AddComponent<AiState>(enemy2, AiState{});
    auto& enemyPerception2 = registry2.AddComponent<AiPerception>(enemy2, AiPerception{});
    auto& enemyRoute2 = registry2.AddComponent<PatrolRoute>(enemy2, PatrolRoute{});

    enemyRoute2.waypoints.push_back(PatrolWaypoint{ 4, 4 });
    enemyRoute2.waypoints.push_back(PatrolWaypoint{ 8, 8 });
    enemyRoute2.currentIndex = 0;
    enemyRoute2.loop = true;

    WorldTime worldTime2;
    worldTime2.SetMaxDeltaSeconds(1.0f);
    worldTime2.SetTimeScale(0.5f);

    ASSERT_TRUE(LoadWorldFromBuffer(registry2, player2, worldTime2, buffer));

    // verify enemy AI state was restored

    const auto* loadedEnemyState = registry2.GetComponent<AiState>(enemy2);
    ASSERT_NE(nullptr, loadedEnemyState);
    EXPECT_EQ(AiStateKind::Chase, loadedEnemyState->state);
    EXPECT_TRUE(FloatEq(loadedEnemyState->timeInState, 1.5f));
    EXPECT_TRUE(FloatEq(loadedEnemyState->lastKnownPlayerX, 10.0f));
    EXPECT_TRUE(FloatEq(loadedEnemyState->lastKnownPlayerY, 11.0f));

    const auto* loadedEnemyPer = registry2.GetComponent<AiPerception>(enemy2);
    ASSERT_NE(nullptr, loadedEnemyPer);
    EXPECT_TRUE(FloatEq(loadedEnemyPer->visionRadius, 7.5f));
    EXPECT_TRUE(FloatEq(loadedEnemyPer->hearingRadius, 3.5f));
    EXPECT_TRUE(loadedEnemyPer->seesPlayer);
    EXPECT_TRUE(loadedEnemyPer->heardNoiseRecently);
    EXPECT_TRUE(FloatEq(loadedEnemyPer->timeSinceLastSighting, 0.25f));

    const auto* loadedRoute = registry2.GetComponent<PatrolRoute>(enemy2);
    ASSERT_NE(nullptr, loadedRoute);
    // patrol should not fly off save and restore currentIndex
    EXPECT_EQ(1, loadedRoute->currentIndex);
    ASSERT_EQ(2u, loadedRoute->waypoints.size());
    EXPECT_EQ(4, loadedRoute->waypoints[0].x);
    EXPECT_EQ(4, loadedRoute->waypoints[0].y);
    EXPECT_EQ(8, loadedRoute->waypoints[1].x);
    EXPECT_EQ(8, loadedRoute->waypoints[1].y);
}

TEST(WorldSnapshotTests, AmbushTriggerFiredFlagRoundTripsThroughWorldSnapshot)
{
    Registry registry;

    // player stub
    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player);
    auto& playerPos = registry.AddComponent<Position>(player);
    playerPos.x = 0.0f;
    playerPos.y = 0.0f;
    registry.AddComponent<Health>(player, Health{ 20, 20 });

    // ambush trigger that has already fired
    EntityId triggerEntity = registry.CreateEntity();
    auto& trigger = registry.AddComponent<AmbushTrigger>(triggerEntity, AmbushTrigger{});
    trigger.x = 3;
    trigger.y = 4;
    trigger.width = 5;
    trigger.height = 6;
    trigger.fired = true;

    WorldTime worldTime;
    worldTime.Tick(1.0f);

    std::vector<std::uint8_t> buffer;
    ASSERT_TRUE(SaveWorldToBuffer(registry, player, worldTime, buffer));
    ASSERT_FALSE(buffer.empty());

    // new registry same trigger volume, fired = false

    Registry registry2;

    EntityId player2 = registry2.CreateEntity();
    registry2.AddComponent<PlayerTag>(player2);
    auto& playerPos2 = registry2.AddComponent<Position>(player2);
    playerPos2.x = 0.0f;
    playerPos2.y = 0.0f;
    registry2.AddComponent<Health>(player2, Health{ 20, 20 });

    EntityId triggerEntity2 = registry2.CreateEntity();
    auto& trigger2 = registry2.AddComponent<AmbushTrigger>(triggerEntity2, AmbushTrigger{});
    trigger2.x = 3;
    trigger2.y = 4;
    trigger2.width = 5;
    trigger2.height = 6;
    trigger2.fired = false;

    WorldTime worldTime2;
    ASSERT_TRUE(LoadWorldFromBuffer(registry2, player2, worldTime2, buffer));

    // after loading, the ambush should be considered already activated
    const auto* loadedTrigger = registry2.GetComponent<AmbushTrigger>(triggerEntity2);
    ASSERT_NE(nullptr, loadedTrigger);
    EXPECT_TRUE(loadedTrigger->fired);
}