#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "TimeOfDayEnvironment.h"
#include <vector>
#include <algorithm>

namespace Zorb::Gameplay
{
    // configuration for SurvivalDecaySystem
    // all values units per second in 0..100
    struct SurvivalDecayConfig
    {
        float hungerPerSecond = 0.0f;
        float thirstPerSecond = 0.0f;
        float staminaPerSecond = 0.0f;
        float fatiguePerSecond = 0.0f;
        float temperaturePerSecond = 0.0f;
    };

    // system that updates SurvivalStats over time
    // hunger increases 0 -> 100, starving
    // thirst increases 0 -> 100, dehydrated
    // stamina may decrease 100 -> 0, exhausted
    // fatigue increases 0 -> 100, very tired
    // temperature drifts 0 -> 100, bad temperature
    class SurvivalDecaySystem : public Zorb::ECS::ISystem
    {
    public:
        explicit SurvivalDecaySystem(const SurvivalDecayConfig& config) noexcept
            : m_config(config)
        {
        }

        // hungerPerSecond growth speed of hunger
        // thirstPerSecond growth speed of thirst
        // staminaDecayPerSecond POSITIVE speed of stamina
        // internally stored as neg stamina delta
        SurvivalDecaySystem(float hungerPerSecond,
            float thirstPerSecond,
            float staminaDecayPerSecond) noexcept
        {
            m_config.hungerPerSecond = hungerPerSecond;
            m_config.thirstPerSecond = thirstPerSecond;
            m_config.staminaPerSecond = -staminaDecayPerSecond;
            m_config.fatiguePerSecond = 0.0f;
            m_config.temperaturePerSecond = 0.0f;
        }

        // registers entity SurvivalStats should be updated
        void RegisterEntity(Zorb::ECS::EntityId id)
        {
            m_entities.push_back(id);
        }

        // helper if ever need to remove entities
        void UnregisterEntity(Zorb::ECS::EntityId id)
        {
            auto it = std::remove(m_entities.begin(), m_entities.end(), id);
            m_entities.erase(it, m_entities.end());
        }

        // attach global TimeOfDay state may be nullptr
        void SetTimeOfDayState(const TimeOfDayState* state) noexcept
        {
            m_timeOfDay = state;
        }

        // attach global Environment state may be nullptr
        void SetEnvironmentState(const EnvironmentState* state) noexcept
        {
            m_environment = state;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

        const SurvivalDecayConfig& GetConfig() const noexcept { return m_config; }
        void SetConfig(const SurvivalDecayConfig& config) noexcept { m_config = config; }

    private:
        SurvivalDecayConfig m_config{};
        const TimeOfDayState* m_timeOfDay = nullptr;
        const EnvironmentState* m_environment = nullptr;
        std::vector<Zorb::ECS::EntityId> m_entities;

        void ApplyEnvironmentModifiers(SurvivalDecayConfig& config) const;
    };
}