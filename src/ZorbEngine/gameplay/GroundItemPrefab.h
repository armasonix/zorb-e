#pragma once
#include "ECS/Entity.h"
#include "ECS/Registry.h"
#include "Components.h"

namespace Zorb::Gameplay
{
    // creates a ground item entity with position at x, y
    // item component with given kind and GroundItemTag marker
    Zorb::ECS::EntityId CreateGroundItem(Zorb::ECS::Registry& registry,
        float x, float y,
        ItemKind kind);

    // survival helpers
    // spawns a ground food ration item at tile x, y
    Zorb::ECS::EntityId CreateFoodRation(
        Zorb::ECS::Registry& registry,
        float x,
        float y);

    // spawns a ground water bottle item at tile x, y
    Zorb::ECS::EntityId CreateWaterBottle(
        Zorb::ECS::Registry& registry,
        float x,
        float y);
}