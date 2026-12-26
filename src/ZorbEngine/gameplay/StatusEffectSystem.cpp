#include "pch.h"
#include "StatusEffectSystem.h"
#include <algorithm>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        // base damage per second for effects before intensity multiplier
        constexpr float kPoisonDamagePerSecondBase = 1.0f;
        constexpr float kBleedingDamagePerSecondBase = 3.0f;
    }

    void StatusEffectSystem::Update(Registry& registry, float deltaTime)
    {
        if (deltaTime <= 0.0f)
            return;

        for (EntityId id : m_entities)
        {
            auto* effects = registry.GetComponent<StatusEffects>(id);
            if (!effects)
                continue;

            auto* health = registry.GetComponent<Health>(id);

            // tick all effects for this entity
            for (auto& effect : effects->active)
            {
                // advance time
                effect.timeLeftSeconds -= deltaTime;
                if (effect.timeLeftSeconds < 0.0f)
                    effect.timeLeftSeconds = 0.0f;

                // if no health still tick time but skip damage
                if (!health)
                    continue;

                float damagePerSecond = 0.0f;
                switch (effect.kind)
                {
                case StatusEffectKind::Poison:
                    damagePerSecond = kPoisonDamagePerSecondBase * effect.intensity;
                    break;
                case StatusEffectKind::Bleeding:
                    damagePerSecond = kBleedingDamagePerSecondBase * effect.intensity;
                    break;
                }

                const float rawDamage = damagePerSecond * deltaTime;
                const int damage = static_cast<int>(rawDamage + 0.0001f);
                if (damage > 0)
                {
                    health->current -= damage;
                    if (health->current < 0)
                        health->current = 0;
                }
            }

            // remove expired effects timeLeftSeconds <= 0
            auto& list = effects->active;
            list.erase(
                std::remove_if(
                    list.begin(),
                    list.end(),
                    [](const StatusEffect& effect)
                    {
                        return effect.timeLeftSeconds <= 0.0f;
                    }),
                list.end());
        }
    }
}