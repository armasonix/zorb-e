#include "pch.h"
#include "DebugOverlayRenderer.h"

namespace Zorb::Render
{
    using Zorb::Core::DebugOverlayState;
    using Zorb::Core::DebugOverlaySection;

    DebugOverlayRenderer::DebugOverlayRenderer(IRenderBackend& backend,
        float originX,
        float originY,
        float lineHeight) noexcept
        : m_backend(backend)
        , m_originX(originX)
        , m_originY(originY)
        , m_lineHeight(lineHeight)
    {
    }

    void DebugOverlayRenderer::Render(const DebugOverlayState& state)
    {
        if (!state.IsVisible())
            return;

        const auto& sections = state.GetSections();
        if (sections.empty())
            return;

        const Color titleColor = Color::White();
        const Color lineColor{ 0.8f, 0.8f, 0.8f, 1.0f };

        float curX = m_originX;
        float curY = m_originY;
        const float maxY = m_originY + m_maxHeight;
        const float sectionGap = m_lineHeight * 0.5f;
        const float lineIndent = 16.0f;

        auto wrapIfNeeded = [&](float upcomingHeight)
            {
                if (curY + upcomingHeight > maxY)
                {
                    // carry to the next column
                    curX += m_columnWidth;
                    curY = m_originY;
                }
            };

        for (std::size_t i = 0; i < sections.size(); ++i)
        {
            const DebugOverlaySection& section = sections[i];

            // section header
            if (!section.title.empty())
            {
                wrapIfNeeded(m_lineHeight);
                m_backend.DrawText(section.title, curX, curY, titleColor);
                curY += m_lineHeight;
            }

            // section lines
            const float lineX = curX + lineIndent;
            for (const std::string& line : section.lines)
            {
                wrapIfNeeded(m_lineHeight);
                m_backend.DrawText(line, lineX, curY, lineColor);
                curY += m_lineHeight;
            }

            // divider
            if (i + 1 < sections.size())
            {
                wrapIfNeeded(sectionGap);
                curY += sectionGap;
            }
        }
    }
}
