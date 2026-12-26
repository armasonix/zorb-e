#include "pch.h"
#include "World/DungeonLayout.h"
#include <stdexcept>
#include <algorithm>

namespace Zorb::World
{
    DungeonLayout::DungeonLayout(int width, int height)
        : m_width(width)
        , m_height(height)
    {
        if (width <= 0 || height <= 0)
        {
            throw std::invalid_argument("DungeonLayout size must be positive");
        }
    }

    Room* DungeonLayout::GetRoomById(RoomId id) noexcept
    {
        for (auto& room : m_rooms)
        {
            if (room.id == id)
                return &room;
        }
        return nullptr;
    }

    const Room* DungeonLayout::GetRoomById(RoomId id) const noexcept
    {
        for (const auto& room : m_rooms)
        {
            if (room.id == id)
                return &room;
        }
        return nullptr;
    }

    bool DungeonLayout::HasRoom(RoomId id) const noexcept
    {
        return GetRoomById(id) != nullptr;
    }

    Room& DungeonLayout::AddRoom(const Room& room)
    {
        m_rooms.push_back(room);
        return m_rooms.back();
    }

    void DungeonLayout::AddCorridor(RoomId a, RoomId b)
    {
        CorridorConnection c;
        c.a = a;
        c.b = b;
        m_corridors.push_back(c);
    }

    std::vector<RoomId> DungeonLayout::GetNeighbors(RoomId id) const
    {
        std::vector<RoomId> result;

        for (const auto& c : m_corridors)
        {
            if (c.a == id)
            {
                if (std::find(result.begin(), result.end(), c.b) == result.end())
                {
                    result.push_back(c.b);
                }
            }
            else if (c.b == id)
            {
                if (std::find(result.begin(), result.end(), c.a) == result.end())
                {
                    result.push_back(c.a);
                }
            }
        }

        return result;
    }
}