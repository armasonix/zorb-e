#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "Input/Input.h"

namespace Zorb::Gameplay
{
    // system allows player to use consumable items from inventory
    // triggered by F
    class ConsumableSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit ConsumableSystem(int healAmount = 5)
            : m_healAmount(healAmount)
        {}

        // sets the input source for this system
        void SetInputSource(Zorb::Input::IInputSource* source) noexcept
        {
            m_inputSource = source;
        }

        // registers the player entity that will use consumables
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // configures how much hunger/thirst are restored by Food or Water items
        void SetSurvivalRestore(float food, float water) noexcept
        {
            m_foodRestore = food;
            m_waterRestore = water;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::Input::IInputSource* m_inputSource = nullptr;
        Zorb::ECS::EntityId        m_player{};
        bool                       m_hasPlayer = false;
        int                        m_healAmount = 0;
        float                      m_foodRestore = 0.0f;
        float                      m_waterRestore = 0.0f;
        bool                       m_wasConfirmPressed = false;

        static bool TryConsumeHealingPotion(Inventory& inventory,
            Health& health,
            int healAmount) noexcept;

        static bool TryConsumeAntidote(Inventory& inventory,
            StatusEffects& statusEffects) noexcept;

        static bool TryConsumeBandage(Inventory& inventory,
            StatusEffects& statusEffects) noexcept;
    };
}