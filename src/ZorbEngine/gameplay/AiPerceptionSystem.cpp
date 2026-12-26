#include "pch.h"
#include "AiPerceptionSystem.h"
#include <algorithm>
#include <cmath>

namespace Zorb::Gameplay
{
    using Zorb::ECS::EntityId;
    using Zorb::ECS::Registry;
    using Zorb::World::TileMap;
    using Zorb::World::LightLevel;

    AiPerceptionSystem::AiPerceptionSystem(const TileMap& map,
        const Zorb::World::LightLevelGrid& lightGrid)
        : m_map(map)
        , m_light(lightGrid)
        , m_fovCalc(map.GetWidth(), map.GetHeight())
    {
    }

    void AiPerceptionSystem::RegisterEnemy(EntityId id)
    {
        m_enemies.push_back(id);
    }

    float AiPerceptionSystem::LightLevelToRadiusFactor(LightLevel level) noexcept
    {
        // target behaviour:
        // dim reduced radius, between bright and dark.
        // dark strongly reduced radius half of bright
        switch (level)
        {
        case LightLevel::Bright: return 1.0f;
        case LightLevel::Dim:    return 0.75f;
        case LightLevel::Dark:   return 0.5f;
        }
        return 1.0f;
    }

    void AiPerceptionSystem::Update(Registry& registry, float deltaTime)
    {
        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        if (!playerPos || !playerTag)
            return;

        const int playerTileX = static_cast<int>(std::floor(playerPos->x + 0.5f));
        const int playerTileY = static_cast<int>(std::floor(playerPos->y + 0.5f));

        for (EntityId enemyId : m_enemies)
        {
            auto* enemyPos = registry.GetComponent<Position>(enemyId);
            auto* perceive = registry.GetComponent<AiPerception>(enemyId);

            if (!enemyPos || !perceive)
                continue;

            // default: do not see or hear player this frame
            bool seesNow = false;
            perceive->seesPlayer = false;
            perceive->heardNoiseRecently = false;

            // update sighting timer reset to 0 on successful sight
            perceive->timeSinceLastSighting += deltaTime;

            // vision 
            if (perceive->visionRadius > 0.0f)
            {
                const int enemyTileX = static_cast<int>(std::floor(enemyPos->x + 0.5f));
                const int enemyTileY = static_cast<int>(std::floor(enemyPos->y + 0.5f));

                // distance euclidean squared check
                const float dx = static_cast<float>(playerTileX - enemyTileX);
                const float dy = static_cast<float>(playerTileY - enemyTileY);
                const float distSq = dx * dx + dy * dy;

                // scale radius by light level at the players tile
                const LightLevel level = m_light.GetLevel(playerTileX, playerTileY);
                const float radiusFactor = LightLevelToRadiusFactor(level);
                const float effectiveRadius = perceive->visionRadius * radiusFactor;
                const float effectiveRadiusSq = effectiveRadius * effectiveRadius;

                if (distSq <= effectiveRadiusSq)
                {
                    // distance is acceptable now check LOS using FovCalculator and TileMap
                    m_fovCalc.Clear();
                    const int maxRadiusInt = static_cast<int>(std::ceil(effectiveRadius));

                    m_fovCalc.Compute(
                        enemyTileX,
                        enemyTileY,
                        maxRadiusInt,
                        [this](int x, int y) -> bool
                        {
                            // out-of-bounds treated as opaque
                            if (!m_map.IsInBounds(x, y))
                                return true;

                            // non-walkable tiles block line of sight
                            return !m_map.IsWalkable(x, y);
                        });

                    if (m_fovCalc.IsVisible(playerTileX, playerTileY))
                    {
                        seesNow = true;
                    }
                }
            }

            if (seesNow)
            {
                perceive->seesPlayer = true;
                perceive->timeSinceLastSighting = 0.0f;
                if (auto* state = registry.GetComponent<AiState>(enemyId))
                {
                    state->lastKnownPlayerX = static_cast<float>(playerTileX);
                    state->lastKnownPlayerY = static_cast<float>(playerTileY);
                }
            }
            else
            {
                perceive->seesPlayer = false;
            }

            // hearing: per-frame NoiseBuffer
            // for each enemy with hearing, scan noise events and if both
            // enemys hearingRadius and the event radius, mark
            // heardNoiseRecently and update lastKnownPlayerPos to noise position

            if (m_noise && perceive->hearingRadius > 0.0f)
            {
                const auto& events = m_noise->GetEvents();
                if (!events.empty())
                {
                    const float ex = enemyPos->x;
                    const float ey = enemyPos->y;

                    for (const NoiseEvent& evt : events)
                    {
                        const float dx = evt.x - ex;
                        const float dy = evt.y - ey;
                        const float distSq = dx * dx + dy * dy;

                        // effective radius is the minimum of the enemy hearingRadius
                        // and the events own radius
                        const float maxRadius =
                            std::min(perceive->hearingRadius, evt.radius);
                        if (maxRadius <= 0.0f)
                            continue;

                        const float maxRadiusSq = maxRadius * maxRadius;

                        if (distSq <= maxRadiusSq)
                        {
                            perceive->heardNoiseRecently = true;

                            // treat noise as fresh evidence for Search state
                            perceive->timeSinceLastSighting = 0.0f;

                            if (auto* state = registry.GetComponent<AiState>(enemyId))
                            {
                                state->lastKnownPlayerX = evt.x;
                                state->lastKnownPlayerY = evt.y;
                            }

                            break;
                        }
                    }
                }
            }
            // if did not see player, seesPlayer remains false and
            // timeSinceLastSighting has already been incremented
            // lastKnown is only updated by vision or hearing
        }
    }
}