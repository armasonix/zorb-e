#include "pch.h"
#include "RaidLoadout.h"
#include "JigsawInventory.h"

namespace Zorb::Gameplay
{
    namespace
    {
        std::vector<EquipmentSlot> MakeDefaultSlots()
        {
            std::vector<EquipmentSlot> slots;
            slots.reserve(11);

            auto add = [&slots](EquipmentSlotType type)
                {
                    EquipmentSlot slot{};
                    slot.type = type;
                    slot.occupied = false;
                    slots.push_back(slot);
                };

            add(EquipmentSlotType::Head);
            add(EquipmentSlotType::Chest);
            add(EquipmentSlotType::ChestRig);
            add(EquipmentSlotType::Hands);
            add(EquipmentSlotType::Legs);
            add(EquipmentSlotType::Feet);
            add(EquipmentSlotType::PrimaryWeapon);
            add(EquipmentSlotType::SecondaryWeapon);
            add(EquipmentSlotType::MeleeWeapon);
            add(EquipmentSlotType::Pockets);
            add(EquipmentSlotType::Backpack);

            return slots;
        }

        bool ContainerHasAnyItems(const ContainerInstance& c)
        {
            if (!c.grid.IsValid())
                return false;

            if (!c.items.empty())
                return true;

            for (const auto& slot : c.grid.slots)
            {
                if (slot.occupied)
                    return true;
            }
            return false;
        }

        bool RemoveOneOfKind(ContainerInstance& container, ItemKind kind)
        {
            bool found = false;
            for (std::size_t i = 0; i < container.items.size(); ++i)
            {
                if (container.items[i].kind != kind)
                    continue;
                container.items.erase(container.items.begin() + static_cast<std::ptrdiff_t>(i));
                found = true;
                break;
            }
            if (!found)
                return false;

            const int width = container.grid.width;
            const int height = container.grid.height;
            const std::vector<JigsawItemInstance> kept = container.items;
            if (width > 0 && height > 0)
                container.grid = MakeJigsawGrid(width, height);
            container.items.clear();
            for (JigsawItemInstance inst : kept)
            {
                if (!inst.shape.IsValid() || inst.shape.IsEmpty())
                    inst.shape = GetShapeForItemKind(inst.kind);
                int x = 0;
                int y = 0;
                if (!container.grid.IsValid() || !FindFreeSpot(container.grid, inst, x, y))
                    continue;
                container.items.push_back(inst);
                const int index = static_cast<int>(container.items.size()) - 1;
                if (!Place(container.grid, container.items, index, x, y))
                    container.items.pop_back();
            }
            return true;
        }

        bool TryStoreInContainer(ContainerInstance& container,
            const JigsawItemInstance& item)
        {
            if (!container.grid.IsValid())
                return false;

            int x = -1;
            int y = -1;
            if (!FindFreeSpot(container.grid, item, x, y))
                return false;

            container.items.push_back(item);
            const int index =
                static_cast<int>(container.items.size()) - 1;

            if (!Place(container.grid, container.items, index, x, y))
            {
                // unexpected failure rollback to keep state consistent
                container.items.pop_back();
                return false;
            }

            return true;
        }
    }

    RaidLoadout MakeEmptyRaidLoadout()
    {
        RaidLoadout loadout;
        loadout.slots = MakeDefaultSlots();

        // containers
        loadout.pockets = MakePocketsContainer();
        loadout.chestRig = ContainerInstance{}; // invalid until rig is equipped
        loadout.backpack = ContainerInstance{}; // invalid until backpack is equipped

        return loadout;
    }

    ContainerInstance MakePocketsContainer()
    {
        ContainerInstance c{};
        c.containerKind = ItemKind::Pockets_Default;
        c.grid = MakeJigsawGrid(2, 1); // 2 cells of 1x1
        return c;
    }

    ContainerInstance MakeChestRigContainer(ItemKind rigKind)
    {
        ContainerInstance c{};
        c.containerKind = rigKind;

        switch (rigKind)
        {
        case ItemKind::ChestRig_Small:
            // 2 sections 1x2 => 4 cells
            c.grid = MakeJigsawGrid(2, 2);
            break;

        case ItemKind::ChestRig_Medium:
            // 4 sections 1x2 => 8 cells
            c.grid = MakeJigsawGrid(4, 2);
            break;

        case ItemKind::ChestRig_Large:
            // 3*(1x2) + 2*(2x2) => 14 cells
            c.grid = MakeJigsawGrid(7, 2);
            break;

        default:
            // not a chest rig kind leave grid invalid 0x0
            break;
        }

        return c;
    }

