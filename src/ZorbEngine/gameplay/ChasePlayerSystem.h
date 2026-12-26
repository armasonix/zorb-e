#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include <vector>
#include <cmath>

namespace Zorb::Gameplay
{
    // AI system adjusts enemy Velocity to chase player
    // works in tile-space coordinates.
    class ChasePlayerSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit ChasePlayerSystem(float moveSpeed = 1.0f)
            : m_moveSpeed(moveSpeed)
        {
        }

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void RegisterEnemy(Zorb::ECS::EntityId id)
        {
            m_enemies.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId              m_player{};
        bool                             m_hasPlayer = false;
        std::vector<Zorb::ECS::EntityId> m_enemies;
        float                            m_moveSpeed = 0.0f;
    };
}