#pragma once
#include "Components.h"
#include <cmath>

namespace Zorb::Gameplay
{
    inline bool IsWithinInteractRange(const Position& a,
        const Position& b,
        float radiusTiles) noexcept
    {
        if (radiusTiles < 0.0f)
            return false;

        const float dx = std::fabs(a.x - b.x);
        const float dy = std::fabs(a.y - b.y);

        // melee checks dx + dy
        return (dx + dy) <= radiusTiles;
    }
}