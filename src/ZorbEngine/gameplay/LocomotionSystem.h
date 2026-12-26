#pragma once
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    // locomotion system: pos += vel * deltaTime for registered entities
    // works according to an explicit list through RegisterEntity()
    class LocomotionSystem : public Zorb::ECS::ISystem
    {
    public:
        // adds an entity to list of those to be moved
        void RegisterEntity(Zorb::ECS::EntityId id);

        // implementation ISystem
        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_entities;
    };
}