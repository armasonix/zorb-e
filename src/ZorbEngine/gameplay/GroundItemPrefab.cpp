#include "pch.h"
#include "GroundItemPrefab.h"
#include "SpriteAppearanceSetup.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    EntityId CreateGroundItem(Registry& registry, float x, float y, ItemKind kind)
    {
        EntityId e = registry.CreateEntity();

        registry.AddComponent<Position>(e, Position{ x, y });
        registry.AddComponent<Item>(e, Item{ kind });
        registry.AddComponent<GroundItemTag>(e, GroundItemTag{});
        registry.AddComponent<SpriteAppearance>(e, AppearanceForGroundItem(kind, y));

        return e;
    }

    EntityId CreateFoodRation(Registry& registry,
        float x,
        float y)
    {
        return CreateGroundItem(registry, x, y, ItemKind::FoodRation);
    }

    EntityId CreateWaterBottle(Registry& registry,
        float x,
        float y)
    {
        return CreateGroundItem(registry, x, y, ItemKind::WaterBottle);
    }
}