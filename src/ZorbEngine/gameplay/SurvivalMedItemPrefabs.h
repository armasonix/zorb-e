#pragma once
#include "ECS/Entity.h"

namespace Zorb::ECS
{
    class Registry;
}

namespace Zorb::Gameplay
{
    // creates a ground bandage item at tile x, y returns the created entity id
    Zorb::ECS::EntityId CreateBandageItem(Zorb::ECS::Registry& registry, int x, int y);

    // creates a ground antidote item at tile x, y returns the created entity id
    Zorb::ECS::EntityId CreateAntidoteItem(Zorb::ECS::Registry& registry, int x, int y);
}