#include "pch.h"
#include "SurvivalDecaySystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        constexpr float kNightFatigueMultiplier = 1.5f;

        constexpr float kColdHungerMultiplier = 1.5f;
        constexpr float kColdTemperatureMultiplier = 1.5f;

        constexpr float kHeatThirstMultiplier = 1.25f;
        constexpr float kRainFatigueMultiplier = 1.1f;
    }

    void SurvivalDecaySystem::ApplyEnvironmentModifiers(SurvivalDecayConfig& config) const
    {
        // TimeOfDay night increases fatigue decay
        if (m_timeOfDay)
        {
            if (m_timeOfDay->phase == TimeOfDayPhase::Night)
            {
                config.fatiguePerSecond *= kNightFatigueMultiplier;
            }
        }

        // environment flags
        if (m_environment)
        {
            EnvironmentFlags flags = m_environment->flags;

            if (HasEnvironmentFlag(flags, EnvironmentFlags::Cold))
            {
                config.hungerPerSecond *= kColdHungerMultiplier;
                config.temperaturePerSecond *= kColdTemperatureMultiplier;
            }

            if (HasEnvironmentFlag(flags, EnvironmentFlags::Heat))
            {
                config.thirstPerSecond *= kHeatThirstMultiplier;
            }

            if (HasEnvironmentFlag(flags, EnvironmentFlags::Rain))
            {
                config.fatiguePerSecond *= kRainFatigueMultiplier;
            }
        }
    }

    void SurvivalDecaySystem::Update(Registry& registry, float deltaTime)
    {
        if (deltaTime <= 0.0f)
            return;

        // basic config, common to all is modified to suit time of day and environment
        SurvivalDecayConfig effectiveConfig = m_config;
        ApplyEnvironmentModifiers(effectiveConfig);

        for (EntityId id : m_entities)
        {
            auto* stats = registry.GetComponent<SurvivalStats>(id);
            if (!stats)
                continue;

            // basic continuous decay/growth for all 5 stats
            stats->hunger += effectiveConfig.hungerPerSecond * deltaTime;
            stats->thirst += effectiveConfig.thirstPerSecond * deltaTime;
            stats->stamina += effectiveConfig.staminaPerSecond * deltaTime;
            stats->fatigue += effectiveConfig.fatiguePerSecond * deltaTime;
            stats->temperature += effectiveConfig.temperaturePerSecond * deltaTime;

            // keep in [0, 100] with helper from SurvivalStats
            ClampSurvival(*stats);
        }
    }
}