#include "pch.h"
#include "AiGroupCoordinationSystem.h"
#include "ECS/Registry.h"
#include <unordered_map>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        struct GroupAggroInfo
        {
            bool hasAggressiveMember = false;
        };

        // returns true if AI state counts as aggressive for group escalation
        bool IsAggressiveState(AiStateKind state) noexcept
        {
            switch (state)
            {
            case AiStateKind::Chase:
            case AiStateKind::Alerted:
            case AiStateKind::Search:
                return true;
            default:
                return false;
            }
        }

        // returns true if AI state is to be escalated into Chase
        bool CanBeEscalated(AiStateKind state) noexcept
        {
            switch (state)
            {
            case AiStateKind::Idle:
            case AiStateKind::Patrol:
            case AiStateKind::Alerted:
            case AiStateKind::Search:
                return true;
            default:
                return false; // flee, Sleeping and others are left untouched
            }
        }
    }

    void AiGroupCoordinationSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (m_enemies.empty())
            return;

        // first pass discover which groups have at least one aggressive member
        std::unordered_map<int, GroupAggroInfo> groupMap;

        for (EntityId id : m_enemies)
        {
            auto* group = registry.GetComponent<AiGroupId>(id);
            auto* state = registry.GetComponent<AiState>(id);

            if (!group || !state)
                continue;

            // dead enemies do not drive group behaviour
            if (registry.HasComponent<DeadTag>(id))
                continue;

            if (IsAggressiveState(state->state))
            {
                auto& info = groupMap[group->groupId];
                info.hasAggressiveMember = true;
            }
        }

        if (groupMap.empty())
            return;

        // second pass: for each member of aggro group, escalate eligible states to Chase
        for (EntityId id : m_enemies)
        {
            auto* group = registry.GetComponent<AiGroupId>(id);
            auto* state = registry.GetComponent<AiState>(id);

            if (!group || !state)
                continue;

            // skip non-aggro groups entirely
            auto it = groupMap.find(group->groupId);
            if (it == groupMap.end() || !it->second.hasAggressiveMember)
                continue;

            // dead enemies and Sleeping ambush units should not be pulled into group chase here
            if (registry.HasComponent<DeadTag>(id))
                continue;

            if (state->state == AiStateKind::Sleeping)
                continue;

            if (!CanBeEscalated(state->state))
                continue;

            state->state = AiStateKind::Chase;
            state->timeInState = 0.0f;
        }
    }
}