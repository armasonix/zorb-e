#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/SurvivalDecaySystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

// basic sanity test the old 3-parameter constructor still works
TEST(SurvivalDecaySystemTests, AppliesDecayOverTime_LegacyConstructor)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    SurvivalStats initial{};
    initial.hunger = 0.0f;
    initial.thirst = 0.0f;
    initial.stamina = 100.0f;
    initial.fatigue = 0.0f;
    initial.temperature = 0.0f;
    registry.AddComponent<SurvivalStats>(e, initial);

    // hunger +1/sec, thirst +2/sec, stamina -5/sec reverse sign within the system
    SurvivalDecaySystem system(1.0f, 2.0f, 5.0f);
    system.RegisterEntity(e);

    const float dt = 2.0f; // 2 sec
    system.Update(registry, dt);

    auto* stats = registry.GetComponent<SurvivalStats>(e);
    ASSERT_NE(nullptr, stats);

    EXPECT_NEAR(2.0f, stats->hunger, 1e-4f);   // 0 + 1*2
    EXPECT_NEAR(4.0f, stats->thirst, 1e-4f);   // 0 + 2*2
    EXPECT_NEAR(90.0f, stats->stamina, 1e-4f);  // 100 - 5*2
}

// checking that the config with 5 stats works as expected
TEST(SurvivalDecaySystemTests, AppliesDecayOverTime_ConfigFiveStats)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    SurvivalStats initial{};
    initial.hunger = 10.0f;
    initial.thirst = 20.0f;
    initial.stamina = 30.0f;
    initial.fatigue = 40.0f;
    initial.temperature = 50.0f;
    registry.AddComponent<SurvivalStats>(e, initial);

    SurvivalDecayConfig config{};
    config.hungerPerSecond = 1.0f;   // +1/sec
    config.thirstPerSecond = -2.0f;  // -2/sec for example, thirst regen
    config.staminaPerSecond = 0.0f;   // in this test we do not touch stamina
    config.fatiguePerSecond = 4.0f;   // +4/sec
    config.temperaturePerSecond = -5.0f;  // -5/sec

    SurvivalDecaySystem system(config);
    system.RegisterEntity(e);

    const float dt = 1.5f;
    system.Update(registry, dt);

    auto* stats = registry.GetComponent<SurvivalStats>(e);
    ASSERT_NE(nullptr, stats);

    // hunger: 10 + 1 * 1.5
    EXPECT_NEAR(11.5f, stats->hunger, 1e-4f);
    // thirst: 20 - 2 * 1.5
    EXPECT_NEAR(17.0f, stats->thirst, 1e-4f);
    // stamina
    EXPECT_NEAR(30.0f, stats->stamina, 1e-4f);
    // fatigue: 40 + 4 * 1.5
    EXPECT_NEAR(46.0f, stats->fatigue, 1e-4f);
    // temperature: 50 - 5 * 1.5
    EXPECT_NEAR(42.5f, stats->temperature, 1e-4f);
}

TEST(SurvivalDecaySystemTests, ClampsStatsToValidRange_AllFiveStats)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    SurvivalStats initial{};
    initial.hunger = 95.0f;
    initial.thirst = 98.0f;
    initial.stamina = 5.0f;
    initial.fatigue = 99.0f;
    initial.temperature = 1.0f;
    registry.AddComponent<SurvivalStats>(e, initial);

    // make deliberately large changes to go beyond [0,100] across all fields.
    SurvivalDecayConfig config{};
    config.hungerPerSecond = 10.0f;   // 95 + 10*10 = 195 -> 100
    config.thirstPerSecond = 10.0f;   // 98 + 10*10 = 198 -> 100
    config.staminaPerSecond = -10.0f;  // 5  + (-10)*10 = -95 -> 0
    config.fatiguePerSecond = 1.0f;    // 99 + 1*10 = 109 -> 100
    config.temperaturePerSecond = -1.0f;   // 1  + (-1)*10 = -9  -> 0

    SurvivalDecaySystem system(config);
    system.RegisterEntity(e);

    const float dt = 10.0f;
    system.Update(registry, dt);

    auto* stats = registry.GetComponent<SurvivalStats>(e);
    ASSERT_NE(nullptr, stats);

    // rough clamp at [0.100]
    EXPECT_GE(stats->hunger, 0.0f);
    EXPECT_LE(stats->hunger, 100.0f);
    EXPECT_GE(stats->thirst, 0.0f);
    EXPECT_LE(stats->thirst, 100.0f);
    EXPECT_GE(stats->stamina, 0.0f);
    EXPECT_LE(stats->stamina, 100.0f);
    EXPECT_GE(stats->fatigue, 0.0f);
    EXPECT_LE(stats->fatigue, 100.0f);
    EXPECT_GE(stats->temperature, 0.0f);
    EXPECT_LE(stats->temperature, 100.0f);

    // more specific expectations
    EXPECT_NEAR(100.0f, stats->hunger, 1e-4f);
    EXPECT_NEAR(100.0f, stats->thirst, 1e-4f);
    EXPECT_NEAR(0.0f, stats->stamina, 1e-4f);
    EXPECT_NEAR(100.0f, stats->fatigue, 1e-4f);
    EXPECT_NEAR(0.0f, stats->temperature, 1e-4f);
}

