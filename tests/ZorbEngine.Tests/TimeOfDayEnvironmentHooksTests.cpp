#include "pch.h"
#include "Core/WorldTime.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/SurvivalDecaySystem.h"
#include "Gameplay/TimeOfDayEnvironment.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;
using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(TimeOfDayEnvironmentHooksTests, ComputesTimeOfDayPhaseFromWorldTime)
{
    WorldTime worldTime;
    const float dayLengthSeconds = 60.0f;

    // 10 seconds -> still Day
    worldTime.AddSeconds(10.0f);
    TimeOfDayState morning =
        ComputeTimeOfDayFromWorldTime(worldTime, dayLengthSeconds);

    EXPECT_EQ(TimeOfDayPhase::Day, morning.phase);
    EXPECT_NEAR(10.0f / dayLengthSeconds, morning.normalizedTimeOfDay, 1e-4f);

    // another 30 seconds -> a total of 40, thats already > 0.5 days => Night
    worldTime.AddSeconds(30.0f);
    TimeOfDayState evening =
        ComputeTimeOfDayFromWorldTime(worldTime, dayLengthSeconds);

    EXPECT_EQ(TimeOfDayPhase::Night, evening.phase);
    EXPECT_NEAR(40.0f / dayLengthSeconds, evening.normalizedTimeOfDay, 1e-4f);
}

TEST(TimeOfDayEnvironmentHooksTests, NightIncreasesFatigueDecay)
{
    SurvivalDecayConfig config{};
    config.hungerPerSecond = 0.0f;
    config.thirstPerSecond = 0.0f;
    config.staminaPerSecond = 0.0f;
    config.fatiguePerSecond = 2.0f;  // base speed
    config.temperaturePerSecond = 0.0f;

    const float dt = 1.0f;

    // day
    {
        Registry registry;
        EntityId e = registry.CreateEntity();

        SurvivalStats stats{};
        registry.AddComponent<SurvivalStats>(e, stats);

        SurvivalDecaySystem system(config);

        TimeOfDayState timeOfDay{};
        timeOfDay.phase = TimeOfDayPhase::Day;

        EnvironmentState env{};
        env.flags = EnvironmentFlags::None;

        system.RegisterEntity(e);
        system.SetTimeOfDayState(&timeOfDay);
        system.SetEnvironmentState(&env);

        system.Update(registry, dt);

        auto* stored = registry.GetComponent<SurvivalStats>(e);
        ASSERT_NE(nullptr, stored);
        EXPECT_NEAR(2.0f, stored->fatigue, 1e-4f); // 2 * 1.0
    }

    // night
    {
        Registry registry;
        EntityId e = registry.CreateEntity();

        SurvivalStats stats{};
        registry.AddComponent<SurvivalStats>(e, stats);

        SurvivalDecaySystem system(config);

        TimeOfDayState timeOfDay{};
        timeOfDay.phase = TimeOfDayPhase::Night;

        EnvironmentState env{};
        env.flags = EnvironmentFlags::None;

        system.RegisterEntity(e);
        system.SetTimeOfDayState(&timeOfDay);
        system.SetEnvironmentState(&env);

        system.Update(registry, dt);

        auto* stored = registry.GetComponent<SurvivalStats>(e);
        ASSERT_NE(nullptr, stored);
        // 2 * 1.5 = 3
        EXPECT_NEAR(3.0f, stored->fatigue, 1e-4f);
    }
}

TEST(TimeOfDayEnvironmentHooksTests, ColdEnvironmentIncreasesHungerAndTemperatureDecay)
{
    SurvivalDecayConfig config{};
    config.hungerPerSecond = 1.0f;
    config.thirstPerSecond = 0.0f;
    config.staminaPerSecond = 0.0f;
    config.fatiguePerSecond = 0.0f;
    config.temperaturePerSecond = 1.0f;

    TimeOfDayState timeOfDay{};
    timeOfDay.phase = TimeOfDayPhase::Day; // effect is only from the environment

    const float dt = 2.0f;

    float hungerBase = 0.0f;
    float temperatureBase = 0.0f;

    // without environment
    {
        Registry registry;
        EntityId e = registry.CreateEntity();

        SurvivalStats stats{};
        registry.AddComponent<SurvivalStats>(e, stats);

        EnvironmentState env{};
        env.flags = EnvironmentFlags::None;

        SurvivalDecaySystem system(config);
        system.RegisterEntity(e);
        system.SetTimeOfDayState(&timeOfDay);
        system.SetEnvironmentState(&env);

        system.Update(registry, dt);

        auto* stored = registry.GetComponent<SurvivalStats>(e);
        ASSERT_NE(nullptr, stored);

        hungerBase = stored->hunger;
        temperatureBase = stored->temperature;

        EXPECT_NEAR(2.0f, hungerBase, 1e-4f); // 1/sec * 2s
        EXPECT_NEAR(2.0f, temperatureBase, 1e-4f); // 1/sec * 2s
    }

    // cold environment
    {
        Registry registry;
        EntityId e = registry.CreateEntity();

        SurvivalStats stats{};
        registry.AddComponent<SurvivalStats>(e, stats);

        EnvironmentState env{};
        env.flags = EnvironmentFlags::Cold;

        SurvivalDecaySystem system(config);
        system.RegisterEntity(e);
        system.SetTimeOfDayState(&timeOfDay);
        system.SetEnvironmentState(&env);

        system.Update(registry, dt);

        auto* stored = registry.GetComponent<SurvivalStats>(e);
        ASSERT_NE(nullptr, stored);

        // 1/sec * 2s * 1.5 = 3
        EXPECT_NEAR(3.0f, stored->hunger, 1e-4f);
        EXPECT_NEAR(3.0f, stored->temperature, 1e-4f);

        EXPECT_GT(stored->hunger, hungerBase);
        EXPECT_GT(stored->temperature, temperatureBase);
    }
}