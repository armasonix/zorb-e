#pragma once
#include "ECS/Registry.h"
#include "Gameplay/Components.h"

namespace Zorb::Gameplay
{
    /// Position, Velocity(0), Health(hp), Faction(Enemy), EnemyTag.
    Zorb::ECS::EntityId CreateEnemy(Zorb::ECS::Registry& registry,
        float x, float y,
        int hp);
}