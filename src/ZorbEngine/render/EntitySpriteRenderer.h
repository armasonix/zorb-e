#pragma once
#include "ECS/Entity.h"
#include "ECS/Registry.h"
#include "RenderBackend.h"
#include "Camera2D.h"
#include "World/FovGrid.h"
#include <vector>

namespace Zorb::Render
{
    // entity sprite renderer
    // listen Position, PlayerTag, EnemyTag from Registry
    // draws rectangles of different colors for player and enemies
    class EntitySpriteRenderer
    {
    public:
        explicit EntitySpriteRenderer(IRenderBackend& backend);

        // registers entity for rendering
        void RegisterEntity(Zorb::ECS::EntityId id);

        void SetFovGrid(const Zorb::World::FovGrid* fov) noexcept
        {
            m_fovGrid = fov;
        }

        // renders all registered entities
        void Render(Zorb::ECS::Registry& registry,
            const Camera2D& camera,
            float tileWidth,
            float tileHeight);

    private:
        IRenderBackend& m_backend;
        std::vector<Zorb::ECS::EntityId>     m_entities;
        // optional FOV-helper
        const Zorb::World::FovGrid* m_fovGrid = nullptr;
    };
}