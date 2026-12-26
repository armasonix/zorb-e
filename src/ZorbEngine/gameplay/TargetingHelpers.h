#pragma once
#include <cmath>
#include "ECS/Registry.h"
#include "World/FovGrid.h"
#include "Components.h"

namespace Zorb::Gameplay
{
    inline int ToTargetingTile(float v) noexcept
    {
        return static_cast<int>(std::floor(v + 0.5f));
    }

    inline bool IsHostileFaction(FactionType shooterFaction, FactionType other) noexcept
    {
        return (shooterFaction == FactionType::Player && other == FactionType::Enemy)
            || (shooterFaction == FactionType::Enemy && other == FactionType::Player);
    }

    inline bool AcquireHostileTarget(
        Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId shooter,
        const Zorb::World::FovGrid& fovGrid,
        const Position& shooterPos,
        const FirearmStats& firearm,
        const Faction& shooterFaction,
        Zorb::ECS::EntityId& outTarget)
    {
        const int shooterTileX = ToTargetingTile(shooterPos.x);
        const int shooterTileY = ToTargetingTile(shooterPos.y);
        const float maxRange = firearm.maxRangeTiles;
        const float maxRangeSq = maxRange * maxRange;

        Zorb::ECS::EntityId bestTarget{};
        bool hasBest = false;
        float bestDistSq = 0.0f;

        registry.ForEach<Position, Faction, Health>(
            [&](Zorb::ECS::EntityId target,
                Position& targetPos,
                Faction& targetFaction,
                Health& health)
            {
                if (target == shooter)
                    return;

                if (registry.HasComponent<NonHostileTag>(target))
                    return;

                if (registry.HasComponent<DeadTag>(target))
                    return;

                if (health.current <= 0)
                    return;

                if (!IsHostileFaction(shooterFaction.value, targetFaction.value))
                    return;

                const int targetTileX = ToTargetingTile(targetPos.x);
                const int targetTileY = ToTargetingTile(targetPos.y);

                if (!fovGrid.IsVisible(targetTileX, targetTileY))
                    return;

                const float dx = static_cast<float>(targetTileX - shooterTileX);
                const float dy = static_cast<float>(targetTileY - shooterTileY);
                const float distSq = dx * dx + dy * dy;
                if (distSq > maxRangeSq)
                    return;

                if (!hasBest || distSq < bestDistSq
                    || (distSq == bestDistSq && target < bestTarget))
                {
                    hasBest = true;
                    bestTarget = target;
                    bestDistSq = distSq;
                }
            });

        if (!hasBest)
            return false;

        outTarget = bestTarget;
        return true;
    }
}