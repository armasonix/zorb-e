#include "pch.h"
#include "PickupSystem.h"
#include <cmath>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        inline int ToTileCoord(float v) noexcept
        {
            // same logic as in CollisionSystem / VisibilitySystem
            return static_cast<int>(std::floor(v + 0.5f));
        }

        bool IsOnSameTile(const Position& a, const Position& b) noexcept
        {
            return ToTileCoord(a.x) == ToTileCoord(b.x)
                && ToTileCoord(a.y) == ToTileCoord(b.y);
        }
    }

    void PickupSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        auto* inventory = registry.GetComponent<Inventory>(m_player);

        if (!playerPos || !playerTag || !inventory)
            return;

        for (EntityId itemId : m_items)
        {
            auto* itemPos = registry.GetComponent<Position>(itemId);
            auto* item = registry.GetComponent<Item>(itemId);
            auto* groundTag = registry.GetComponent<GroundItemTag>(itemId);

            if (!itemPos || !item || !groundTag)
                continue;

            if (!IsOnSameTile(*playerPos, *itemPos))
                continue;

            bool stored = false;

            if (m_raidLoadout)
            {
                if (TryEquipCarriedGear(*m_raidLoadout, item->kind))
                    stored = true;

                if (!stored && item->kind == ItemKind::Ammo_9mm)
                {
                    if (auto* ammo = registry.GetComponent<AmmoContainer>(m_player))
                    {
                        ammo->count += 10;
                        stored = true;
                    }
                }

                if (!stored)
                    stored = TryStoreLootItem(*m_raidLoadout, item->kind);

                if (!stored)
                    continue;
            }

            inventory->items.push_back(item->kind);
            if (m_pickupLog)
                m_pickupLog->push_back(item->kind);

            // remove item entity from the world id remains in m_items
            registry.DestroyEntity(itemId);
        }
    }
}