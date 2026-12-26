#include "pch.h"
#include "AiPatrolSystem.h"
#include <cmath>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        // how close must be to a waypoint to consider it reached in world units
        constexpr float kWaypointEpsilon = 0.1f;
    }

    void AiPatrolSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        for (EntityId id : m_enemies)
        {
            auto* state = registry.GetComponent<AiState>(id);
            auto* route = registry.GetComponent<PatrolRoute>(id);
            auto* pos = registry.GetComponent<Position>(id);
            auto* vel = registry.GetComponent<Velocity>(id);
            auto* dead = registry.GetComponent<DeadTag>(id);

            if (!state || !route || !pos || !vel)
                continue;

            // dead enemies do not move
            if (dead)
            {
                vel->vx = 0.0f;
                vel->vy = 0.0f;
                continue;
            }

            if (state->state != AiStateKind::Patrol)
                continue;

            if (route->waypoints.empty())
            {
                vel->vx = 0.0f;
                vel->vy = 0.0f;
                continue;
            }

            // clamp currentIndex into valid range
            const int count = static_cast<int>(route->waypoints.size());
            if (route->currentIndex < 0 || route->currentIndex >= count)
            {
                route->currentIndex = 0;
            }

            const PatrolWaypoint& wp =
                route->waypoints[static_cast<std::size_t>(route->currentIndex)];

            const float dx = static_cast<float>(wp.x) - pos->x;
            const float dy = static_cast<float>(wp.y) - pos->y;
            const float distSq = dx * dx + dy * dy;

            // if effectively at the waypoint advance to the next according to loop flag
            if (distSq <= kWaypointEpsilon * kWaypointEpsilon)
            {
                vel->vx = 0.0f;
                vel->vy = 0.0f;

                if (count > 0)
                {
                    if (route->currentIndex < count - 1)
                    {
                        route->currentIndex += 1;
                    }
                    else
                    {
                        if (route->loop)
                            route->currentIndex = 0;
                        else
                            route->currentIndex = count - 1;
                    }
                }

                continue;
            }

            // otherwise, move along the dominant axis towards the waypoint
            const float absDx = std::fabs(dx);
            const float absDy = std::fabs(dy);

            vel->vx = 0.0f;
            vel->vy = 0.0f;

            if (absDx > absDy)
            {
                vel->vx = (dx > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
            else if (absDy > absDx)
            {
                vel->vy = (dy > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
            else
            {
                // equal displacement: break ties by X
                vel->vx = (dx > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
        }
    }
}