#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    // processing system for status effects such as Poison and Bleeding
    class StatusEffectSystem : public Zorb::ECS::ISystem
    {
    public:
        StatusEffectSystem() = default;

        void RegisterEntity(Zorb::ECS::EntityId id)
        {
            m_entities.push_back(id);
        }

        void UnregisterEntity(Zorb::ECS::EntityId id)
        {
            auto it = std::remove(m_entities.begin(), m_entities.end(), id);
            m_entities.erase(it, m_entities.end());
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_entities;
    };
}