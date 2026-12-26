#include "pch.h"
#include "World/TileMap.h"

#include <stdexcept>

namespace Zorb::World
{
    TileMap::TileMap(int width, int height)
        : m_width(width)
        , m_height(height)
        , m_tiles()
    {
        if (width <= 0 || height <= 0)
        {
            throw std::invalid_argument("TileMap dimensions must be positive");
        }

        m_tiles.resize(static_cast<std::size_t>(width * height));

    }

    bool TileMap::IsInBounds(int x, int y) const noexcept
    {
        return x >= 0 && y >= 0 &&
            x < m_width && y < m_height;
    }

    std::size_t TileMap::Index(int x, int y) const noexcept
    {
        return static_cast<std::size_t>(y * m_width + x);
    }

    const Tile& TileMap::GetTile(int x, int y) const
    {
        if (!IsInBounds(x, y))
        {
            throw std::out_of_range("TileMap::GetTile out of bounds");
        }

        return m_tiles[Index(x, y)];
    }

    Tile& TileMap::GetTile(int x, int y)
    {
        if (!IsInBounds(x, y))
        {
            throw std::out_of_range("TileMap::GetTile out of bounds");
        }

        return m_tiles[Index(x, y)];
    }

    void TileMap::SetTile(int x, int y, TileType type, bool walkable)
    {
        Tile& t = GetTile(x, y);
        t.type = type;
        t.walkable = walkable;
    }

    bool TileMap::IsWalkable(int x, int y) const noexcept
    {
        if (!IsInBounds(x, y))
        {
            return false;
        }

        const Tile& t = m_tiles[Index(x, y)];
        return t.walkable;
    }

    TileMap TileMap::CreateRoom(int width, int height)
    {
        TileMap map(width, height);

        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                const bool isBorder =
                    (x == 0 || y == 0 ||
                        x == width - 1 ||
                        y == height - 1);

                if (isBorder)
                {
                    map.SetTile(x, y, TileType::Wall, false);
                }
                else
                {
                    map.SetTile(x, y, TileType::Empty, true);
                }
            }
        }

        return map;
    }
}