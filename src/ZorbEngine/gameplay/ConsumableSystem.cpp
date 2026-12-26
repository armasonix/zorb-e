#include "pch.h"
#include "ConsumableSystem.h"
#include "Input/Input.h"
#include <algorithm>

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::Input::InputState;

    bool ConsumableSystem::TryConsumeHealingPotion(Inventory& inventory,
        Health& health,
        int healAmount) noexcept
    {
        if (health.max <= 0)
            return false;

        // already at full health
        if (health.current >= health.max)
            return false;

        auto it = std::find(inventory.items.begin(),
            inventory.items.end(),
            ItemKind::HealthPotion);

        if (it == inventory.items.end())
            return false;

        // apply healing
        health.current += healAmount;
        if (health.current > health.max)
        {
            health.current = health.max;
        }

        // remove consumed potion from inventory
        inventory.items.erase(it);

        return true;
    }

    bool ConsumableSystem::TryConsumeAntidote(Inventory& inventory,
        StatusEffects& statusEffects) noexcept
    {
        // need at least one Poison effect
        bool hasPoison = false;
        for (const auto& e : statusEffects.active)
        {
            if (e.kind == StatusEffectKind::Poison)
            {
                hasPoison = true;
                break;
            }
        }
        if (!hasPoison)
            return false;

        // and an Antidote item
        auto itemIt = std::find(inventory.items.begin(),
            inventory.items.end(),
            ItemKind::Antidote);
        if (itemIt == inventory.items.end())
            return false;

        // remove all Poison effects
        auto& active = statusEffects.active;
        active.erase(
            std::remove_if(active.begin(), active.end(),
                [](const StatusEffect& e)
                {
                    return e.kind == StatusEffectKind::Poison;
                }),
            active.end());

        // consume one Antidote
        inventory.items.erase(itemIt);
        return true;
    }

    bool ConsumableSystem::TryConsumeBandage(Inventory& inventory,
        StatusEffects& statusEffects) noexcept
    {
        // need at least one Bleeding effect
        bool hasBleeding = false;
        for (const auto& e : statusEffects.active)
        {
            if (e.kind == StatusEffectKind::Bleeding)
            {
                hasBleeding = true;
                break;
            }
        }
        if (!hasBleeding)
            return false;

        // and a Bandage item
        auto itemIt = std::find(inventory.items.begin(),
            inventory.items.end(),
            ItemKind::Bandage);
        if (itemIt == inventory.items.end())
            return false;

        // remove all Bleeding effects
        auto& active = statusEffects.active;
        active.erase(
            std::remove_if(active.begin(), active.end(),
                [](const StatusEffect& e)
                {
                    return e.kind == StatusEffectKind::Bleeding;
                }),
            active.end());

        // consume one Bandage
        inventory.items.erase(itemIt);
        return true;
    }

    void ConsumableSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_inputSource || !m_hasPlayer)
            return;

        InputState state = m_inputSource->GetState();

        // trigger on F useConsumable
        const bool actionPressed = state.useConsumable || state.confirm;
        const bool actionJustPressed = actionPressed && !m_wasConfirmPressed;
        m_wasConfirmPressed = actionPressed;

        if (!actionJustPressed)
            return;

        auto* inventory = registry.GetComponent<Inventory>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);

        if (!inventory || !playerTag)
            return;

        auto* health = registry.GetComponent<Health>(m_player);
        auto* survival = registry.GetComponent<SurvivalStats>(m_player);
        auto* statusEffects = registry.GetComponent<StatusEffects>(m_player);

        if (health && TryConsumeHealingPotion(*inventory, *health, m_healAmount))
        {
            return;
        }

        if (statusEffects)
        {
            if (TryConsumeAntidote(*inventory, *statusEffects))
                return;

            if (TryConsumeBandage(*inventory, *statusEffects))
                return;
        }

        if (!survival)
            return;

        for (auto it = inventory->items.begin(); it != inventory->items.end(); ++it)
        {
            ItemKind kind = *it;
            bool used = false;

            if (kind == ItemKind::FoodRation && m_foodRestore > 0.0f && survival->hunger > 0.0f)
            {
                survival->hunger = std::max(0.0f, survival->hunger - m_foodRestore);
                // ClampSurvival keeps stats in [0,100] if needed
                ClampSurvival(*survival);
                used = true;
            }
            else if (kind == ItemKind::WaterBottle && m_waterRestore > 0.0f && survival->thirst > 0.0f)
            {
                survival->thirst = std::max(0.0f, survival->thirst - m_waterRestore);
                ClampSurvival(*survival);
                used = true;
            }

            if (used)
            {
                inventory->items.erase(it);
                break;
            }
        }
    }
}