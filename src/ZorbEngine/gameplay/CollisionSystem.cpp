#include "pch.h"
#include "CollisionSystem.h"
#include <cmath>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::World::TileMap;

    namespace
    {
        constexpr float kEpsilon = 0.001f;
        constexpr float kEntitySize = 1.0f;  // 1 tile in width/height
    }

    CollisionSystem::CollisionSystem(const TileMap& map)
        : m_tileMap(&map)
    {
    }

    void CollisionSystem::RegisterEntity(EntityId id)
    {
        m_entities.push_back(id);
    }

    void CollisionSystem::Update(Registry& registry, float deltaTime)
    {
        if (!m_tileMap || deltaTime <= 0.0f)
            return;

        for (EntityId id : m_entities)
        {
            auto* pos = registry.GetComponent<Position>(id);
            auto* vel = registry.GetComponent<Velocity>(id);

            if (!pos || !vel)
                continue;

            float newX = pos->x;
            float newY = pos->y;

            // X movement
            if (vel->vx != 0.0f)
            {
                float candidateX = pos->x + vel->vx * deltaTime;

                if (vel->vx > 0.0f) // right
                {
                    float right = candidateX + kEntitySize - kEpsilon;
                    int   tileX = static_cast<int>(std::floor(right));

                    float top = pos->y + kEpsilon;
                    float bottom = pos->y + kEntitySize - kEpsilon;
                    int   tileTop = static_cast<int>(std::floor(top));
                    int   tileBottom = static_cast<int>(std::floor(bottom));

                    bool blocked = false;
                    for (int ty = tileTop; ty <= tileBottom; ++ty)
                    {
                        if (!m_tileMap->IsWalkable(tileX, ty))
                        {
                            blocked = true;
                            break;
                        }
                    }

                    if (!blocked)
                        newX = candidateX;
                    else
                        vel->vx = 0.0f;
                }
                else // left
                {
                    float left = candidateX + kEpsilon;
                    int   tileX = static_cast<int>(std::floor(left));

                    float top = pos->y + kEpsilon;
                    float bottom = pos->y + kEntitySize - kEpsilon;
                    int   tileTop = static_cast<int>(std::floor(top));
                    int   tileBottom = static_cast<int>(std::floor(bottom));

                    bool blocked = false;
                    for (int ty = tileTop; ty <= tileBottom; ++ty)
                    {
                        if (!m_tileMap->IsWalkable(tileX, ty))
                        {
                            blocked = true;
                            break;
                        }
                    }

                    if (!blocked)
                        newX = candidateX;
                    else
                        vel->vx = 0.0f;
                }
            }

            pos->x = newX;

            // Y movement
            if (vel->vy != 0.0f)
            {
                float candidateY = pos->y + vel->vy * deltaTime;

                if (vel->vy > 0.0f) // bottom
                {
                    float bottom = candidateY + kEntitySize - kEpsilon;
                    int   tileY = static_cast<int>(std::floor(bottom));

                    float left = pos->x + kEpsilon;
                    float right = pos->x + kEntitySize - kEpsilon;
                    int   tileLeft = static_cast<int>(std::floor(left));
                    int   tileRight = static_cast<int>(std::floor(right));

                    bool blocked = false;
                    for (int tx = tileLeft; tx <= tileRight; ++tx)
                    {
                        if (!m_tileMap->IsWalkable(tx, tileY))
                        {
                            blocked = true;
                            break;
                        }
                    }

                    if (!blocked)
                        newY = candidateY;
                    else
                        vel->vy = 0.0f;
                }
                else // top
                {
                    float top = candidateY + kEpsilon;
                    int   tileY = static_cast<int>(std::floor(top));

                    float left = pos->x + kEpsilon;
                    float right = pos->x + kEntitySize - kEpsilon;
                    int   tileLeft = static_cast<int>(std::floor(left));
                    int   tileRight = static_cast<int>(std::floor(right));

                    bool blocked = false;
                    for (int tx = tileLeft; tx <= tileRight; ++tx)
                    {
                        if (!m_tileMap->IsWalkable(tx, tileY))
                        {
                            blocked = true;
                            break;
                        }
                    }

                    if (!blocked)
                        newY = candidateY;
                    else
                        vel->vy = 0.0f;
                }
            }

            pos->y = newY;
        }
    }
}