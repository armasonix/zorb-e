#pragma once
#include <vector>
#include <string>

namespace Zorb::World
{
    using RoomId = int;

    // type of room in dungeon graph
    enum class RoomType
    {
        Normal,
        Start,
        Exit,
        Special,
        Combat
    };

    // rectangular room in tile coords with metadata
    struct Room
    {
        RoomId   id = 0;

        // bounds in tile grid top-left corner + size in tiles
        int x = 0;
        int y = 0;
        int width = 0;
        int height = 0;

        RoomType type = RoomType::Normal;

        // coarse difficulty / loot indicators for later balancing
        int dangerTier = 0;
        int lootTier = 0;

        // generic tags cold, damp, boss, hub
        std::vector<std::string> tags;

        bool operator==(const Room& other) const = default;
    };

    // undirected corridor connection between two rooms
    struct CorridorConnection
    {
        RoomId a = 0;
        RoomId b = 0;

        bool operator==(const CorridorConnection& other) const = default;
    };

    // high-level dungeon description rooms + corridor graph + global size
    class DungeonLayout
    {
    public:
        // constructs layout with given bounding size in tiles
        // width/height must be positive
        DungeonLayout(int width, int height);

        [[nodiscard]] int GetWidth() const noexcept { return m_width; }
        [[nodiscard]] int GetHeight() const noexcept { return m_height; }

        [[nodiscard]] const std::vector<Room>& GetRooms() const noexcept { return m_rooms; }
        [[nodiscard]] const std::vector<CorridorConnection>& GetCorridors() const noexcept
        {
            return m_corridors;
        }

        // returns mutable room pointer for given id, or nullptr if not found
        [[nodiscard]] Room* GetRoomById(RoomId id) noexcept;

        // const overload
        [[nodiscard]] const Room* GetRoomById(RoomId id) const noexcept;

        // whether room with given id exists
        [[nodiscard]] bool HasRoom(RoomId id) const noexcept;

        // appends a room to the layout and returns reference to the stored copy
        Room& AddRoom(const Room& room);

        // appends an undirected corridor between two rooms
        void AddCorridor(RoomId a, RoomId b);

        // returns neighboring room id connected by least one corridor
        // duplicates are removed
        [[nodiscard]] std::vector<RoomId> GetNeighbors(RoomId id) const;

    private:
        int m_width = 0;
        int m_height = 0;

        std::vector<Room>               m_rooms;
        std::vector<CorridorConnection> m_corridors;
    };
}