#include "pch.h"
#include "LightLevelGrid.h"

namespace Zorb::World
{
    LightLevelGrid::LightLevelGrid(int width, int height)
        : m_width(width)
        , m_height(height)
        , m_cells()
    {
        if (m_width < 0) m_width = 0;
        if (m_height < 0) m_height = 0;

        m_cells.resize(static_cast<std::size_t>(m_width * m_height),
            LightLevel::Bright);
    }

    bool LightLevelGrid::IsInBounds(int x, int y) const noexcept
    {
        return x >= 0 && y >= 0 && x < m_width && y < m_height;
    }

    std::size_t LightLevelGrid::Index(int x, int y) const noexcept
    {
        return static_cast<std::size_t>(y * m_width + x);
    }

    LightLevel LightLevelGrid::GetLevel(int x, int y) const noexcept
    {
        if (!IsInBounds(x, y))
            return LightLevel::Bright;

        return m_cells[Index(x, y)];
    }

    void LightLevelGrid::SetLevel(int x, int y, LightLevel level) noexcept
    {
        if (!IsInBounds(x, y))
            return;

        m_cells[Index(x, y)] = level;
    }
}