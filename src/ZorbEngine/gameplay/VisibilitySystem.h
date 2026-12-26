#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "World/TileMap.h"
#include "World/FovGrid.h"
#include "core/FovCalculator.h"

namespace Zorb::Gameplay
{
    // system that keeps FOV grid up to date based on the player position and world TileMap
    // uses Core::FovCalculator for line-of-sight
    // marks currently visible tiles as visible
    // any tile that has ever been visible becomes explored
    class VisibilitySystem : public Zorb::ECS::ISystem
    {
    public:
        VisibilitySystem(const Zorb::World::TileMap& map,
            Zorb::World::FovGrid& fovGrid,
            int                         maxRadius);

        // register the player entity to follow
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        const Zorb::World::TileMap& m_map;
        Zorb::World::FovGrid& m_fovGrid;
        Zorb::Core::FovCalculator   m_fovCalc;

        int                         m_maxRadius = 0;
        Zorb::ECS::EntityId         m_player{};
        bool                        m_hasPlayer = false;
    };
}