    ContainerInstance MakeBackpackContainer(ItemKind backpackKind)
    {
        ContainerInstance c{};
        c.containerKind = backpackKind;

        switch (backpackKind)
        {
        case ItemKind::Backpack_3x3:
            c.grid = MakeJigsawGrid(3, 3);
            break;

        case ItemKind::Backpack_5x5:
            c.grid = MakeJigsawGrid(5, 5);
            break;

        case ItemKind::Backpack_7x7:
            c.grid = MakeJigsawGrid(7, 7);
            break;

        default:
            // not a backpack kind leave grid invalid 0x0
            break;
        }

        return c;
    }

    EquipmentSlot* FindSlot(RaidLoadout& loadout, EquipmentSlotType type)
    {
        for (auto& s : loadout.slots)
        {
            if (s.type == type)
                return &s;
        }
        return nullptr;
    }

    const EquipmentSlot* FindSlot(const RaidLoadout& loadout, EquipmentSlotType type)
    {
        for (const auto& s : loadout.slots)
        {
            if (s.type == type)
                return &s;
        }
        return nullptr;
    }

    bool CanEquipItemInSlot(EquipmentSlotType slotType, ItemKind kind)
    {
        using Zorb::Gameplay::ItemKind;

        switch (slotType)
        {
        case EquipmentSlotType::PrimaryWeapon:
            return (kind == ItemKind::Sword)
                || (kind == ItemKind::AK47);
        case EquipmentSlotType::SecondaryWeapon:
            return (kind == ItemKind::Sword)
                || (kind == ItemKind::Colt1911);
        case EquipmentSlotType::MeleeWeapon:
            return (kind == ItemKind::Sword)
                || (kind == ItemKind::Axe);

        case EquipmentSlotType::ChestRig:
            // only dedicated chest-rig container kinds
            return IsChestRigItem(kind);

        case EquipmentSlotType::Backpack:
            // only dedicated backpack container kinds
            return IsBackpackItem(kind);

        case EquipmentSlotType::Pockets:
            // built-in container not equippable
            return false;

        case EquipmentSlotType::Head:
            return kind == ItemKind::ArmorHelmet;
        case EquipmentSlotType::Chest:
            return kind == ItemKind::ArmorVest;
        case EquipmentSlotType::Hands:
            return kind == ItemKind::ArmorGloves;
        case EquipmentSlotType::Legs:
            return kind == ItemKind::ArmorPants;
        case EquipmentSlotType::Feet:
            return kind == ItemKind::ArmorBoots;
        }

        return false;
    }

    bool TryEquipItem(RaidLoadout& loadout,
        EquipmentSlotType slotType,
        ItemKind kind)
    {
        EquipmentSlot* slot = FindSlot(loadout, slotType);
        if (!slot)
            return false;

        if (!CanEquipItemInSlot(slotType, kind))
            return false;

        // can replace rig/backpack only when its container is empty
        if (slotType == EquipmentSlotType::ChestRig)
        {
            if (slot->occupied && ContainerHasAnyItems(loadout.chestRig))
            {
                // cannot replace non-empty chest rig
                return false;
            }

            loadout.chestRig = MakeChestRigContainer(kind);
        }
        else if (slotType == EquipmentSlotType::Backpack)
        {
            if (slot->occupied && ContainerHasAnyItems(loadout.backpack))
            {
                // cannot replace non-empty backpack
                return false;
            }

            loadout.backpack = MakeBackpackContainer(kind);
        }

        slot->occupied = true;
        slot->itemKind = kind;
        slot->durability = IsArmorSlot(slotType) ? 8 : 0;
        return true;
    }

    void UnequipSlot(RaidLoadout& loadout, EquipmentSlotType slotType)
    {
        EquipmentSlot* slot = FindSlot(loadout, slotType);
        if (!slot)
            return;

        slot->occupied = false;
        slot->itemKind = ItemKind{};
        slot->durability = 0;

        // clearing containers when unequipping
        if (slotType == EquipmentSlotType::ChestRig)
        {
            loadout.chestRig = ContainerInstance{};
        }
        else if (slotType == EquipmentSlotType::Backpack)
        {
            loadout.backpack = ContainerInstance{};
        }
    }

    bool GetEquippedItemKind(const RaidLoadout& loadout,
        EquipmentSlotType slotType,
        ItemKind& outKind)
    {
        const EquipmentSlot* slot = FindSlot(loadout, slotType);
        if (!slot || !slot->occupied)
            return false;

        outKind = slot->itemKind;
        return true;
    }

    bool TryStoreLootItem(RaidLoadout& loadout, ItemKind lootKind)
    {
        JigsawItemInstance inst{};
        inst.kind = lootKind;
        inst.shape = GetShapeForItemKind(lootKind);

        if (!inst.shape.IsValid() || inst.shape.IsEmpty())
            return false;

        if (loadout.backpack.grid.IsValid())
        {
            if (TryStoreInContainer(loadout.backpack, inst))
                return true;
        }

        if (loadout.chestRig.grid.IsValid())
        {
            if (TryStoreInContainer(loadout.chestRig, inst))
                return true;
        }

        if (loadout.pockets.grid.IsValid())
        {
            if (inst.shape.width == 1 && inst.shape.height == 1)
            {
                if (TryStoreInContainer(loadout.pockets, inst))
                    return true;
            }
        }

        return false;
    }

