#include "pch.h"
#include "PerkUnlockSystem.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void PerkUnlockSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer || m_pendingUnlocks.empty())
        {
            m_pendingUnlocks.clear();
            return;
        }

        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        auto* prog = registry.GetComponent<RpgProgression>(m_player);
        auto* owned = registry.GetComponent<OwnedPerks>(m_player);

        if (!playerTag || !prog || !owned)
        {
            m_pendingUnlocks.clear();
            return;
        }

        prog->Normalize();

        for (PerkId perkId : m_pendingUnlocks)
        {
            const PerkDefinition* def = FindPerkDefinition(perkId);
            if (!def)
                continue;

            // already owned
            if (owned->HasPerk(perkId))
                continue;

            // not enough perk points = skip
            if (prog->perkPoints < def->perkPointCost)
                continue;

            // level/prereqs check
            if (!ArePrerequisitesMet(*owned, *def, *prog))
                continue;

            // all checks passed consume points and unlock
            prog->perkPoints -= def->perkPointCost;
            if (prog->perkPoints < 0)
                prog->perkPoints = 0;

            owned->AddPerk(perkId);
        }

        m_pendingUnlocks.clear();
    }
}