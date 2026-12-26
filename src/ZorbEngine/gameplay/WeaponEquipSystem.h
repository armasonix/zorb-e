#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "RaidLoadout.h"

namespace Zorb::Input { class IInputSource; }

namespace Zorb::Gameplay
{
    // WeaponEquipSystem
    // listen players Inventory finds first weapon Sword / Axe
    // creates or updates an EquippedWeapon component If no weapon removes EquippedWeapon
    class WeaponEquipSystem : public Zorb::ECS::ISystem
    {
    public:
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void SetInputSource(Zorb::Input::IInputSource* src) noexcept { m_input = src; }

        void SetRaidLoadout(RaidLoadout* loadout) noexcept { m_loadout = loadout; }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::ECS::EntityId m_player{};
        bool                m_hasPlayer = false;

        Zorb::Input::IInputSource* m_input = nullptr;
        RaidLoadout* m_loadout = nullptr;

        bool m_prev1 = false;
        bool m_prev2 = false;
        bool m_prev3 = false;
    };
}