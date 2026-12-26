#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    //  aggression within a group when one enemy becomes aggressive
    // after seeing the player via AiPerceptionSystem + AiStateMachineSystem
    // enemies share a integer AiGroupId all members with the same id are linked
    // any member in a group is in a Chase / Alerted / Search,
    // other alive in Idle/Patrol escalate to Chase as well
    class AiGroupCoordinationSystem : public Zorb::ECS::ISystem
    {
    public:
        AiGroupCoordinationSystem() = default;

        // register an AI-controlled enemy that participates in group aggression
        void RegisterEnemy(Zorb::ECS::EntityId id)
        {
            m_enemies.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_enemies;
    };
}