#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "NoiseModel.h"
#include <vector>

namespace Zorb::Gameplay
{
    // tracks Sleeping enemies and AmbushTrigger volumes
    // when player enters a trigger area OR a strong noise occurs inside it
    // marks trigger as fired and wakes all registered Sleeping enemies
    // into Chase state with a sensible lastKnownPlayerPos
    class AmbushEncounterSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit AmbushEncounterSystem(float noiseStrengthThreshold = 1.0f) noexcept
            : m_noiseStrengthThreshold(noiseStrengthThreshold)
        {
        }

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // register enemy that can participate in ambush encounters
        // starts in AiStateKind::Sleeping with EnemyTag
        void RegisterSleepingEnemy(Zorb::ECS::EntityId id)
        {
            m_sleepingEnemies.push_back(id);
        }

        void RegisterTrigger(Zorb::ECS::EntityId id)
        {
            m_triggers.push_back(id);
        }

        // per-frame noise buffer when set, strong noise events
        // inside a trigger volume can fire ambush
        void SetNoiseBuffer(const NoiseBuffer* buffer) noexcept
        {
            m_noise = buffer;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId               m_player{};
        bool                              m_hasPlayer = false;

        std::vector<Zorb::ECS::EntityId>  m_sleepingEnemies;
        std::vector<Zorb::ECS::EntityId>  m_triggers;

        const NoiseBuffer* m_noise = nullptr;
        float                             m_noiseStrengthThreshold = 1.0f;

        static bool IsInsideTrigger(const AmbushTrigger& t, float wx, float wy) noexcept;
    };
}