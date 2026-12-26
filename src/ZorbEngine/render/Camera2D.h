#pragma once

#include "RenderBackend.h"

namespace Zorb::Render
{
    enum class ProjectionMode
    {
        TopDown,
        Isometric
    };

    // 2D camera
	// x, y - position of camera in world coordinates top-left corner of the viewport
	// viewportWidth / viewportHeight size of viewport in world units
    struct Camera2D
    {
        float x = 0.0f;
        float y = 0.0f;

        float viewportWidth = 0.0f;
        float viewportHeight = 0.0f;
        ProjectionMode projection = ProjectionMode::TopDown;
    };

    inline void GridToWorldTopDown(float gridX,
        float gridY,
        float tileWidth,
        float tileHeight,
        float& outWorldX,
        float& outWorldY) noexcept
    {
        outWorldX = gridX * tileWidth;
        outWorldY = gridY * tileHeight;
    }

    inline void GridToWorldIsometric(float gridX,
        float gridY,
        float tileWidth,
        float tileHeight,
        float& outWorldX,
        float& outWorldY) noexcept
    {
        const float halfW = tileWidth * 0.5f;
        const float quarterH = tileHeight * 0.25f;
        outWorldX = (gridX - gridY) * halfW;
        outWorldY = (gridX + gridY) * quarterH;
    }

    inline void GridToWorld(const Camera2D& cam,
        float gridX,
        float gridY,
        float tileWidth,
        float tileHeight,
        float& outWorldX,
        float& outWorldY) noexcept
    {
        if (cam.projection == ProjectionMode::Isometric)
        {
            GridToWorldIsometric(gridX, gridY, tileWidth, tileHeight, outWorldX, outWorldY);
        }
        else
        {
            GridToWorldTopDown(gridX, gridY, tileWidth, tileHeight, outWorldX, outWorldY);
        }
    }

	// converts world rectangle to screen rectangle based on camera position
    inline RectF WorldToScreen(const Camera2D& cam, const RectF& worldRect)
    {
        RectF r;
        r.x = worldRect.x - cam.x;
        r.y = worldRect.y - cam.y;
        r.width = worldRect.width;
        r.height = worldRect.height;
        return r;
    }

	// reverses screen rectangle to world rectangle based on camera position
    inline RectF ScreenToWorld(const Camera2D& cam, const RectF& screenRect)
    {
        RectF r;
        r.x = screenRect.x + cam.x;
        r.y = screenRect.y + cam.y;
        r.width = screenRect.width;
        r.height = screenRect.height;
        return r;
    }
}