#pragma once
#include <vector>

namespace Zorb::World
{
    // visibility state for tile in dungeon
    enum class VisibilityState
    {
        Unseen,   // never seen
        Explored, // seen at least once but not currently visible
        Visible   // currently in field of view
    };

    //  2D grid storing per-tile VisibilityState
    class FovGrid
    {
    public:
        FovGrid(int width, int height);

        [[nodiscard]] int GetWidth() const noexcept { return m_width; }
        [[nodiscard]] int GetHeight() const noexcept { return m_height; }

        // bounds check helper
        [[nodiscard]] bool IsInBounds(int x, int y) const noexcept;

        // returns state for tile x, y
        // for out-of-bounds coords returns VisibilityState::Unseen
        [[nodiscard]] VisibilityState GetState(int x, int y) const noexcept;

        // sets state for tile x, y out-of-bounds calls are ignored
        void SetState(int x, int y, VisibilityState state) noexcept;

        // clears current Visible flags
        // Visible -> Explored
        // Explored -> stays Explored
        // Unseen -> stays Unseen
        void ClearVisible() noexcept;

        // helpers for FOV systems / renderers

        // current visibility for this frame
        [[nodiscard]] bool IsVisible(int x, int y) const noexcept;

        // tile has been seen at least once Visible or Explored
        [[nodiscard]] bool IsExplored(int x, int y) const noexcept;

    private:
        int m_width = 0;
        int m_height = 0;
        std::vector<VisibilityState> m_cells;

        [[nodiscard]] std::size_t Index(int x, int y) const noexcept;
    };
}