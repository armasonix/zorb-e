#pragma once
#include "Components.h"
#include "ECS/Entity.h"

namespace Zorb::Gameplay
{
    inline void SetTargeting(TargetingTelemetry& targeting,
        Zorb::ECS::EntityId target,
        bool hasTarget) noexcept
    {
        if (!hasTarget || !Zorb::ECS::IsValidEntityId(target))
        {
            targeting.hasTarget = false;
            targeting.selectedTarget = Zorb::ECS::kInvalidEntityId;
            return;
        }

        targeting.hasTarget = true;
        targeting.selectedTarget = target;
    }
}