TEST(SurvivalDecaySystemTests, DeltaTimeScalingIsConsistent)
{
    SurvivalDecayConfig config{};
    config.hungerPerSecond = 3.0f;
    config.thirstPerSecond = 4.0f;
    config.staminaPerSecond = -2.5f;
    config.fatiguePerSecond = 1.0f;
    config.temperaturePerSecond = 0.5f;

    // first register/system - one step dt = 1.0
    Registry registryFull;
    EntityId eFull = registryFull.CreateEntity();
    SurvivalStats sFullInitial{};
    registryFull.AddComponent<SurvivalStats>(eFull, sFullInitial);

    SurvivalDecaySystem systemFull(config);
    systemFull.RegisterEntity(eFull);

    const float dtFull = 1.0f;
    systemFull.Update(registryFull, dtFull);

    auto* sFull = registryFull.GetComponent<SurvivalStats>(eFull);
    ASSERT_NE(nullptr, sFull);

    // second register/system - two steps of 0.5
    Registry registryHalf;
    EntityId eHalf = registryHalf.CreateEntity();
    SurvivalStats sHalfInitial{};
    registryHalf.AddComponent<SurvivalStats>(eHalf, sHalfInitial);

    SurvivalDecaySystem systemHalf(config);
    systemHalf.RegisterEntity(eHalf);

    const float dtHalf = 0.5f;
    systemHalf.Update(registryHalf, dtHalf);
    systemHalf.Update(registryHalf, dtHalf);

    auto* sHalf = registryHalf.GetComponent<SurvivalStats>(eHalf);
    ASSERT_NE(nullptr, sHalf);

    EXPECT_NEAR(sFull->hunger, sHalf->hunger, 1e-4f);
    EXPECT_NEAR(sFull->thirst, sHalf->thirst, 1e-4f);
    EXPECT_NEAR(sFull->stamina, sHalf->stamina, 1e-4f);
    EXPECT_NEAR(sFull->fatigue, sHalf->fatigue, 1e-4f);
    EXPECT_NEAR(sFull->temperature, sHalf->temperature, 1e-4f);
}

TEST(SurvivalDecaySystemTests, DoesNothingWhenDeltaTimeNonPositive)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    SurvivalStats initial{};
    initial.hunger = 10.0f;
    initial.thirst = 20.0f;
    initial.stamina = 80.0f;
    initial.fatigue = 30.0f;
    initial.temperature = 40.0f;
    registry.AddComponent<SurvivalStats>(e, initial);

    SurvivalDecayConfig config{};
    config.hungerPerSecond = 1.0f;
    config.thirstPerSecond = 2.0f;
    config.staminaPerSecond = -5.0f;
    config.fatiguePerSecond = 3.0f;
    config.temperaturePerSecond = -4.0f;

    SurvivalDecaySystem system(config);
    system.RegisterEntity(e);

    system.Update(registry, 0.0f);
    system.Update(registry, -1.0f);

    auto* stats = registry.GetComponent<SurvivalStats>(e);
    ASSERT_NE(nullptr, stats);

    EXPECT_FLOAT_EQ(initial.hunger, stats->hunger);
    EXPECT_FLOAT_EQ(initial.thirst, stats->thirst);
    EXPECT_FLOAT_EQ(initial.stamina, stats->stamina);
    EXPECT_FLOAT_EQ(initial.fatigue, stats->fatigue);
    EXPECT_FLOAT_EQ(initial.temperature, stats->temperature);
}

TEST(SurvivalDecaySystemTests, IgnoresEntitiesWithoutSurvivalStats)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    // without SurvivalStats

    SurvivalDecayConfig config{};
    config.hungerPerSecond = 1.0f;
    config.thirstPerSecond = 2.0f;
    config.staminaPerSecond = -5.0f;
    config.fatiguePerSecond = 3.0f;
    config.temperaturePerSecond = -4.0f;

    SurvivalDecaySystem system(config);
    system.RegisterEntity(e);

    // checking that it not crash
    system.Update(registry, 1.0f);
    SUCCEED();
}