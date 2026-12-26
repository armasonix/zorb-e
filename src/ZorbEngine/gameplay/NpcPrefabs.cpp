#include "pch.h"
#include "NpcPrefabs.h"
#include <string>

namespace Zorb::Gameplay
{
    Zorb::ECS::EntityId CreateHubTraderNpc(Zorb::ECS::Registry& registry,
        NpcId npcId,
        const char* displayName,
        float x,
        float y,
        NpcRoleFlags roles)
    {
        using Zorb::ECS::EntityId;

        EntityId e = registry.CreateEntity();

        registry.AddComponent<Position>(e, Position{ x, y });
        registry.AddComponent<NpcTag>(e, NpcTag{});
        registry.AddComponent<NonHostileTag>(e, NonHostileTag{});
        registry.AddComponent<Interactable>(e, Interactable{ 1.5f });

        NpcIdentity id;
        id.id = npcId;
        id.domain = NpcDomain::Hub;
        id.roleFlags = ToNpcRoleFlagsValue(roles);
        id.dialogueGraphId = 0;
        SetNpcDisplayName(id, displayName);

        registry.AddComponent<NpcIdentity>(e, id);

        return e;
    }
}