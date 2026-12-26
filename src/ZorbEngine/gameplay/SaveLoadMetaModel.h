#pragma once

#include <cstdint>
#include <vector>
#include "core/SaveBinary.h"
#include "core/SaveLoadModel.h"

namespace Zorb::Gameplay
{
    // outcome for the meta layer
    enum class SerializableRaidOutcomeType : std::int32_t
    {
        Unknown = 0,
        Extracted = 1,
        Killed = 2,
        Aborted = 3
    };

    // minimum set of run meta fields that must be preserved
    struct SerializableRunMeta
    {
        std::uint32_t runIndex = 0;
        std::uint32_t baseSeed = 0;
        std::uint32_t currentDepth = 0;
    };

    // total for extraction cycles
    struct SerializableExtractionMeta
    {
        std::uint32_t metaRunIndex = 0;
        std::uint32_t totalItemsExtracted = 0;
        std::uint32_t totalItemsLost = 0;
        SerializableRaidOutcomeType lastOutcome = SerializableRaidOutcomeType::Unknown;
    };

    // RPG basic attributes and progression
    struct SerializableRpgAttributes
    {
        std::int32_t strength = 0;
        std::int32_t dexterity = 0;
        std::int32_t intellect = 0;
        std::int32_t constitution = 0;
        std::int32_t luck = 0;
    };

    struct SerializableRpgProgression
    {
        std::int32_t level = 1;
        std::int32_t currentXp = 0;
        std::int32_t xpToNext = 0;
        std::int32_t attributePoints = 0;
        std::int32_t perkPoints = 0;
    };

    // owned perks are presented as list of stable ID
    struct SerializableRpgStateBundle
    {
        SerializableRpgAttributes attributes;
        SerializableRpgProgression progression;
        std::vector<std::int32_t> ownedPerkIds;
    };

    // Stash jigsaw stash between raids

    struct SerializableStashItem
    {
        std::int32_t kind = 0;  // cast from ItemKind enum
        std::int32_t x = 0;  // anchor position in grid
        std::int32_t y = 0;
    };

    struct SerializableStashState
    {
        std::int32_t width = 0;
        std::int32_t height = 0;
        std::vector<SerializableStashItem> items;
    };

    // Raid loadout equipment slots + containers

    struct SerializableEquipmentSlot
    {
        std::int32_t type = 0;   // EquipmentSlotType as int
        std::int32_t occupied = 0;   // 0/1
        std::int32_t itemKind = 0;   // ItemKind as int valid if occupied
        std::int32_t durability = 0;
    };

    struct SerializableContainerItem
    {
        std::int32_t kind = 0;  // ItemKind as int
        std::int32_t x = 0;
        std::int32_t y = 0;
    };

    struct SerializableContainerInstance
    {
        std::int32_t width = 0;
        std::int32_t height = 0;
        std::int32_t containerKind = 0; // ItemKind as int
        std::vector<SerializableContainerItem> items;
    };

    struct SerializableRaidLoadout
    {
        std::vector<SerializableEquipmentSlot> slots;
        SerializableContainerInstance pockets;
        SerializableContainerInstance chestRig;
        SerializableContainerInstance backpack;
    };


    // serialization

    void Serialize(Zorb::Core::SaveBinaryWriter& w, const SerializableRunMeta& value);
    bool Deserialize(Zorb::Core::SaveBinaryReader& r, SerializableRunMeta& out);

    void Serialize(Zorb::Core::SaveBinaryWriter& w, const SerializableExtractionMeta& value);
    bool Deserialize(Zorb::Core::SaveBinaryReader& r, SerializableExtractionMeta& out);

    void Serialize(Zorb::Core::SaveBinaryWriter& w, const SerializableRpgStateBundle& value);
    bool Deserialize(Zorb::Core::SaveBinaryReader& r, SerializableRpgStateBundle& out);

    void Serialize(Zorb::Core::SaveBinaryWriter& w, const SerializableStashState& value);
    bool Deserialize(Zorb::Core::SaveBinaryReader& r, SerializableStashState& out);

    void Serialize(Zorb::Core::SaveBinaryWriter& w, const SerializableRaidLoadout& value);
    bool Deserialize(Zorb::Core::SaveBinaryReader& r, SerializableRaidLoadout& out);
}