#include "pch.h"
#include "FovCalculator.h"
#include <algorithm>
#include <cstdlib>

namespace Zorb::Core
{
    FovCalculator::FovCalculator(int width, int height)
        : m_width(width), m_height(height), m_visible()
    {
        if (m_width < 0)  m_width = 0;
        if (m_height < 0) m_height = 0;

        m_visible.assign(static_cast<std::size_t>(m_width * m_height), false);
    }

    bool FovCalculator::IsInBounds(int x, int y) const noexcept
    {
        return x >= 0 && y >= 0 && x < m_width && y < m_height;
    }

    std::size_t FovCalculator::Index(int x, int y) const noexcept
    {
        return static_cast<std::size_t>(y * m_width + x);
    }

    void FovCalculator::Clear() noexcept
    {
        std::fill(m_visible.begin(), m_visible.end(), false);
    }

    bool FovCalculator::IsVisible(int x, int y) const noexcept
    {
        if (!IsInBounds(x, y))
        {
            return false;
        }

        return m_visible[Index(x, y)];
    }

    void FovCalculator::Compute(int originX,
        int originY,
        int radius,
        const IsOpaqueFn& isOpaque)
    {
        Clear();

        if (radius < 0)
            return;

        if (!IsInBounds(originX, originY))
            return;

        const int radiusSq = radius * radius;

        // origin is always visible
        m_visible[Index(originX, originY)] = true;

        for (int y = 0; y < m_height; ++y)
        {
            for (int x = 0; x < m_width; ++x)
            {
                int dx = x - originX;
                int dy = y - originY;
                int distSq = dx * dx + dy * dy;

                if (distSq > radiusSq)
                    continue;

                if (x == originX && y == originY)
                    continue;

                if (HasLineOfSight(originX, originY, x, y, isOpaque))
                {
                    m_visible[Index(x, y)] = true;
                }
            }
        }
    }

    bool FovCalculator::HasLineOfSight(
        int x0,
        int y0,
        int x1,
        int y1,
        const IsOpaqueFn& isOpaque) const
    {
        int x = x0;
        int y = y0;

        int dx = std::abs(x1 - x0);
        int dy = std::abs(y1 - y0);
        int sx = (x0 < x1) ? 1 : -1;
        int sy = (y0 < y1) ? 1 : -1;
        int err = dx - dy;

        while (true)
        {
            // reached target - line is clear
            if (x == x1 && y == y1)
            {
                return true;
            }

            int e2 = 2 * err;

            if (e2 > -dy)
            {
                err -= dy;
                x += sx;
            }

            if (e2 < dx)
            {
                err += dx;
                y += sy;
            }

            if (!IsInBounds(x, y))
            {
                return false;
            }

            // allow the target still be seen,
            // any opaque tile before the target blocks line of sight
            if (x == x1 && y == y1)
            {
                return true;
            }

            if (isOpaque(x, y))
            {
                return false;
            }
        }
    }
}