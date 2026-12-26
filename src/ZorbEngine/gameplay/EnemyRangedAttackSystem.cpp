#include "pch.h"
#include "EnemyRangedAttackSystem.h"
#include "Components.h"
#include "SpriteAppearance.h"
#include <cmath>
#include <vector>

namespace Zorb::Gameplay
{
    using Zorb::ECS::EntityId;
    using Zorb::ECS::Registry;

    void EnemyRangedAttackSystem::Update(Registry& registry, float deltaTime)
    {
        if (!m_hasPlayer || deltaTime <= 0.0f)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        if (!playerPos || registry.HasComponent<DeadTag>(m_player))
            return;

        std::vector<EntityId> shooters;
        registry.ForEach<RangedAttack>([&](EntityId id, RangedAttack&)
            {
                shooters.push_back(id);
            });

        for (EntityId id : shooters)
        {
            auto* ranged = registry.GetComponent<RangedAttack>(id);
            auto* pos = registry.GetComponent<Position>(id);
            auto* perception = registry.GetComponent<AiPerception>(id);
            if (!ranged || !pos || !perception)
                continue;
            if (registry.HasComponent<DeadTag>(id))
                continue;

            ranged->timeUntilShot -= deltaTime;
            if (ranged->timeUntilShot < 0.0f)
                ranged->timeUntilShot = 0.0f;

            if (!perception->seesPlayer)
                continue;

            const bool boss = registry.HasComponent<BossTag>(id);
            if (boss && perception->seesPlayer)
            {
                ranged->ultTimeLeft -= deltaTime;
                if (ranged->ultTimeLeft < 0.0f)
                    ranged->ultTimeLeft = 0.0f;
            }

            const float dx = playerPos->x - pos->x;
            const float dy = playerPos->y - pos->y;
            const float dist = std::sqrt(dx * dx + dy * dy);
            if (dist > ranged->rangeTiles || dist < 1.2f)
                continue;
            if (ranged->timeUntilShot > 0.0f)
                continue;

            const float inv = 1.0f / dist;
            const bool launchRocket = boss && ranged->ultTimeLeft <= 0.0f;
            const float shotSpeed = launchRocket ? 5.5f : 9.0f;
            const EntityId shot = registry.CreateEntity();
            registry.AddComponent<Position>(shot, *pos);
            Projectile projectile{};
            projectile.vx = dx * inv * shotSpeed;
            projectile.vy = dy * inv * shotSpeed;
            projectile.damage = launchRocket ? 18 : ranged->damage;
            projectile.owner = id;
            projectile.rangeLeft = launchRocket ? ranged->rangeTiles + 4.0f : ranged->rangeTiles;
            projectile.explosive = launchRocket;
            registry.AddComponent<Projectile>(shot, projectile);
            if (launchRocket)
            {
                registry.AddComponent<SpriteAppearance>(shot,
                    MakeSpriteTint(1.0f, 0.35f, 0.05f, 1.0f, RenderLayer::Effect, pos->y));
                if (auto* look = registry.GetComponent<SpriteAppearance>(shot))
                    look->scale = 0.62f;
                ranged->ultTimeLeft = 8.0f;
                ranged->burstLeft = 0;
                ranged->timeUntilShot = ranged->cooldownSeconds;
                continue;
            }

            registry.AddComponent<SpriteAppearance>(shot,
                MakeSpriteTint(1.0f, 0.45f, 0.1f, 1.0f, RenderLayer::Effect, pos->y));
            if (auto* look = registry.GetComponent<SpriteAppearance>(shot))
                look->scale = 0.28f;
            if (boss)
            {
                if (ranged->burstLeft <= 0)
                    ranged->burstLeft = 2;
                else
                    --ranged->burstLeft;
                ranged->timeUntilShot = ranged->burstLeft > 0
                    ? ranged->burstGapSeconds
                    : ranged->cooldownSeconds;
            }
            else
            {
                ranged->timeUntilShot = ranged->cooldownSeconds;
            }
        }
    }
}