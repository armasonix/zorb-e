#pragma once
#include <vector>
#include "Components.h"
#include "JigsawInventory.h"

namespace Zorb::Gameplay
{
    // fixed set of equipment slots for raid loadout
    enum class EquipmentSlotType
    {
        Head,
        Chest,
        ChestRig,
        Hands,
        Legs,
        Feet,
        PrimaryWeapon,
        SecondaryWeapon,
        MeleeWeapon,
        Pockets,
        Backpack
    };

    // single equipment slot that can hold at most one item kind
    struct EquipmentSlot
    {
        EquipmentSlotType type;
        bool              occupied = false;
        ItemKind          itemKind{};
        int               durability = 0;
    };

    inline bool IsArmorItem(ItemKind kind) noexcept
    {
        switch (kind)
        {
        case ItemKind::ArmorHelmet:
        case ItemKind::ArmorVest:
        case ItemKind::ArmorGloves:
        case ItemKind::ArmorPants:
        case ItemKind::ArmorBoots:
            return true;
        default:
            return false;
        }
    }

    inline bool IsArmorSlot(EquipmentSlotType type) noexcept
    {
        return type == EquipmentSlotType::Head
            || type == EquipmentSlotType::Chest
            || type == EquipmentSlotType::Hands
            || type == EquipmentSlotType::Legs
            || type == EquipmentSlotType::Feet;
    }

    // jigsaw container instance used by raid loadout pockets / chest-rig / backpack
    struct ContainerInstance
    {
        ItemKind                         containerKind{}; // ChestRig_*/Backpack_* / Pockets_Default
        JigsawGrid                       grid;
        std::vector<JigsawItemInstance>  items;
    };

    inline bool IsWeaponSlot(EquipmentSlotType type) noexcept
    {
        return type == EquipmentSlotType::PrimaryWeapon
            || type == EquipmentSlotType::SecondaryWeapon
            || type == EquipmentSlotType::MeleeWeapon;
    }

    // raid-time loadout fixed equipment slots + containers
    struct RaidLoadout
    {
        std::vector<EquipmentSlot> slots;

        ContainerInstance pockets;   // always present, 2x 1x1 cells
        ContainerInstance chestRig;  // valid only if ChestRig item equipped
        ContainerInstance backpack;  // valid only if Backpack item equipped

        EquipmentSlotType activeWeaponSlot = EquipmentSlotType::MeleeWeapon;
    };

    // create an empty loadout with all slots present and unequipped
    // pockets container is initialized chestRig/backpack are empty/invalid
    RaidLoadout MakeEmptyRaidLoadout();

    // container factories for different container types
    ContainerInstance MakePocketsContainer();
    ContainerInstance MakeChestRigContainer(ItemKind rigKind);
    ContainerInstance MakeBackpackContainer(ItemKind backpackKind);

    // find a slot by type, or nullptr if not found
    EquipmentSlot* FindSlot(RaidLoadout& loadout, EquipmentSlotType type);
    const EquipmentSlot* FindSlot(const RaidLoadout& loadout, EquipmentSlotType type);

    bool CanEquipItemInSlot(EquipmentSlotType slotType, ItemKind kind);

    bool TryEquipItem(RaidLoadout& loadout,
        EquipmentSlotType slotType,
        ItemKind kind);

    // unequip any item from the specified slot no-op if slot not found
    // for ChestRig/Backpack also clears corresponding ContainerInstance
    void UnequipSlot(RaidLoadout& loadout, EquipmentSlotType slotType);

    // helper get currently equipped item kind in slot, if any
    // returns true if slot exists and has an item or false
    bool GetEquippedItemKind(const RaidLoadout& loadout,
        EquipmentSlotType slotType,
        ItemKind& outKind);

    // try to store a loot item into available containers
    // returns true on success, false if item does not fit anywhere
    bool TryStoreLootItem(RaidLoadout& loadout, ItemKind lootKind);

    // stores food, water, and meds as 1x1 so they fit pockets
    bool TryStoreCompactConsumable(RaidLoadout& loadout, ItemKind lootKind);

    // equips a weapon, backpack, or armor into its empty slot
    // returns false when the kind is not gear or the slot is already taken
    bool TryEquipCarriedGear(RaidLoadout& loadout, ItemKind kind);

    // each equipped armor piece absorbs 1 damage and loses 1 durability
    // piece at 0 durability is removed
    int AbsorbArmorHit(RaidLoadout& loadout, int damage);

    // removes one 9mm pack from the backpack and adds 10 rounds
    // pockets and chest rig are left alone
    bool TryReloadFromBackpack(RaidLoadout& loadout, AmmoContainer& magazine);

    bool TrySelectActiveWeaponSlot(RaidLoadout& loadout, EquipmentSlotType desired) noexcept;
    void NormalizeActiveWeaponSlot(RaidLoadout& loadout) noexcept;

    bool GetActiveWeaponItemKind(const RaidLoadout& loadout, ItemKind& outKind) noexcept;
}