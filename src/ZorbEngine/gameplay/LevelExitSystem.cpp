#include "pch.h"
#include "Gameplay/LevelExitSystem.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void LevelExitSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        // if progression already requested
        if (m_state.advanceRequested)
            return;

        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        auto* health = registry.GetComponent<Health>(m_player);

        if (!playerPos || !playerTag || !health)
            return;

        // dead player cannot advance a level
        if (registry.HasComponent<DeadTag>(m_player))
            return;

        const int playerTileX = static_cast<int>(playerPos->x);
        const int playerTileY = static_cast<int>(playerPos->y);

        for (EntityId exitId : m_exits)
        {
            auto* exitPos = registry.GetComponent<Position>(exitId);
            auto* exitTag = registry.GetComponent<ExitTag>(exitId);

            if (!exitPos || !exitTag)
                continue;

            const int exitTileX = static_cast<int>(exitPos->x);
            const int exitTileY = static_cast<int>(exitPos->y);

            if (playerTileX == exitTileX && playerTileY == exitTileY)
            {
                m_state.advanceRequested = true;
                break;
            }
        }
    }
}