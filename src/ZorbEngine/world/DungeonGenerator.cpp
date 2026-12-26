#include "pch.h"
#include "DungeonGenerator.h"
#include "TileMap.h"
#include <algorithm>
#include <stdexcept>
#include <vector>

namespace Zorb::World
{
    namespace
    {
        void CarveFloor(TileMap& map, int x, int y)
        {
            if (!map.IsInBounds(x, y))
                return;

            map.SetTile(x, y, TileType::Empty, true);
        }

        void CarveWide(TileMap& map, int x, int y)
        {
            for (int dy = -1; dy <= 1; ++dy)
            {
                for (int dx = -1; dx <= 1; ++dx)
                {
                    CarveFloor(map, x + dx, y + dy);
                }
            }
        }

        bool RoomsOverlap(const Room& a, const Room& b, int pad) noexcept
        {
            return a.x < b.x + b.width + pad
                && b.x < a.x + a.width + pad
                && a.y < b.y + b.height + pad
                && b.y < a.y + a.height + pad;
        }
    }

    DungeonGenerator::DungeonGenerator(DungeonGeneratorConfig config)
        : m_config(config)
    {}

    DungeonLayout DungeonGenerator::Generate(int width, int height, std::uint32_t seed)
    {
        if (width <= 0 || height <= 0)
        {
            throw std::invalid_argument("DungeonGenerator::Generate: width/height must be positive");
        }

        if (!m_config.IsValid())
        {
            throw std::invalid_argument("DungeonGeneratorConfig is invalid");
        }

        DungeonLayout layout(width, height);

        std::uint32_t mix = (seed == 0u) ? 1u : seed;
        auto next = [&mix]() -> std::uint32_t
            {
                mix = mix * 1664525u + 1013904223u;
                return mix;
            };

        const int border = m_config.borderMargin;
        int roomsCount = std::max(m_config.minRooms, 1);
        const int roomSpan = m_config.maxRooms - m_config.minRooms;
        if (roomSpan > 0)
        {
            roomsCount += static_cast<int>(next() % static_cast<std::uint32_t>(roomSpan + 1));
        }

        const int innerW = width - 2 * border;
        const int innerH = height - 2 * border;
        const int minSide = std::max(3, std::min(m_config.minRoomSize, std::min(innerW, innerH)));
        const int maxSideW = std::max(minSide, std::min(m_config.maxRoomSize, innerW));
        const int maxSideH = std::max(minSide, std::min(m_config.maxRoomSize, innerH));

        std::vector<Room> rooms;
        rooms.reserve(static_cast<std::size_t>(roomsCount));

        for (int i = 0; i < roomsCount; ++i)
        {
            bool placed = false;
            for (int attempt = 0; attempt < 48; ++attempt)
            {
                const int spanW = maxSideW - minSide;
                const int spanH = maxSideH - minSide;
                int rw = minSide;
                int rh = minSide;
                if (spanW > 0)
                    rw += static_cast<int>(next() % static_cast<std::uint32_t>(spanW + 1));
                if (spanH > 0)
                    rh += static_cast<int>(next() % static_cast<std::uint32_t>(spanH + 1));

                const int xRange = innerW - rw;
                const int yRange = innerH - rh;
                if (xRange < 0 || yRange < 0)
                    continue;

                Room candidate{};
                candidate.x = border + static_cast<int>(next() % static_cast<std::uint32_t>(xRange + 1));
                candidate.y = border + static_cast<int>(next() % static_cast<std::uint32_t>(yRange + 1));
                candidate.width = rw;
                candidate.height = rh;

                bool blocked = false;
                for (const Room& existing : rooms)
                {
                    if (RoomsOverlap(candidate, existing, 2))
                    {
                        blocked = true;
                        break;
                    }
                }
                if (blocked)
                    continue;

                candidate.id = static_cast<RoomId>(rooms.size());
                candidate.type = RoomType::Combat;
                rooms.push_back(candidate);
                placed = true;
                break;
            }
            if (!placed)
                break;
        }

        if (rooms.size() < 2 && innerW >= 6 && innerH >= 4)
        {
            rooms.clear();
            const int rw = std::min(maxSideW, std::max(minSide, innerW / 3));
            const int rh = std::min(maxSideH, std::max(minSide, innerH / 2));
            Room start{};
            start.id = 0;
            start.x = border;
            start.y = border;
            start.width = rw;
            start.height = rh;
            start.type = RoomType::Start;
            Room exitRoom{};
            exitRoom.id = 1;
            exitRoom.width = rw;
            exitRoom.height = rh;
            exitRoom.x = width - border - rw;
            exitRoom.y = height - border - rh;
            exitRoom.type = RoomType::Exit;
            if (!RoomsOverlap(start, exitRoom, 1))
            {
                rooms.push_back(start);
                rooms.push_back(exitRoom);
            }
        }

        if (!rooms.empty())
        {
            rooms.front().type = RoomType::Start;
            rooms.back().type = RoomType::Exit;
        }

        // copy rooms into layout
        for (const Room& r : rooms)
        {
            layout.AddRoom(r);
        }

        // chain plus one or two extra links plan is not single snake
        if (rooms.size() >= 2)
        {
            for (std::size_t i = 1; i < rooms.size(); ++i)
            {
                layout.AddCorridor(rooms[i - 1].id, rooms[i].id);
            }

            const int extras = rooms.size() >= 6 ? 2 : (rooms.size() >= 4 ? 1 : 0);
            for (int extra = 0; extra < extras; ++extra)
            {
                const RoomId a = static_cast<RoomId>(next() % rooms.size());
                const RoomId b = static_cast<RoomId>(next() % rooms.size());
                if (a == b)
                    continue;
                bool exists = false;
                for (const auto& corridor : layout.GetCorridors())
                {
                    if ((corridor.a == a && corridor.b == b) || (corridor.a == b && corridor.b == a))
                    {
                        exists = true;
                        break;
                    }
                }
                if (!exists)
                    layout.AddCorridor(a, b);
            }
        }

        return layout;
    }

