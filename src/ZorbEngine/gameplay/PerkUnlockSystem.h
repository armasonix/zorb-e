#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "PerkTree.h"
#include <vector>

namespace Zorb::Gameplay
{
    // system spends perk points and unlocks perks for player according to PerkTree requirements
    class PerkUnlockSystem : public Zorb::ECS::ISystem
    {
    public:
        PerkUnlockSystem() = default;

        // registers player entity that owns perks progression
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // queues a perk to be unlocked on the next Update()
        // multiple requests are processed in order
        void QueueUnlock(PerkId id) noexcept
        {
            m_pendingUnlocks.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId m_player{};
        bool                m_hasPlayer = false;
        std::vector<PerkId> m_pendingUnlocks;
    };
}