#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "RaidLoadout.h"
#include <vector>

namespace Zorb::Gameplay
{
    // pickup system
    // tracks one player entity with Inventory
    // tracks a list of ground item entities Position + Item + GroundItemTag
    // if player stands on same tile as an item item kind is added
    // to Inventory and the item entity is destroyed
    class PickupSystem : public Zorb::ECS::ISystem
    {
    public:
        // registers player to use for pickup checks
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // registers a ground item candidate
        void RegisterItem(Zorb::ECS::EntityId id)
        {
            m_items.push_back(id);
        }

        // raid loadout for container-based capacity pockets or backpack
        // if set pickups only allowed if item can be stored in containers with TryStoreLootItem
        void SetRaidLoadout(RaidLoadout* loadout) noexcept
        {
            m_raidLoadout = loadout;
        }

        void SetPickupLog(std::vector<ItemKind>* log) noexcept
        {
            m_pickupLog = log;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId m_player{};
        bool                m_hasPlayer = false;
        std::vector<Zorb::ECS::EntityId> m_items;

        RaidLoadout* m_raidLoadout = nullptr;
        std::vector<ItemKind>* m_pickupLog = nullptr;
    };
}