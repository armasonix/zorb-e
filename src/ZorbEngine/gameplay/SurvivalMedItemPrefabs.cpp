#include "pch.h"
#include "SurvivalMedItemPrefabs.h"
#include "ECS/Registry.h"
#include "Components.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    EntityId CreateBandageItem(Registry& registry, int x, int y)
    {
        EntityId e = registry.CreateEntity();

        // position on the tile grid
        Position pos{};
        pos.x = static_cast<decltype(pos.x)>(x);
        pos.y = static_cast<decltype(pos.y)>(y);
        registry.AddComponent<Position>(e, pos);

        // mark as ground item
        GroundItemTag ground{};
        registry.AddComponent<GroundItemTag>(e, ground);

        // item kind Bandage
        Item item{};
        item.kind = ItemKind::Bandage;
        registry.AddComponent<Item>(e, item);

        return e;
    }

    EntityId CreateAntidoteItem(Registry& registry, int x, int y)
    {
        EntityId e = registry.CreateEntity();

        // position on the tile grid
        Position pos{};
        pos.x = static_cast<decltype(pos.x)>(x);
        pos.y = static_cast<decltype(pos.y)>(y);
        registry.AddComponent<Position>(e, pos);

        // mark as ground item
        GroundItemTag ground{};
        registry.AddComponent<GroundItemTag>(e, ground);

        // item kind Antidote
        Item item{};
        item.kind = ItemKind::Antidote;
        registry.AddComponent<Item>(e, item);

        return e;
    }
}