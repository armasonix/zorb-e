#pragma once
#include "RenderBackend.h"
#include "Camera2D.h"
#include "World/TileMap.h"
#include "World/FovGrid.h"
#include "World/LightLevelGrid.h" 

namespace Zorb::Render
{
    // tile rendering settings
    struct TileRenderConfig
    {
        float tileWidth = 32.0f;
        float tileHeight = 32.0f;
        Color wallColor = Color::Red();
        Color floorColor = Color::Green();

        // how much to darken tiles for Dim / Dark light levels
        float dimLightFactor = 0.7f;
        float darkLightFactor = 0.4f;
    };

    // tilemap renderer with abstract IRenderBackend
    class TileMapRenderer
    {
    public:
        TileMapRenderer(IRenderBackend& backend, const TileRenderConfig& config);

        // optionally enable FOV grid if nullptr, render as before
        void SetFovGrid(const Zorb::World::FovGrid* fov) noexcept
        {
            m_fovGrid = fov;
        }

        // optionally enable LightLevel grid if nullptr, render without light-level modulation
        void SetLightGrid(const Zorb::World::LightLevelGrid* lightGrid) noexcept
        {
            m_lightGrid = lightGrid;
        }

        void SetCamera(const Camera2D* camera) noexcept
        {
            m_camera = camera;
        }

        void SetHighlightCell(int x, int y, bool enabled) noexcept
        {
            m_highlightX = x;
            m_highlightY = y;
            m_hasHighlight = enabled;
        }

        void Render(const Zorb::World::TileMap& map,
            float originX,
            float originY);

    private:
        IRenderBackend& m_backend;
        TileRenderConfig m_config;
        const Zorb::World::FovGrid* m_fovGrid = nullptr;
        const Zorb::World::LightLevelGrid* m_lightGrid = nullptr;
        const Camera2D* m_camera = nullptr;
        int m_highlightX = 0;
        int m_highlightY = 0;
        bool m_hasHighlight = false;
    };
}