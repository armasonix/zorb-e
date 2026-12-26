#include "pch.h"
#include "VisibilitySystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::World::TileMap;
    using Zorb::World::FovGrid;
    using Zorb::World::VisibilityState;

    VisibilitySystem::VisibilitySystem(const TileMap& map,
        FovGrid& fovGrid,
        int            maxRadius)
        : m_map(map)
        , m_fovGrid(fovGrid)
        , m_fovCalc(map.GetWidth(), map.GetHeight())
        , m_maxRadius(maxRadius)
    {
        if (m_maxRadius < 0)
            m_maxRadius = 0;
    }

    void VisibilitySystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* pos = registry.GetComponent<Position>(m_player);
        auto* pTag = registry.GetComponent<PlayerTag>(m_player);
        if (!pos || !pTag)
            return;

        const int originX = static_cast<int>(std::floor(pos->x + 0.5f));
        const int originY = static_cast<int>(std::floor(pos->y + 0.5f));

        // reset Visible -> Explored
        m_fovGrid.ClearVisible();

        if (m_maxRadius <= 0)
            return;

        const int width = m_map.GetWidth();
        const int height = m_map.GetHeight();

        const int effectiveRadius = m_maxRadius;

        // recalculate FOV with FovCalculator
        m_fovCalc.Clear();
        m_fovCalc.Compute(
            originX,
            originY,
            effectiveRadius,
            [this](int x, int y) -> bool
            {
                // treat out-of-bounds as opaque for safety
                if (!m_map.IsInBounds(x, y))
                    return true;

                // non-walkable = opaque
                return !m_map.IsWalkable(x, y);
            });

        // copy visibility from FovCalculator to FovGrid
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const bool visible = m_fovCalc.IsVisible(x, y);
                if (visible)
                {
                    // set Visible on next ClearVisible() happens automatically
                    m_fovGrid.SetState(x, y, VisibilityState::Visible);
                }
                // else do nothing
            }
        }
    }
}