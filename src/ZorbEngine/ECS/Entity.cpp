#include "pch.h"
#include "ECS/Entity.h"
#include <limits>

namespace Zorb::ECS
{
    namespace
    {
        constexpr EntityIndex INVALID_INDEX = std::numeric_limits<EntityIndex>::max();
    }

    bool EntityManager::IsValidIndex(EntityIndex index) const noexcept
    {
        return index < m_generations.size();
    }

    EntityId EntityManager::CreateEntity()
    {
        EntityIndex index;

        if (!m_freeIndices.empty())
        {
            index = m_freeIndices.back();
            m_freeIndices.pop_back();
        }
        else
        {
            index = static_cast<EntityIndex>(m_generations.size());
			m_generations.push_back(0); // initialize generation
        }

        EntityId id;
        id.index = index;
        id.generation = m_generations[index];

        ++m_aliveCount;
        return id;
    }

    void EntityManager::DestroyEntity(EntityId id)
    {
        if (!IsValidIndex(id.index))
            return;

        EntityGeneration& gen = m_generations[id.index];

		// if generations not match, entity is already dead
        if (gen != id.generation)
            return;

		// mark entity as dead by bumping generation
        ++gen;

        if (m_aliveCount > 0)
        {
            --m_aliveCount;
        }

		// return index to free pool
        m_freeIndices.push_back(id.index);
    }

    bool EntityManager::IsAlive(EntityId id) const
    {
        if (!IsValidIndex(id.index))
            return false;

        return m_generations[id.index] == id.generation;
    }

    void EntityManager::Reset()
    {
        m_generations.clear();
        m_freeIndices.clear();
        m_aliveCount = 0;
    }
}