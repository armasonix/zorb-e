#include "pch.h"
#include "LocomotionSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void LocomotionSystem::RegisterEntity(EntityId id)
    {
        m_entities.push_back(id);
    }

    void LocomotionSystem::Update(Registry& registry, float deltaTime)
    {
        if (deltaTime == 0.0f)
            return;

        for (EntityId id : m_entities)
        {
            auto* pos = registry.GetComponent<Position>(id);
            auto* vel = registry.GetComponent<Velocity>(id);

            if (!pos || !vel)
                continue;

            pos->x += vel->vx * deltaTime;
            pos->y += vel->vy * deltaTime;
        }
    }
}