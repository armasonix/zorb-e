#pragma once
#include <functional>
#include <vector>
#include <cstddef>

namespace Zorb::Core
{
    // utility for computing field-of-view on a rectangular grid.
    // works like callback, tile opaque or not
    class FovCalculator
    {
    public:
        using IsOpaqueFn = std::function<bool(int x, int y)>;

        // constructs FOV grid with the given size
        // negative sizes clamped to 0.
        FovCalculator(int width, int height);

        int GetWidth() const noexcept { return m_width; }
        int GetHeight() const noexcept { return m_height; }

        // bounds check helper.
        bool IsInBounds(int x, int y) const noexcept;

        // recomputes visibility:
        // - originX/originY: source tile
        // - radius: inclusive euclidean radius
        // - isOpaque: callback that returns true if tile blocks line of sight
        // result is stored in the internal visibility buffer
        // accessible via IsVisible().
        void Compute(int originX,
            int originY,
            int radius,
            const IsOpaqueFn& isOpaque);

        // returns tile (x,y) is currently visible after last Compute()
        // out-of-bounds -> false
        bool IsVisible(int x, int y) const noexcept;

        // clears all visibility to not visible
        void Clear() noexcept;

    private:
        int m_width = 0;
        int m_height = 0;
        std::vector<bool> m_visible;

        std::size_t Index(int x, int y) const noexcept;

        // line-of-sight check between (x0,y0) and (x1,y1) (bresenham line)
        // - cells between origin and target must not be opaque
        bool HasLineOfSight(int x0,
            int y0,
            int x1,
            int y1,
            const IsOpaqueFn& isOpaque) const;
    };
}