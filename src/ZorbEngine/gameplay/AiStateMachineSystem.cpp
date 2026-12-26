#include "pch.h"
#include "Gameplay/AiStateMachineSystem.h"
#include "Gameplay/Components.h"

namespace Zorb::Gameplay
{
    namespace
    {
        // below this health fraction, enemies will try to flee instead of fight
        constexpr float kLowHealthFractionForFlee = 0.5f;

        // how long since last sighting still counts as recent for Search state
        constexpr float kMaxLostSightForSearch = 2.0f;
    }

    using Zorb::ECS::EntityId;
    using Zorb::ECS::Registry;

    void AiStateMachineSystem::RegisterEnemy(EntityId id)
    {
        m_enemies.push_back(id);
    }

    void AiStateMachineSystem::Update(Registry& registry, float deltaTime)
    {
        for (EntityId id : m_enemies)
        {
            auto* state = registry.GetComponent<AiState>(id);
            auto* perception = registry.GetComponent<AiPerception>(id);

            if (!state || !perception)
                continue;

            auto* health = registry.GetComponent<Health>(id);
            auto* patrol = registry.GetComponent<PatrolRoute>(id);

            UpdateSingle(*state, *perception, health, patrol, deltaTime);

        }
    }

    void AiStateMachineSystem::UpdateSingle(
        AiState& state,
        const AiPerception& perception,
        const Health* health,
        const PatrolRoute* patrol,
        float                       deltaTime)
    {
        const AiStateKind originalState = state.state;

        auto changeState = [&](AiStateKind newState)
            {
                if (state.state != newState)
                {
                    state.state = newState;
                }
            };

        if (health && health->max > 0)
        {
            const float fraction =
                static_cast<float>(health->current) /
                static_cast<float>(health->max);

            if (fraction > 0.0f && fraction <= kLowHealthFractionForFlee)
            {
                changeState(AiStateKind::Flee);
            }
        }

        // unless already in Flee, which stays as-is
        if (perception.seesPlayer && state.state != AiStateKind::Flee)
        {
            changeState(AiStateKind::Chase);
        }
        else
        {
            switch (state.state)
            {
            case AiStateKind::Idle:
                // hearing a noise should move into a short Search phase
                // around lastKnownPlayerPos, even without direct LOS
                if (perception.heardNoiseRecently)
                {
                    changeState(AiStateKind::Search);
                }
                else if (patrol && !patrol->waypoints.empty())
                {
                    changeState(AiStateKind::Patrol);
                }
                break;

            case AiStateKind::Patrol:
                // remain in Patrol until other conditions override
                // hearing a noise into Search for a short time
                if (perception.heardNoiseRecently)
                {
                    changeState(AiStateKind::Search);
                }
                break;

            case AiStateKind::Chase:
                // lost sight of the player Search or fall back to baseline
                if (!perception.seesPlayer)
                {
                    if (perception.timeSinceLastSighting > 0.0f &&
                        perception.timeSinceLastSighting <= kMaxLostSightForSearch)
                    {
                        changeState(AiStateKind::Search);
                    }
                    else if (perception.timeSinceLastSighting > kMaxLostSightForSearch)
                    {
                        if (patrol && !patrol->waypoints.empty())
                            changeState(AiStateKind::Patrol);
                        else
                            changeState(AiStateKind::Idle);
                    }
                }
                break;

            case AiStateKind::Search:
                // if searched longer than the recent-sighting window, give up
                if (perception.timeSinceLastSighting > kMaxLostSightForSearch)
                {
                    if (patrol && !patrol->waypoints.empty())
                        changeState(AiStateKind::Patrol);
                    else
                        changeState(AiStateKind::Idle);
                }
                break;

            case AiStateKind::Flee:
                // stay in Flee as long as HP is low
                break;

            case AiStateKind::Sleeping:
                // waking Sleeping enemies (ambush) TODO systems using triggers.
                break;
            }
        }

        // if state changed this frame, reset timer for new state
        // otherwise, accumulate time.
        if (state.state != originalState)
        {
            state.timeInState = 0.0f;
        }
        else
        {
            state.timeInState += deltaTime;
        }
    }
}