    bool TryStoreCompactConsumable(RaidLoadout& loadout, ItemKind lootKind)
    {
        switch (lootKind)
        {
        case ItemKind::FoodRation:
        case ItemKind::WaterBottle:
        case ItemKind::HealthPotion:
        case ItemKind::Bandage:
        case ItemKind::Antidote:
            break;
        default:
            return false;
        }

        JigsawItemInstance inst{};
        inst.kind = lootKind;
        inst.shape = MakeRectShape(1, 1);
        if (!loadout.pockets.grid.IsValid())
            return false;
        return TryStoreInContainer(loadout.pockets, inst);
    }

    bool TryEquipCarriedGear(RaidLoadout& loadout, ItemKind kind)
    {
        EquipmentSlotType slot = EquipmentSlotType::Pockets;
        if (kind == ItemKind::AK47)
            slot = EquipmentSlotType::PrimaryWeapon;
        else if (kind == ItemKind::Colt1911)
            slot = EquipmentSlotType::SecondaryWeapon;
        else if (kind == ItemKind::Sword || kind == ItemKind::Axe)
            slot = EquipmentSlotType::MeleeWeapon;
        else if (IsBackpackItem(kind))
            slot = EquipmentSlotType::Backpack;
        else if (kind == ItemKind::ArmorHelmet)
            slot = EquipmentSlotType::Head;
        else if (kind == ItemKind::ArmorVest)
            slot = EquipmentSlotType::Chest;
        else if (kind == ItemKind::ArmorGloves)
            slot = EquipmentSlotType::Hands;
        else if (kind == ItemKind::ArmorPants)
            slot = EquipmentSlotType::Legs;
        else if (kind == ItemKind::ArmorBoots)
            slot = EquipmentSlotType::Feet;
        else
            return false;

        EquipmentSlot* found = FindSlot(loadout, slot);
        if (!found || found->occupied)
            return false;
        return TryEquipItem(loadout, slot, kind);
    }

    int AbsorbArmorHit(RaidLoadout& loadout, int damage)
    {
        if (damage <= 0)
            return 0;

        int pieces = 0;
        std::vector<EquipmentSlotType> broken;
        for (EquipmentSlot& slot : loadout.slots)
        {
            if (!IsArmorSlot(slot.type) || !slot.occupied)
                continue;
            ++pieces;
            slot.durability -= 1;
            if (slot.durability <= 0)
                broken.push_back(slot.type);
        }
        for (EquipmentSlotType type : broken)
            UnequipSlot(loadout, type);

        if (pieces == 0)
            return damage;
        const int reduced = damage - pieces;
        return reduced < 1 ? 1 : reduced;
    }

    bool TryReloadFromBackpack(RaidLoadout& loadout, AmmoContainer& magazine)
    {
        if (!RemoveOneOfKind(loadout.backpack, ItemKind::Ammo_9mm))
            return false;
        if (magazine.ammoKind == AmmoKind::None)
            magazine.ammoKind = AmmoKind::NineMm_Ball;
        magazine.count += 10;
        return true;
    }

    bool TrySelectActiveWeaponSlot(RaidLoadout& loadout, EquipmentSlotType desired) noexcept
    {
        if (!IsWeaponSlot(desired))
            return false;

        ItemKind kindOut{};
        if (!GetEquippedItemKind(loadout, desired, kindOut))
            return false;

        loadout.activeWeaponSlot = desired;
        return true;
    }

    void NormalizeActiveWeaponSlot(RaidLoadout& loadout) noexcept
    {
        ItemKind kindOut{};
        if (GetEquippedItemKind(loadout, loadout.activeWeaponSlot, kindOut))
            return;

        if (GetEquippedItemKind(loadout, EquipmentSlotType::MeleeWeapon, kindOut))
        {
            loadout.activeWeaponSlot = EquipmentSlotType::MeleeWeapon;
            return;
        }
        if (GetEquippedItemKind(loadout, EquipmentSlotType::PrimaryWeapon, kindOut))
        {
            loadout.activeWeaponSlot = EquipmentSlotType::PrimaryWeapon;
            return;
        }
        if (GetEquippedItemKind(loadout, EquipmentSlotType::SecondaryWeapon, kindOut))
        {
            loadout.activeWeaponSlot = EquipmentSlotType::SecondaryWeapon;
            return;
        }

        loadout.activeWeaponSlot = EquipmentSlotType::MeleeWeapon;
    }

    bool GetActiveWeaponItemKind(const RaidLoadout& loadout, ItemKind& outKind) noexcept
    {
        return GetEquippedItemKind(loadout, loadout.activeWeaponSlot, outKind);
    }
}