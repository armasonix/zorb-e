#include "pch.h"
#include "ProjectileSystem.h"
#include "Components.h"
#include "RaidLoadout.h"
#include <cmath>
#include <vector>

namespace Zorb::Gameplay
{
    using Zorb::ECS::EntityId;
    using Zorb::ECS::Registry;

    namespace
    {
        int ToTile(float v) noexcept
        {
            return static_cast<int>(std::floor(v + 0.5f));
        }

        void AddBleeding(Registry& registry, EntityId playerId)
        {
            StatusEffects* effects = registry.GetComponent<StatusEffects>(playerId);
            if (!effects)
                effects = &registry.AddComponent<StatusEffects>(playerId, StatusEffects{});
            for (const StatusEffect& effect : effects->active)
            {
                if (effect.kind == StatusEffectKind::Bleeding)
                    return;
            }
            StatusEffect bleeding{};
            bleeding.kind = StatusEffectKind::Bleeding;
            bleeding.timeLeftSeconds = 12.0f;
            bleeding.intensity = 1.0f;
            effects->active.push_back(bleeding);
        }

        void ExplodeRocket(Registry& registry, const Projectile& projectile, int tileX, int tileY, RaidLoadout* loadout)
        {
            registry.ForEach<PlayerTag>([&](EntityId playerId, PlayerTag&)
                {
                    if (registry.HasComponent<DeadTag>(playerId))
                        return;
                    auto* playerPos = registry.GetComponent<Position>(playerId);
                    if (!playerPos)
                        return;
                    const int px = ToTile(playerPos->x);
                    const int py = ToTile(playerPos->y);
                    if (std::abs(px - tileX) + std::abs(py - tileY) > 1)
                        return;
                    int hitDamage = projectile.damage;
                    if (loadout)
                        hitDamage = AbsorbArmorHit(*loadout, hitDamage);
                    const EntityId request = registry.CreateEntity();
                    registry.AddComponent<DamageRequest>(request,
                        DamageRequest{ hitDamage, projectile.owner, playerId });
                    AddBleeding(registry, playerId);
                });
        }
    }

    void ProjectileSystem::Update(Registry& registry, float deltaTime)
    {
        if (deltaTime <= 0.0f)
            return;

        std::vector<EntityId> projectiles;
        registry.ForEach<Projectile>([&](EntityId id, Projectile&)
            {
                projectiles.push_back(id);
            });

        std::vector<EntityId> expired;

        for (EntityId id : projectiles)
        {
            auto* projectile = registry.GetComponent<Projectile>(id);
            auto* pos = registry.GetComponent<Position>(id);
            if (!projectile || !pos)
            {
                expired.push_back(id);
                continue;
            }

            const float speed = std::sqrt(projectile->vx * projectile->vx + projectile->vy * projectile->vy);
            pos->x += projectile->vx * deltaTime;
            pos->y += projectile->vy * deltaTime;
            projectile->rangeLeft -= speed * deltaTime;

            const int tileX = ToTile(pos->x);
            const int tileY = ToTile(pos->y);
            const bool blocked = !m_tileMap.IsWalkable(tileX, tileY) || projectile->rangeLeft <= 0.0f;
            if (blocked && projectile->explosive)
                ExplodeRocket(registry, *projectile, tileX, tileY, m_loadout);
            if (blocked)
            {
                expired.push_back(id);
                continue;
            }

            bool hit = false;
            const bool shotByEnemy = registry.HasComponent<EnemyTag>(projectile->owner);
            if (projectile->explosive)
            {
                registry.ForEach<PlayerTag>([&](EntityId playerId, PlayerTag&)
                    {
                        if (hit || registry.HasComponent<DeadTag>(playerId))
                            return;
                        auto* playerPos = registry.GetComponent<Position>(playerId);
                        if (!playerPos)
                            return;
                        if (ToTile(playerPos->x) != tileX || ToTile(playerPos->y) != tileY)
                            return;
                        ExplodeRocket(registry, *projectile, tileX, tileY, m_loadout);
                        hit = true;
                    });
            }
            else if (shotByEnemy)
            {
                registry.ForEach<PlayerTag>([&](EntityId playerId, PlayerTag&)
                    {
                        if (hit || registry.HasComponent<DeadTag>(playerId))
                            return;
                        auto* playerPos = registry.GetComponent<Position>(playerId);
                        if (!playerPos)
                            return;
                        if (ToTile(playerPos->x) != tileX || ToTile(playerPos->y) != tileY)
                            return;
                        int hitDamage = projectile->damage;
                        if (m_loadout)
                            hitDamage = AbsorbArmorHit(*m_loadout, hitDamage);
                        const EntityId request = registry.CreateEntity();
                        registry.AddComponent<DamageRequest>(request,
                            DamageRequest{ hitDamage, projectile->owner, playerId });
                        if (registry.HasComponent<BossTag>(projectile->owner))
                        {
                            Diseases* diseases = registry.GetComponent<Diseases>(playerId);
                            if (!diseases)
                                diseases = &registry.AddComponent<Diseases>(playerId, Diseases{});
                            AddDiseaseIfMissing(*diseases, DiseaseKind::Parasite, 0.2f);
                        }
                        hit = true;
                    });
            }
            else
            {
                registry.ForEach<EnemyTag>([&](EntityId enemyId, EnemyTag&)
                    {
                        if (hit || enemyId == projectile->owner)
                            return;
                        if (registry.HasComponent<DeadTag>(enemyId))
                            return;
                        auto* enemyPos = registry.GetComponent<Position>(enemyId);
                        if (!enemyPos)
                            return;
                        if (ToTile(enemyPos->x) != tileX || ToTile(enemyPos->y) != tileY)
                            return;

                        const EntityId request = registry.CreateEntity();
                        registry.AddComponent<DamageRequest>(request,
                            DamageRequest{ projectile->damage, projectile->owner, enemyId });
                        hit = true;
                    });
            }

            if (hit)
                expired.push_back(id);
        }

        for (EntityId id : expired)
        {
            if (registry.GetEntityManager().IsAlive(id))
                registry.DestroyEntity(id);
        }
    }
}