    TileMap BuildTileMapFromLayout(const DungeonLayout& layout)
    {
        const int width = layout.GetWidth();
        const int height = layout.GetHeight();

        TileMap map(width, height);

        // first fill everything with walls
        for (int y = 0; y < height; ++y)
        {
            for (int x = 0; x < width; ++x)
            {
                map.SetTile(x, y, TileType::Wall, false);
            }
        }

        // cut out rooms
        for (const Room& r : layout.GetRooms())
        {
            for (int y = r.y; y < r.y + r.height; ++y)
            {
                for (int x = r.x; x < r.x + r.width; ++x)
                {
                    CarveFloor(map, x, y);
                }
            }
        }

        // cut out corridors in form of L-shaped paths between centers of the rooms
        for (const auto& c : layout.GetCorridors())
        {
            const Room* a = layout.GetRoomById(c.a);
            const Room* b = layout.GetRoomById(c.b);

            if (!a || !b)
                continue;

            int ax = a->x + a->width / 2;
            int ay = a->y + a->height / 2;
            int bx = b->x + b->width / 2;
            int by = b->y + b->height / 2;

            int x = ax;
            int y = ay;

            CarveWide(map, x, y);

            int stepX = (bx > ax) ? 1 : (bx < ax ? -1 : 0);
            while (x != bx)
            {
                x += stepX;
                CarveWide(map, x, y);
            }

            int stepY = (by > ay) ? 1 : (by < ay ? -1 : 0);
            while (y != by)
            {
                y += stepY;
                CarveWide(map, x, y);
            }
        }

        return map;
    }

    TileMap GenerateDungeon(int width, int height)
    {
        DungeonGeneratorConfig cfg{};
        DungeonGenerator       generator(cfg);

        // while seed is fixed = 0 it can be parameterized later
        DungeonLayout layout = generator.Generate(width, height, 0u);

        return BuildTileMapFromLayout(layout);
    }
}