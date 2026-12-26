#include "pch.h"
#include "World/FovGrid.h"

namespace Zorb::World
{
    FovGrid::FovGrid(int width, int height)
        : m_width(width)
        , m_height(height)
        , m_cells()
    {
        if (m_width < 0)  m_width = 0;
        if (m_height < 0) m_height = 0;

        m_cells.resize(static_cast<std::size_t>(m_width * m_height),
            VisibilityState::Unseen);
    }

    bool FovGrid::IsInBounds(int x, int y) const noexcept
    {
        return x >= 0 && y >= 0 && x < m_width && y < m_height;
    }

    std::size_t FovGrid::Index(int x, int y) const noexcept
    {
        return static_cast<std::size_t>(y * m_width + x);
    }

    VisibilityState FovGrid::GetState(int x, int y) const noexcept
    {
        if (!IsInBounds(x, y))
            return VisibilityState::Unseen;

        return m_cells[Index(x, y)];
    }

    void FovGrid::SetState(int x, int y, VisibilityState state) noexcept
    {
        if (!IsInBounds(x, y))
            return;

        m_cells[Index(x, y)] = state;
    }

    void FovGrid::ClearVisible() noexcept
    {
        for (auto& cell : m_cells)
        {
            if (cell == VisibilityState::Visible)
            {
                cell = VisibilityState::Explored;
            }
        }
    }

    bool FovGrid::IsVisible(int x, int y) const noexcept
    {
        return GetState(x, y) == VisibilityState::Visible;
    }

    bool FovGrid::IsExplored(int x, int y) const noexcept
    {
        const auto state = GetState(x, y);
        return state == VisibilityState::Visible ||
            state == VisibilityState::Explored;
    }
}