#pragma once
#include "Entity.h"
#include <cstddef>
#include <memory>

#include <utility>
#include <vector>

namespace Zorb::ECS
{
    using ComponentTypeId = std::size_t;

    namespace Detail
    {
        inline ComponentTypeId GetNextComponentTypeId()
        {
            static ComponentTypeId lastId = 0;
            return lastId++;
        }

        template <typename T>
        ComponentTypeId GetComponentTypeId()
        {
            static ComponentTypeId id = GetNextComponentTypeId();
            return id;
        }
    }

    struct IComponentPool
    {
        virtual ~IComponentPool() = default;
        virtual void Remove(EntityId id) = 0;
    };

    class Registry
    {
    public:
        Registry() = default;
        Registry(const Registry&) = delete;
        Registry& operator=(const Registry&) = delete;
        Registry(Registry&&) = default;
        Registry& operator=(Registry&&) = default;

        // create entities proxy to EntityManager
        [[nodiscard]] EntityId CreateEntity()
        {
            return m_entities.CreateEntity();
        }

		// destroy entity and its components
        void DestroyEntity(EntityId id);

        EntityManager& GetEntityManager() noexcept
        {
            return m_entities;
        }

        const EntityManager& GetEntityManager() const noexcept
        {
            return m_entities;
        }

        template <typename T, typename... Args>
        T& AddComponent(EntityId id, Args&&... args);

        template <typename T>
        void RemoveComponent(EntityId id);

        template <typename T>
        [[nodiscard]] bool HasComponent(EntityId id) const;

        template <typename T>
        [[nodiscard]] T* GetComponent(EntityId id);

        template <typename T>
        [[nodiscard]] const T* GetComponent(EntityId id) const;

        // iterate over all alive entities that have given Components
        // callback is called as fn(EntityId, Components&...)
        template <typename... Components, typename Fn>
        void ForEach(Fn&& fn);

        template <typename... Components, typename Fn>
        void ForEach(Fn&& fn) const;

    private:
        EntityManager m_entities;
        std::vector<std::unique_ptr<IComponentPool>> m_pools;

        template <typename T>
        class ComponentPool;

        template <typename T>
        ComponentPool<T>* GetOrCreatePool();

        template <typename T>
        ComponentPool<T>* GetPool();

        template <typename T>
        const ComponentPool<T>* GetPool() const;
    };

	// implementation ComponentPool

    template <typename T>
    class Registry::ComponentPool final : public IComponentPool
    {
    public:
        void Remove(EntityId id) override
        {
            if (id.index >= m_slots.size())
                return;

            auto& slot = m_slots[id.index];
            if (!slot.occupied || slot.generation != id.generation)
                return;

            slot.occupied = false;
        }

        template <typename... Args>
        T& Emplace(EntityId id, Args&&... args)
        {
            EnsureCapacity(id.index);

            auto& slot = m_slots[id.index];
            slot.generation = id.generation;
            slot.occupied = true;
            slot.value = T(std::forward<Args>(args)...);

            return slot.value;
        }

        bool Has(EntityId id) const
        {
            if (id.index >= m_slots.size())
                return false;

            const auto& slot = m_slots[id.index];
            return slot.occupied && slot.generation == id.generation;
        }

        T* Get(EntityId id)
        {
            if (!Has(id))
                return nullptr;

            return &m_slots[id.index].value;
        }

        const T* Get(EntityId id) const
        {
            if (!Has(id))
                return nullptr;

            return &m_slots[id.index].value;
        }

    private:
        struct Slot
        {
            EntityGeneration generation = 0;
            bool             occupied = false;
            T                value{};
        };

        std::vector<Slot> m_slots;

        void EnsureCapacity(EntityIndex index)
        {
            if (index >= m_slots.size())
            {
                m_slots.resize(index + 1);
            }
        }
    };

	// implementation Registry methods

    inline void Registry::DestroyEntity(EntityId id)
    {
        if (!m_entities.IsAlive(id))
            return;

        m_entities.DestroyEntity(id);

		// cleanup components
        for (auto& pool : m_pools)
        {
            if (pool)
            {
                pool->Remove(id);
            }
        }
    }

    template <typename T>
    typename Registry::ComponentPool<T>* Registry::GetOrCreatePool()
    {
        const ComponentTypeId typeId = Detail::GetComponentTypeId<T>();

        if (typeId >= m_pools.size())
        {
            m_pools.resize(typeId + 1);
        }

        auto& slot = m_pools[typeId];
        if (!slot)
        {
            auto pool = std::make_unique<ComponentPool<T>>();
            slot = std::move(pool);
        }

        return static_cast<ComponentPool<T>*>(slot.get());
    }

    template <typename T>
    typename Registry::ComponentPool<T>* Registry::GetPool()
    {
        const ComponentTypeId typeId = Detail::GetComponentTypeId<T>();

        if (typeId >= m_pools.size())
            return nullptr;

        auto& slot = m_pools[typeId];
        if (!slot)
            return nullptr;

        return static_cast<ComponentPool<T>*>(slot.get());
    }

    template <typename T>
    const typename Registry::ComponentPool<T>* Registry::GetPool() const
    {
        const ComponentTypeId typeId = Detail::GetComponentTypeId<T>();

        if (typeId >= m_pools.size())
            return nullptr;

        auto const& slot = m_pools[typeId];
        if (!slot)
            return nullptr;

        return static_cast<const ComponentPool<T>*>(slot.get());
    }

    template <typename T, typename... Args>
    T& Registry::AddComponent(EntityId id, Args&&... args)
    {
        auto* pool = GetOrCreatePool<T>();
        return pool->Emplace(id, std::forward<Args>(args)...);
    }

    template <typename T>
    void Registry::RemoveComponent(EntityId id)
    {
        auto* pool = GetPool<T>();
        if (!pool)
            return;

        pool->Remove(id);
    }

    template <typename T>
    bool Registry::HasComponent(EntityId id) const
    {
        auto* pool = GetPool<T>();
        if (!pool)
            return false;

        return pool->Has(id);
    }

    template <typename T>
    T* Registry::GetComponent(EntityId id)
    {
        auto* pool = GetPool<T>();
        if (!pool)
            return nullptr;

        return pool->Get(id);
    }

    template <typename T>
    const T* Registry::GetComponent(EntityId id) const
    {
        auto* pool = GetPool<T>();
        if (!pool)
            return nullptr;

        return pool->Get(id);
    }

    template <typename... Components, typename Fn>
    void Registry::ForEach(Fn&& fn)
    {
        m_entities.ForEachAlive(
            [this, &fn](EntityId id)
            {
                // check availability of all required component
                if ((HasComponent<Components>(id) && ...))
                {
                    fn(id, *GetComponent<Components>(id)...);
                }
            });
    }

    template <typename... Components, typename Fn>
    void Registry::ForEach(Fn&& fn) const
    {
        m_entities.ForEachAlive(
            [this, &fn](EntityId id)
            {
                if ((HasComponent<Components>(id) && ...))
                {
                    fn(id, *GetComponent<Components>(id)...);
                }
            });
    }
}