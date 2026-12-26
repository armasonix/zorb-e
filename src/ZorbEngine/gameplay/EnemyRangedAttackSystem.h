#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"

namespace Zorb::Gameplay
{
    class EnemyRangedAttackSystem : public Zorb::ECS::ISystem
    {
    public:
        void SetPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId m_player{};
        bool m_hasPlayer = false;
    };
}