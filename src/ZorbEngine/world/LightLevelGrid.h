#pragma once
#include <vector>

namespace Zorb::World
{
    // coarse light level per tile used by AI perception and later stealth
    enum class LightLevel
    {
        Dark,   // strongly reduced detection radius
        Dim,    // moderately reduced detection radius
        Bright  // full detection radius
    };

    // 2D grid storing per-tile LightLevel similar to FovGrid
    class LightLevelGrid
    {
    public:
        LightLevelGrid(int width, int height);

        [[nodiscard]] int GetWidth() const noexcept { return m_width; }
        [[nodiscard]] int GetHeight() const noexcept { return m_height; }

        [[nodiscard]] bool IsInBounds(int x, int y) const noexcept;

        // returns light level at x, y out-of-bounds is treated as Bright neutral 
        [[nodiscard]] LightLevel GetLevel(int x, int y) const noexcept;

        // sets light level at x, y out-of-bounds calls are ignored
        void SetLevel(int x, int y, LightLevel level) noexcept;

    private:
        int m_width = 0;
        int m_height = 0;
        std::vector<LightLevel> m_cells;

        [[nodiscard]] std::size_t Index(int x, int y) const noexcept;
    };
}