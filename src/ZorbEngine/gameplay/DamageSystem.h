#pragma once
#include "ECS/System.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    class DamageSystem : public Zorb::ECS::ISystem
    {
    public:
        // registers an entity for damage handling
        void RegisterEntity(Zorb::ECS::EntityId id)
        {
            m_entities.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_entities;
    };
}