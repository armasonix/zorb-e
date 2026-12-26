#include "pch.h"
#include "WeaponEquipSystem.h"
#include "Input/Input.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    namespace
    {
        bool IsWeaponItem(ItemKind kind) noexcept
        {
            switch (kind)
            {
            case ItemKind::Sword:
            case ItemKind::Axe:
            case ItemKind::AK47:
            case ItemKind::Colt1911:
                return true;
            default:
                return false;
            }
        }

        EquippedWeapon CreateWeaponFromItem(ItemKind kind) noexcept
        {
            EquippedWeapon weapon;
            weapon.kind = kind;

            switch (kind)
            {
            case ItemKind::Sword:
                weapon.bonusDamage = 2;
                weapon.damageMultiplier = 1.0f;
                break;

            case ItemKind::Axe:
                weapon.bonusDamage = 0;
                weapon.damageMultiplier = 2.0f;
                break;

            case ItemKind::Colt1911:
                weapon.bonusDamage = 0;
                weapon.damageMultiplier = 1.0f;
                break;

            case ItemKind::AK47:
                weapon.bonusDamage = 0;
                weapon.damageMultiplier = 1.0f;
                break;

            default:
                weapon.bonusDamage = 0;
                weapon.damageMultiplier = 1.0f;
                break;
            }

            return weapon;
        }

        void EnsurePlayerWeaponStateComponents(Registry& registry, EntityId player) noexcept
        {
            if (!registry.HasComponent<ActiveWeaponSlot>(player))
                registry.AddComponent<ActiveWeaponSlot>(player, ActiveWeaponSlot{});

            if (!registry.HasComponent<WeaponStance>(player))
                registry.AddComponent<WeaponStance>(player, WeaponStance{});
        }

        EquipmentSlotType ToEquipmentSlotType(WeaponSlot slot) noexcept
        {
            switch (slot)
            {
            case WeaponSlot::Primary:
                return EquipmentSlotType::PrimaryWeapon;
            case WeaponSlot::Secondary:
                return EquipmentSlotType::SecondaryWeapon;
            case WeaponSlot::Melee:
            default:
                return EquipmentSlotType::MeleeWeapon;
            }
        }

        WeaponSlot FromEquipmentSlotType(EquipmentSlotType slot) noexcept
        {
            switch (slot)
            {
            case EquipmentSlotType::PrimaryWeapon:
                return WeaponSlot::Primary;
            case EquipmentSlotType::SecondaryWeapon:
                return WeaponSlot::Secondary;
            case EquipmentSlotType::MeleeWeapon:
            default:
                return WeaponSlot::Melee;
            }
        }

        bool LoadoutHasWeaponInSlot(const RaidLoadout& loadout, WeaponSlot slot) noexcept
        {
            ItemKind tmp{};
            return GetEquippedItemKind(loadout, ToEquipmentSlotType(slot), tmp);
        }

        void NormalizePlayerActiveWeaponSlotAgainstLoadout(ActiveWeaponSlot& slot, const RaidLoadout& loadout) noexcept
        {
            // keep if valid
            if (LoadoutHasWeaponInSlot(loadout, slot.value))
                return;

            // fallback priority Melee -> Primary -> Secondary
            if (LoadoutHasWeaponInSlot(loadout, WeaponSlot::Melee))
            {
                slot.value = WeaponSlot::Melee;
                return;
            }
            if (LoadoutHasWeaponInSlot(loadout, WeaponSlot::Primary))
            {
                slot.value = WeaponSlot::Primary;
                return;
            }
            if (LoadoutHasWeaponInSlot(loadout, WeaponSlot::Secondary))
            {
                slot.value = WeaponSlot::Secondary;
                return;
            }

            // none equipped: keep Melee
            slot.value = WeaponSlot::Melee;
        }
    }

    void ApplyFirearmProfile(Registry& registry, EntityId player, ItemKind kind) noexcept;

    void ApplyEquippedWeaponOrRemove(Registry& registry, EntityId player, ItemKind kind) noexcept
    {
        if (!IsWeaponItem(kind))
        {
            if (registry.HasComponent<EquippedWeapon>(player))
                registry.RemoveComponent<EquippedWeapon>(player);
            return;
        }

        const EquippedWeapon weapon = CreateWeaponFromItem(kind);

        if (auto* existing = registry.GetComponent<EquippedWeapon>(player))
            *existing = weapon;
        else
            registry.AddComponent<EquippedWeapon>(player, weapon);
    }

    void WeaponEquipSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        EnsurePlayerWeaponStateComponents(registry, m_player);

        // stance is player-owned and should work even without loadout
        if (m_input)
        {
            const Zorb::Input::InputState st = m_input->GetState();

            if (auto* stance = registry.GetComponent<WeaponStance>(m_player))
                stance->aiming = st.aimHeld;
        }
        else
        {
            if (auto* stance = registry.GetComponent<WeaponStance>(m_player))
                stance->aiming = false;
        }

        // weapon-mode behavior if loadout exists is source of truth for EquippedWeapon
        if (m_loadout)
        {
            auto* activeSlotComp = registry.GetComponent<ActiveWeaponSlot>(m_player);

            // If no input is wired treat loadout.activeWeaponSlot as source of truth
            if (!m_input && activeSlotComp)
                activeSlotComp->value = FromEquipmentSlotType(m_loadout->activeWeaponSlot);

            // active slot selection with input
            if (m_input && activeSlotComp)
            {
                const Zorb::Input::InputState st = m_input->GetState();

                const bool e1 = st.selectPrimaryWeapon && !m_prev1;
                const bool e2 = st.selectSecondaryWeapon && !m_prev2;
                const bool e3 = st.selectMeleeWeapon && !m_prev3;

                m_prev1 = st.selectPrimaryWeapon;
                m_prev2 = st.selectSecondaryWeapon;
                m_prev3 = st.selectMeleeWeapon;

                // Keep empty slot => no-op to preserve melee behavior and avoid unintentional unequip
                if (e1 && LoadoutHasWeaponInSlot(*m_loadout, WeaponSlot::Primary))
                    activeSlotComp->value = WeaponSlot::Primary;

                if (e2 && LoadoutHasWeaponInSlot(*m_loadout, WeaponSlot::Secondary))
                    activeSlotComp->value = WeaponSlot::Secondary;

                if (e3 && LoadoutHasWeaponInSlot(*m_loadout, WeaponSlot::Melee))
                    activeSlotComp->value = WeaponSlot::Melee;
            }

            // Normalize player component against current loadout
            if (activeSlotComp)
                NormalizePlayerActiveWeaponSlotAgainstLoadout(*activeSlotComp, *m_loadout);

            // Mirror player-selected slot into the loadout model loadout stays consistent everywhere
            if (activeSlotComp)
                m_loadout->activeWeaponSlot = ToEquipmentSlotType(activeSlotComp->value);

            // Keep existing loadout normalization too
            NormalizeActiveWeaponSlot(*m_loadout);

            ItemKind activeKind{};
            if (GetActiveWeaponItemKind(*m_loadout, activeKind))
            {
                ApplyEquippedWeaponOrRemove(registry, m_player, activeKind);
                ApplyFirearmProfile(registry, m_player, activeKind);
            }
            else
            {
                // empty active slot => no EquippedWeapon
                if (registry.HasComponent<EquippedWeapon>(m_player))
                    registry.RemoveComponent<EquippedWeapon>(m_player);
            }

            return;
        }

        auto* inventory = registry.GetComponent<Inventory>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);

        if (!inventory || !playerTag)
            return;

        bool foundWeapon = false;
        ItemKind weaponKind{};

        for (ItemKind item : inventory->items)
        {
            if (IsWeaponItem(item))
            {
                weaponKind = item;
                foundWeapon = true;
                break;
            }
        }

        if (!foundWeapon)
        {
            if (registry.HasComponent<EquippedWeapon>(m_player))
                registry.RemoveComponent<EquippedWeapon>(m_player);
            return;
        }

        ApplyEquippedWeaponOrRemove(registry, m_player, weaponKind);
        ApplyFirearmProfile(registry, m_player, weaponKind);
    }

    void ApplyFirearmProfile(Registry& registry, EntityId player, ItemKind kind) noexcept
    {
        auto* stats = registry.GetComponent<FirearmStats>(player);
        auto* fire = registry.GetComponent<FireControlState>(player);
        if (!stats && !fire)
            return;

        if (kind == ItemKind::AK47)
        {
            if (!stats)
                stats = &registry.AddComponent<FirearmStats>(player, FirearmStats{});
            stats->maxRangeTiles = 10.0f;
            stats->rateOfFire = 8.0f;
            stats->supportsAuto = true;
            stats->spreadHip = 0.22f;
            stats->spreadAim = 0.05f;
            if (fire)
                fire->mode = FireMode::Auto;
        }
        else if (kind == ItemKind::Colt1911)
        {
            if (!stats)
                stats = &registry.AddComponent<FirearmStats>(player, FirearmStats{});
            stats->maxRangeTiles = 7.0f;
            stats->rateOfFire = 3.0f;
            stats->supportsAuto = false;
            stats->spreadHip = 0.12f;
            stats->spreadAim = 0.03f;
            if (fire)
                fire->mode = FireMode::Single;
        }
    }
}