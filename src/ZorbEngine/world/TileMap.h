#pragma once
#include <vector>
#include <cstddef>

namespace Zorb::World
{
    enum class TileType
    {
        Empty,
        Wall,
        Door
    };

    struct Tile
    {
        TileType type = TileType::Empty;
        bool     walkable = true;
    };

    class TileMap
    {
    public:
        TileMap(int width, int height);

        int GetWidth() const noexcept { return m_width; }
        int GetHeight() const noexcept { return m_height; }

        // checking for out-of-bounds violations
        bool IsInBounds(int x, int y) const noexcept;

        // access to tile without checking boundaries that the caller checked IsInBounds himself
        const Tile& GetTile(int x, int y) const;
        Tile& GetTile(int x, int y);

        // installing tile by coords
        void SetTile(int x, int y, TileType type, bool walkable);

        // is it possible to walk on this cell out-of-bounds = false
        bool IsWalkable(int x, int y) const noexcept;

        // simplest room generator along the perimeter of the wall
        // there is empty space inside passable
        static TileMap CreateRoom(int width, int height);

    private:
        int m_width = 0;
        int m_height = 0;

        std::vector<Tile> m_tiles;

        std::size_t Index(int x, int y) const noexcept;
    };
}