#pragma once
#include "ECS/Registry.h"
#include "Components.h"

namespace Zorb::Gameplay
{
    Zorb::ECS::EntityId CreateHubTraderNpc(Zorb::ECS::Registry& registry,
        NpcId npcId,
        const char* displayName,
        float x,
        float y,
        NpcRoleFlags roles);
}