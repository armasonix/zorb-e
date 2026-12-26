#include "pch.h"
#include "TileMapRenderer.h"

namespace Zorb::Render
{
    using Zorb::World::TileMap;
    using Zorb::World::TileType;
    using Zorb::World::FovGrid;
    using Zorb::World::VisibilityState;
    using Zorb::World::LightLevel;

    namespace
    {
        Color Darken(const Color& c, float factor) noexcept
        {
            return Color
            {
                c.r * factor,
                c.g * factor,
                c.b * factor,
                c.a
            };
        }
    }

    TileMapRenderer::TileMapRenderer(IRenderBackend& backend, const TileRenderConfig& config)
        : m_backend(backend)
        , m_config(config)
    {}

    void TileMapRenderer::Render(const TileMap& map, float originX, float originY)
    {
        const int width = map.GetWidth();
        const int height = map.GetHeight();

        const bool useFov = (m_fovGrid != nullptr);
        const bool useLight = (m_lightGrid != nullptr);
        constexpr float kExploredFactor = 0.4f;

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const auto& t = map.GetTile(x, y);

                // base color : wall / floor
                Color baseColor;
                if (t.type == TileType::Wall)
                {
                    baseColor = m_config.wallColor;
                }
                else if (t.type == TileType::Door)
                {
                    baseColor = Color{ 0.45f, 0.28f, 0.12f, 1.0f };
                }
                else
                {
                    baseColor = m_config.floorColor;
                }

                Color finalColor = baseColor;

                // fov
                if (useFov)
                {
                    const VisibilityState state = m_fovGrid->GetState(x, y);
                    switch (state)
                    {
                    case VisibilityState::Visible:
                        // show as is
                        finalColor = baseColor;
                        break;
                    case VisibilityState::Explored:
                        // darkened version seen but now out of FOV
                        finalColor = Darken(baseColor, kExploredFactor);
                        break;
                    case VisibilityState::Unseen:
                    default:
                        // completely hidden by fog
                        finalColor = Color::Black();
                        break;
                    }
                }

                // light
                if (useLight)
                {
                    // for Unseen tiles, finalColor is already black
                    // if color is not almost black, apply lighting
                    const bool isFogged =
                        (finalColor.r == 0.0f && finalColor.g == 0.0f && finalColor.b == 0.0f);

                    if (!isFogged)
                    {
                        const LightLevel level = m_lightGrid->GetLevel(x, y);
                        float factor = 1.0f;
                        switch (level)
                        {
                        case LightLevel::Bright:
                            factor = 1.0f;
                            break;
                        case LightLevel::Dim:
                            factor = m_config.dimLightFactor;
                            break;
                        case LightLevel::Dark:
                            factor = m_config.darkLightFactor;
                            break;
                        default:
                            factor = 1.0f;
                            break;
                        }

                        finalColor = Darken(finalColor, factor);
                    }
                }

                if (m_hasHighlight && x == m_highlightX && y == m_highlightY)
                {
                    const bool hidden =
                        (finalColor.r == 0.0f && finalColor.g == 0.0f && finalColor.b == 0.0f);
                    if (!hidden)
                    {
                        finalColor.r = finalColor.r * 0.35f + 0.95f * 0.65f;
                        finalColor.g = finalColor.g * 0.35f + 0.85f * 0.65f;
                        finalColor.b = finalColor.b * 0.35f + 0.15f * 0.65f;
                    }
                }

                RectF rect;
                if (m_camera)
                {
                    float worldX = 0.0f;
                    float worldY = 0.0f;
                    GridToWorld(*m_camera,
                        static_cast<float>(x),
                        static_cast<float>(y),
                        m_config.tileWidth,
                        m_config.tileHeight,
                        worldX,
                        worldY);
                    RectF worldRect;
                    worldRect.x = worldX;
                    worldRect.y = worldY;
                    worldRect.width = m_config.tileWidth;
                    worldRect.height = (m_camera->projection == ProjectionMode::Isometric)
                        ? m_config.tileHeight * 0.5f
                        : m_config.tileHeight;
                    rect = WorldToScreen(*m_camera, worldRect);
                }
                else
                {
                    rect.x = originX + x * m_config.tileWidth;
                    rect.y = originY + y * m_config.tileHeight;
                    rect.width = m_config.tileWidth;
                    rect.height = m_config.tileHeight;
                }

                m_backend.DrawFilledRect(rect, finalColor);
            }
        }
    }
}