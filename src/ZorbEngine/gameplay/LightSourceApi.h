#pragma once
#include "ECS/Registry.h"
#include "ECS/Entity.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    // runtime description of light source in tile-space
    struct LightInstance
    {
        int   tileX = 0;
        int   tileY = 0;
        int   radius = 0;
        float intensity = 0.0f;
    };

    // collects active point lights from a registry, based on Position + PointLight components.
    // only entities with both Position and PointLight are considered
    // lights with enabled == false, radius <= 0 or intensity <= 0 are skipped
    // tileX/tileY are computed as floor(Position.x/y) with static_cast<int>
    std::vector<LightInstance> CollectLightSources(
        const Zorb::ECS::Registry& registry,
        const std::vector<Zorb::ECS::EntityId>& candidates);
}