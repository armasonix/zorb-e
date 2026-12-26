#include "pch.h"
#include "DamageSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void DamageSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        std::vector<EntityId> requestsToDestroy;

        registry.ForEach<DamageRequest>(
            [&](EntityId requestEntity, DamageRequest& request)
            {
                if (auto* health = registry.GetComponent<Health>(request.target))
                {
                    ApplyDamage(*health, request.amount);
                }
                requestsToDestroy.push_back(requestEntity);
            });

        for (EntityId id : requestsToDestroy)
        {
            registry.DestroyEntity(id);
        }

        for (EntityId id : m_entities)
        {
            auto* health = registry.GetComponent<Health>(id);
            auto* damage = registry.GetComponent<Damage>(id);

            if (!health || !damage)
                continue;

            ApplyDamage(*health, damage->amount);

            registry.RemoveComponent<Damage>(id);
        }
    }
}