#include "pch.h"
#include "EntitySpriteRenderer.h"
#include "Gameplay/SpatialComponents.h"
#include "Gameplay/SpriteAppearance.h"
#include "Gameplay/Components.h"
#include <algorithm>
#include <cmath>

namespace Zorb::Render
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Gameplay::Position;
    using Zorb::Gameplay::SpriteAppearance;
    using Zorb::Gameplay::RenderLayer;
    using Zorb::Gameplay::DeadTag;
    using Zorb::World::FovGrid;
    using Zorb::World::VisibilityState;

    namespace
    {
        inline int ToTileCoord(float v) noexcept
        {
            return static_cast<int>(std::floor(v + 0.5f));
        }

        Color ToColor(const SpriteAppearance& ap) noexcept
        {
            return Color{ ap.tintR, ap.tintG, ap.tintB, ap.tintA };
        }

        struct DrawItem
        {
            EntityId id{};
            SpriteAppearance appearance{};
            float worldX = 0.0f;
            float worldY = 0.0f;
        };

        bool LayerLess(const DrawItem& a, const DrawItem& b) noexcept
        {
            if (a.appearance.layer != b.appearance.layer)
                return a.appearance.layer < b.appearance.layer;
            return a.appearance.sortFootY < b.appearance.sortFootY;
        }
    }

    EntitySpriteRenderer::EntitySpriteRenderer(IRenderBackend& backend)
        : m_backend(backend)
    {
    }

    void EntitySpriteRenderer::RegisterEntity(EntityId id)
    {
        m_entities.push_back(id);
    }

    void EntitySpriteRenderer::Render(Registry& registry,
        const Camera2D& camera,
        float tileWidth,
        float tileHeight)
    {
        const bool useFov = (m_fovGrid != nullptr);
        std::vector<DrawItem> drawList;
        drawList.reserve(m_entities.size());
        std::vector<EntityId> seen;
        seen.reserve(m_entities.size());

        auto consider = [&](EntityId id)
            {
                for (EntityId already : seen)
                {
                    if (already == id)
                        return;
                }
                seen.push_back(id);

                auto* pos = registry.GetComponent<Position>(id);
                auto* appearance = registry.GetComponent<SpriteAppearance>(id);

                if (!pos || !appearance || !appearance->visible)
                    return;

                const int tileX = ToTileCoord(pos->x);
                const int tileY = ToTileCoord(pos->y);

                if (useFov && appearance->layer != RenderLayer::Effect)
                {
                    VisibilityState state = m_fovGrid->GetState(tileX, tileY);
                    if (state != VisibilityState::Visible)
                        return;
                }

                if (registry.HasComponent<DeadTag>(id))
                {
                    SpriteAppearance deadTint = *appearance;
                    deadTint.tintR = 0.4f;
                    deadTint.tintG = 0.4f;
                    deadTint.tintB = 0.4f;
                    deadTint.layer = RenderLayer::LowObject;
                    drawList.push_back(DrawItem{ id, deadTint, pos->x, pos->y });
                }
                else
                {
                    drawList.push_back(DrawItem{ id, *appearance, pos->x, pos->y });
                }
            };

        for (EntityId id : m_entities)
            consider(id);

        registry.ForEach<SpriteAppearance>([&](EntityId id, SpriteAppearance&)
            {
                consider(id);
            });

        std::sort(drawList.begin(), drawList.end(), LayerLess);

        for (const DrawItem& item : drawList)
        {
            float worldX = 0.0f;
            float worldY = 0.0f;
            GridToWorld(camera, item.worldX, item.worldY, tileWidth, tileHeight, worldX, worldY);

            RectF worldRect;
            const float scale = item.appearance.scale > 0.0f ? item.appearance.scale : 1.0f;
            worldRect.width = tileWidth * scale;
            worldRect.height = tileHeight * scale;
            worldRect.x = worldX + (tileWidth - worldRect.width) * 0.5f;
            worldRect.y = worldY + (tileHeight - worldRect.height) * 0.5f;

            RectF screenRect = WorldToScreen(camera, worldRect);
            const Color tint = ToColor(item.appearance);
            if (item.appearance.round)
                m_backend.DrawFilledCircle(screenRect, tint);
            else
                m_backend.DrawSprite(item.appearance.textureId, screenRect, tint);
        }
    }
}