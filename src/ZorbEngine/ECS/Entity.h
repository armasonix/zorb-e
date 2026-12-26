#pragma once
#include <cstdint>
#include <vector>
#include <limits>

namespace Zorb::ECS
{
    using EntityIndex = std::uint32_t;
    using EntityGeneration = std::uint32_t;

    struct EntityId
    {
        EntityIndex      index = 0;
        EntityGeneration generation = 0;

        bool operator==(const EntityId& other) const = default;
        bool operator!=(const EntityId& other) const = default;
        bool operator<(const EntityId& other) const noexcept
        {
            if (index != other.index)
                return index < other.index;
            return generation < other.generation;
        }
    };

    inline constexpr EntityIndex kInvalidEntityIndex =
        std::numeric_limits<EntityIndex>::max();
    inline constexpr EntityGeneration kInvalidEntityGeneration =
        std::numeric_limits<EntityGeneration>::max();
    inline constexpr EntityId kInvalidEntityId{ kInvalidEntityIndex, kInvalidEntityGeneration };

    inline constexpr bool IsValidEntityId(EntityId id) noexcept
    {
        return id != kInvalidEntityId;
    }

    class EntityManager
    {
    public:
        EntityManager() = default;
        EntityManager(const EntityManager&) = delete;
        EntityManager& operator=(const EntityManager&) = delete;
        EntityManager(EntityManager&&) = default;
        EntityManager& operator=(EntityManager&&) = default;

		// creates new entity and returns id
        [[nodiscard]] EntityId CreateEntity();

		// marks the entity as destroyed
        // safe to call again on a dead entity
        void DestroyEntity(EntityId id);

		// is the entity alive?
        [[nodiscard]] bool IsAlive(EntityId id) const;

		// number of alive entities
        [[nodiscard]] std::size_t GetAliveCount() const noexcept { return m_aliveCount; }

		// complete manager cleanup all entities are destroyed
        void Reset();

        // iterate over all alive entities and invoke callback with EntityId
        template <typename Fn>
        void ForEachAlive(Fn&& fn) const
        {
            const std::size_t count = m_generations.size();
            for (EntityIndex i = 0; i < count; ++i)
            {
                EntityId id;
                id.index = i;
                id.generation = m_generations[i];

                if (IsAlive(id))
                {
                    fn(id);
                }
            }
        }

    private:
        std::vector<EntityGeneration> m_generations;
        std::vector<EntityIndex>      m_freeIndices;
        std::size_t                   m_aliveCount = 0;

        [[nodiscard]] bool IsValidIndex(EntityIndex index) const noexcept;
    };
}