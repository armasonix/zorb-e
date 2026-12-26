#pragma once
#include "RenderBackend.h"
#include "core/DebugOverlay.h"

namespace Zorb::Render
{
    // renderer DebugOverlayState
    // listen sections/lines from Core::DebugOverlayState
    // draws headers and lines with IRenderBackend::DrawText
    // takes into account origin line height and small indentation for section lines
    class DebugOverlayRenderer
    {
    public:
        DebugOverlayRenderer(IRenderBackend& backend,
            float originX = 8.0f,
            float originY = 8.0f,
            float lineHeight = 16.0f) noexcept;

        // renders overlay. If state.IsVisible() == false it does nothing
        void Render(const Zorb::Core::DebugOverlayState& state);

        void SetOrigin(float x, float y) noexcept
        {
            m_originX = x;
            m_originY = y;
        }

        void SetLineHeight(float h) noexcept
        {
            m_lineHeight = h;
        }

        // multi-column layout fixed column width and max vertical span
        void SetLayout(float columnWidth, float maxHeight) noexcept
        {
            m_columnWidth = columnWidth;
            m_maxHeight = maxHeight;
        }

    private:
        IRenderBackend& m_backend;
        float           m_originX;
        float           m_originY;
        float           m_lineHeight;
        float           m_columnWidth = 220.0f;
        float           m_maxHeight = 400.0f;
    };
}