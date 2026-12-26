#include "pch.h"
#include "LightSourceApi.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::EntityId;
    using Zorb::ECS::Registry;

    std::vector<LightInstance> CollectLightSources(
        const Registry& registry,
        const std::vector<EntityId>& candidates)
    {
        std::vector<LightInstance> result;
        result.reserve(candidates.size());

        for (EntityId id : candidates)
        {
            auto* pos = registry.GetComponent<Position>(id);
            auto* light = registry.GetComponent<PointLight>(id);

            if (!pos || !light)
                continue;

            if (!light->enabled)
                continue;

            if (light->radius <= 0)
                continue;

            if (light->intensity <= 0.0f)
                continue;

            LightInstance inst;
            inst.tileX = static_cast<int>(pos->x);
            inst.tileY = static_cast<int>(pos->y);
            inst.radius = light->radius;
            inst.intensity = light->intensity;

            result.push_back(inst);
        }

        return result;
    }
}