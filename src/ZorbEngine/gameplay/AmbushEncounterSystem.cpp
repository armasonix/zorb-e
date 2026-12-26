#include "pch.h"
#include "AmbushEncounterSystem.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        // helper convert world position to tile coordinates with truncate
        // consistent with LevelExitSystem and other tile-based checks
        inline void WorldToTile(const Position& p, int& outX, int& outY) noexcept
        {
            outX = static_cast<int>(p.x);
            outY = static_cast<int>(p.y);
        }
    }

    bool AmbushEncounterSystem::IsInsideTrigger(const AmbushTrigger& t, float wx, float wy) noexcept
    {
        const int tx = static_cast<int>(wx);
        const int ty = static_cast<int>(wy);

        const int x0 = t.x;
        const int y0 = t.y;
        const int x1 = t.x + t.width - 1;
        const int y1 = t.y + t.height - 1;

        return (tx >= x0 && tx <= x1 &&
            ty >= y0 && ty <= y1);
    }

    void AmbushEncounterSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);

        if (!playerPos || !playerTag)
            return;

        // dead or missing-health players do not trigger ambush
        if (registry.HasComponent<DeadTag>(m_player))
            return;

        // sleeping enemies at once this to room- or group-local activation
        bool anyTriggerFired = false;
        float wakeTargetX = playerPos->x;
        float wakeTargetY = playerPos->y;

        for (EntityId triggerId : m_triggers)
        {
            auto* trigger = registry.GetComponent<AmbushTrigger>(triggerId);
            if (!trigger || trigger->fired)
                continue;

            bool fire = false;

            // I. player stepping into trigger rectangle
            if (IsInsideTrigger(*trigger, playerPos->x, playerPos->y))
            {
                fire = true;
                wakeTargetX = playerPos->x;
                wakeTargetY = playerPos->y;
            }
            // II. strong noise inside trigger rectangle
            else if (m_noise && !m_noise->Empty())
            {
                const auto& events = m_noise->GetEvents();
                for (const NoiseEvent& evt : events)
                {
                    if (evt.strength < m_noiseStrengthThreshold)
                        continue;

                    if (IsInsideTrigger(*trigger, evt.x, evt.y))
                    {
                        fire = true;
                        wakeTargetX = evt.x;
                        wakeTargetY = evt.y;
                        break;
                    }
                }
            }

            if (fire)
            {
                trigger->fired = true;
                anyTriggerFired = true;
                // any fired trigger wakes all registered sleepers
            }
        }

        if (!anyTriggerFired)
            return;

        for (EntityId enemyId : m_sleepingEnemies)
        {
            auto* state = registry.GetComponent<AiState>(enemyId);
            if (!state)
                continue;

            // dead enemies do not wake
            if (registry.HasComponent<DeadTag>(enemyId))
                continue;

            if (state->state != AiStateKind::Sleeping)
                continue;

            state->state = AiStateKind::Chase;
            state->timeInState = 0.0f;
            state->lastKnownPlayerX = wakeTargetX;
            state->lastKnownPlayerY = wakeTargetY;

            if (auto* perception = registry.GetComponent<AiPerception>(enemyId))
            {
                // model ambush as a strong hearing/alert event
                // handled by AiPerceptionSystem
                perception->heardNoiseRecently = true;
                // timeSinceLastSighting as-is only vision updates
            }
        }
    }
}