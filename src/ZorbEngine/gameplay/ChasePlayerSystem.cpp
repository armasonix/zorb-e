#include "pch.h"
#include <cmath>
#include "ChasePlayerSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void ChasePlayerSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        if (!playerPos || !playerTag)
            return;

        for (EntityId enemyId : m_enemies)
        {
            auto* enemyPos = registry.GetComponent<Position>(enemyId);
            auto* enemyVel = registry.GetComponent<Velocity>(enemyId);
            auto* enemyTag = registry.GetComponent<EnemyTag>(enemyId);
            auto* enemyDead = registry.GetComponent<DeadTag>(enemyId);
            auto* aiState = registry.GetComponent<AiState>(enemyId);

            if (!enemyPos || !enemyVel || !enemyTag)
                continue;

            // dead enemies do not move
            if (enemyDead)
            {
                enemyVel->vx = 0.0f;
                enemyVel->vy = 0.0f;
                continue;
            }

            float dx = playerPos->x - enemyPos->x;
            float dy = playerPos->y - enemyPos->y;

            // if already on the same cell dont move
            if (dx == 0.0f && dy == 0.0f)
            {
                enemyVel->vx = 0.0f;
                enemyVel->vy = 0.0f;
                continue;
            }

            // if AiState is present move only in Chase
            const bool shouldChase =
                (aiState == nullptr) || (aiState->state == AiStateKind::Chase);

            if (!shouldChase)
            {
                // do not override velocity for Patrol, Idle
                continue;
            }

            // select an axis with a large displacement modulus
            float absDx = std::fabs(dx);
            float absDy = std::fabs(dy);

            enemyVel->vx = 0.0f;
            enemyVel->vy = 0.0f;

            if (absDx > absDy)
            {
                enemyVel->vx = (dx > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
            else if (absDy > absDx)
            {
                enemyVel->vy = (dy > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
            else
            {
                // if equal, can choose, for example, by X
                enemyVel->vx = (dx > 0.0f) ? m_moveSpeed : -m_moveSpeed;
            }
        }
    }
}