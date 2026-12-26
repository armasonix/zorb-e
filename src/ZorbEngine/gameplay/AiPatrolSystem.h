#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    // for enemies in AiStateKind::Patrol, moves along PatrolRoute
    // writes Velocity so that LocomotionSystem performs actual movement
    class AiPatrolSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit AiPatrolSystem(float moveSpeed = 1.0f)
            : m_moveSpeed(moveSpeed)
        {
        }

        // registers an AI-controlled enemy that should follow its PatrolRoute
        void RegisterEnemy(Zorb::ECS::EntityId id)
        {
            m_enemies.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_enemies;
        float                            m_moveSpeed = 0.0f;
    };
}