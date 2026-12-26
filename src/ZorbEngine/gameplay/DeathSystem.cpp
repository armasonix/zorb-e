#include "pch.h"
#include "DeathSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void DeathSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        for (EntityId id : m_entities)
        {
            auto* health = registry.GetComponent<Health>(id);
            if (!health)
                continue;

            if (health->current > 0)
                continue;

            if (!registry.HasComponent<DeadTag>(id))
            {
                registry.AddComponent<DeadTag>(id, DeadTag{});
            }

            if (m_audio && !m_playerDeathSoundPlayed)
            {
                m_audio->PlaySound(m_deathSound, 1.0f);
                m_playerDeathSoundPlayed = true;
            }
        }
    }
}