#include "pch.h"
#include "SaveLoadMeta.h"
#include "core/SaveLoadModel.h"
#include "core/SaveBinary.h"
#include "core/RunMetadata.h"

#include "ExtractionLoop.h"
#include "Stash.h"
#include "JigsawInventory.h"
#include "RaidLoadout.h"
#include "RpgState.h"
#include "Components.h"

// all Serialize/Deserialize are implemented in SaveLoadMetaModel.cpp

namespace Zorb::Gameplay
{
    using Zorb::Core::SaveBinaryWriter;
    using Zorb::Core::SaveBinaryReader;
    using Zorb::Core::SaveFileHeader;

    // helpers compute anchor min x,y for a item index in grid

    namespace
    {
        bool FindItemAnchor(const JigsawGrid& grid,
            int itemIndex,
            int& outX,
            int& outY) noexcept
        {
            outX = -1;
            outY = -1;

            if (!grid.IsValid() || itemIndex < 0)
                return false;

            bool found = false;
            int minX = 0;
            int minY = 0;

            for (int y = 0; y < grid.height; ++y)
            {
                for (int x = 0; x < grid.width; ++x)
                {
                    const auto& slot =
                        grid.slots[static_cast<std::size_t>(y * grid.width + x)];

                    if (!slot.occupied || slot.itemIndex != itemIndex)
                        continue;

                    if (!found)
                    {
                        found = true;
                        minX = x;
                        minY = y;
                    }
                    else
                    {
                        if (x < minX) minX = x;
                        if (y < minY) minY = y;
                    }
                }
            }

            if (!found)
                return false;

            outX = minX;
            outY = minY;
            return true;
        }

        void SerializeHeaderAndBasics(SaveBinaryWriter& writer,
            const Zorb::Core::RunMetadata& run,
            const ExtractionMetaState& meta,
            const RpgStateBundle& rpg,
            const StashState& stash,
            const RaidLoadout& loadout)
        {
            SaveFileHeader header{};
            writer.WriteBytes(&header, sizeof(header));

            Serialize(writer, ToSerializable(run));
            Serialize(writer, ToSerializable(meta));
            Serialize(writer, ToSerializable(stash));
            Serialize(writer, ToSerializable(rpg));
            Serialize(writer, ToSerializable(loadout));
        }
    }

    // RunMetadata bridge

    SerializableRunMeta ToSerializable(const Zorb::Core::RunMetadata& src)
    {
        SerializableRunMeta s{};
        s.runIndex = static_cast<std::uint32_t>(src.runIndex);
        s.baseSeed = src.baseSeed;
        s.currentDepth = static_cast<std::uint32_t>(src.currentDepth);
        return s;
    }

    void FromSerializable(const SerializableRunMeta& src,
        Zorb::Core::RunMetadata& dst)
    {
        dst.runIndex = static_cast<int>(src.runIndex);
        dst.baseSeed = src.baseSeed;
        dst.currentDepth = static_cast<int>(src.currentDepth);
    }

    // ExtractionMetaState bridge

    SerializableExtractionMeta ToSerializable(const ExtractionMetaState& src)
    {
        SerializableExtractionMeta s{};
        s.metaRunIndex = src.metaRunIndex;
        s.totalItemsExtracted = src.totalItemsExtracted;
        s.totalItemsLost = src.totalItemsLost;

        switch (src.lastOutcome)
        {
        case RaidOutcomeType::Extracted:
            s.lastOutcome = SerializableRaidOutcomeType::Extracted;
            break;
        case RaidOutcomeType::Killed:
            s.lastOutcome = SerializableRaidOutcomeType::Killed;
            break;
        case RaidOutcomeType::Aborted:
            s.lastOutcome = SerializableRaidOutcomeType::Aborted;
            break;
        case RaidOutcomeType::None:
        default:
            s.lastOutcome = SerializableRaidOutcomeType::Unknown;
            break;
        }

        return s;
    }

    void FromSerializable(const SerializableExtractionMeta& src,
        ExtractionMetaState& dst)
    {
        dst.metaRunIndex = src.metaRunIndex;
        dst.totalItemsExtracted = src.totalItemsExtracted;
        dst.totalItemsLost = src.totalItemsLost;

        switch (src.lastOutcome)
        {
        case SerializableRaidOutcomeType::Extracted:
            dst.lastOutcome = RaidOutcomeType::Extracted;
            break;
        case SerializableRaidOutcomeType::Killed:
            dst.lastOutcome = RaidOutcomeType::Killed;
            break;
        case SerializableRaidOutcomeType::Aborted:
            dst.lastOutcome = RaidOutcomeType::Aborted;
            break;
        case SerializableRaidOutcomeType::Unknown:
        default:
            dst.lastOutcome = RaidOutcomeType::None;
            break;
        }
    }

    // RPG bridge

    SerializableRpgStateBundle ToSerializable(const RpgStateBundle& src)
    {
        SerializableRpgStateBundle s{};

        s.attributes.strength = src.attributes.strength;
        s.attributes.dexterity = src.attributes.dexterity;
        s.attributes.intellect = src.attributes.intellect;
        s.attributes.constitution = src.attributes.constitution;
        s.attributes.luck = src.attributes.luck;

        s.progression.level = src.progression.level;
        s.progression.currentXp = src.progression.currentXp;
        s.progression.xpToNext = src.progression.xpToNext;
        s.progression.attributePoints = src.progression.attributePoints;
        s.progression.perkPoints = src.progression.perkPoints;

        s.ownedPerkIds.clear();
        s.ownedPerkIds.reserve(src.ownedPerks.unlocked.size());
        for (PerkId id : src.ownedPerks.unlocked)
        {
            s.ownedPerkIds.push_back(static_cast<std::int32_t>(id));
        }

        return s;
    }

    void FromSerializable(const SerializableRpgStateBundle& src,
        RpgStateBundle& dst)
    {
        dst.attributes.strength = src.attributes.strength;
        dst.attributes.dexterity = src.attributes.dexterity;
        dst.attributes.intellect = src.attributes.intellect;
        dst.attributes.constitution = src.attributes.constitution;
        dst.attributes.luck = src.attributes.luck;
        dst.attributes.Clamp();

        dst.progression.level = src.progression.level;
        dst.progression.currentXp = src.progression.currentXp;
        dst.progression.xpToNext = src.progression.xpToNext;
        dst.progression.attributePoints = src.progression.attributePoints;
        dst.progression.perkPoints = src.progression.perkPoints;
        dst.progression.Normalize();

        dst.ownedPerks.unlocked.clear();
        dst.ownedPerks.unlocked.reserve(src.ownedPerkIds.size());
        for (std::int32_t rawId : src.ownedPerkIds)
        {
            if (rawId < 0)
                continue;
            auto id = static_cast<PerkId>(rawId);
            dst.ownedPerks.unlocked.push_back(id);
        }
    }

    // Stash bridge

    SerializableStashState ToSerializable(const StashState& src)
    {
        SerializableStashState s{};
        s.width = src.grid.width;
        s.height = src.grid.height;

        if (!src.grid.IsValid())
            return s;

        const int itemCount =
            static_cast<int>(src.items.size());

        for (int itemIndex = 0; itemIndex < itemCount; ++itemIndex)
        {
            int x = 0;
            int y = 0;
            if (!FindItemAnchor(src.grid, itemIndex, x, y))
                continue;

            SerializableStashItem si{};
            si.kind = static_cast<std::int32_t>(src.items[itemIndex].kind);
            si.x = x;
            si.y = y;

            s.items.push_back(si);
        }

        return s;
    }

    bool FromSerializable(const SerializableStashState& src,
        StashState& dst)
    {
        InitializeStash(dst, src.width, src.height);

        if (src.width <= 0 || src.height <= 0)
            return true;

        for (const auto& si : src.items)
        {
            if (si.kind < 0)
                continue;

            JigsawItemInstance inst{};
            inst.kind = static_cast<ItemKind>(si.kind);
            inst.shape = GetShapeForItemKind(inst.kind);

            if (!inst.shape.IsValid() || inst.shape.IsEmpty())
                continue;

            dst.items.push_back(inst);
            const int index =
                static_cast<int>(dst.items.size()) - 1;

            if (!Place(dst.grid, dst.items, index, si.x, si.y))
            {
                dst.items.pop_back();
                return false;
            }
        }

        return true;
    }

    // RaidLoadout bridge

    SerializableRaidLoadout ToSerializable(const RaidLoadout& src)
    {
        SerializableRaidLoadout s{};

        // equipment slots
        for (const auto& slot : src.slots)
        {
            SerializableEquipmentSlot ss{};
            ss.type = static_cast<std::int32_t>(slot.type);
            ss.occupied = slot.occupied ? 1 : 0;
            ss.itemKind = static_cast<std::int32_t>(slot.itemKind);
            ss.durability = slot.durability;
            s.slots.push_back(ss);
        }

        auto serializeContainer =
            [](const ContainerInstance& c) -> SerializableContainerInstance
            {
                SerializableContainerInstance sc{};
                sc.width = c.grid.width;
                sc.height = c.grid.height;
                sc.containerKind = static_cast<std::int32_t>(c.containerKind);

                if (!c.grid.IsValid())
                    return sc;

                const int itemCount =
                    static_cast<int>(c.items.size());

                for (int itemIndex = 0; itemIndex < itemCount; ++itemIndex)
                {
                    int x = 0;
                    int y = 0;
                    if (!FindItemAnchor(c.grid, itemIndex, x, y))
                        continue;

                    SerializableContainerItem si{};
                    si.kind = static_cast<std::int32_t>(c.items[itemIndex].kind);
                    si.x = x;
                    si.y = y;
                    sc.items.push_back(si);
                }

                return sc;
            };

        s.pockets = serializeContainer(src.pockets);
        s.chestRig = serializeContainer(src.chestRig);
        s.backpack = serializeContainer(src.backpack);

        return s;
    }

    bool FromSerializable(const SerializableRaidLoadout& src,
        RaidLoadout& dst)
    {
        dst = MakeEmptyRaidLoadout();

        // equipment slots
        for (const auto& ss : src.slots)
        {
            auto type = static_cast<EquipmentSlotType>(ss.type);
            EquipmentSlot* slot = FindSlot(dst, type);
            if (!slot)
                continue;

            slot->occupied = (ss.occupied != 0);
            slot->itemKind = static_cast<ItemKind>(ss.itemKind);
            slot->durability = ss.durability;
        }

        // containers start from serialized grid sizes
        auto restoreContainer =
            [](const SerializableContainerInstance& sc,
                ContainerInstance& dstC)
            {
                dstC = ContainerInstance{};
                dstC.containerKind = static_cast<ItemKind>(sc.containerKind);

                if (sc.width <= 0 || sc.height <= 0)
                    return true;

                dstC.grid = MakeJigsawGrid(sc.width, sc.height);

                for (const auto& item : sc.items)
                {
                    if (item.kind < 0)
                        continue;

                    JigsawItemInstance inst{};
                    inst.kind = static_cast<ItemKind>(item.kind);
                    inst.shape = GetShapeForItemKind(inst.kind);

                    if (!inst.shape.IsValid() || inst.shape.IsEmpty())
                        continue;

                    dstC.items.push_back(inst);
                    const int index =
                        static_cast<int>(dstC.items.size()) - 1;

                    if (!Place(dstC.grid, dstC.items, index, item.x, item.y))
                    {
                        dstC.items.pop_back();
                        return false;
                    }
                }

                return true;
            };

        if (!restoreContainer(src.pockets, dst.pockets))  return false;
        if (!restoreContainer(src.chestRig, dst.chestRig)) return false;
        if (!restoreContainer(src.backpack, dst.backpack)) return false;

        return true;
    }

    // meta snapshot SaveMetaToBuffer / LoadMetaFromBuffer

    bool SaveMetaToBuffer(const ExtractionMetaState& meta,
        const Zorb::Core::RunMetadata& run,
        const RpgStateBundle& rpg,
        const RaidLoadout& loadout,
        std::vector<std::uint8_t>& outBuffer)
    {
        outBuffer.clear();
        SaveBinaryWriter writer(outBuffer);

        SerializeHeaderAndBasics(writer, run, meta, rpg, meta.stash, loadout);

        return true;
    }

    bool LoadMetaFromBuffer(ExtractionMetaState& meta,
        Zorb::Core::RunMetadata& run,
        RpgStateBundle& rpg,
        RaidLoadout& loadout,
        const std::vector<std::uint8_t>& buffer)
    {
        if (buffer.size() < sizeof(SaveFileHeader))
            return false;

        SaveBinaryReader reader(buffer);

        SaveFileHeader header{};
        if (!reader.ReadBytes(&header, sizeof(header)))
            return false;

        if (!Zorb::Core::HasValidMagic(header))
            return false;

        SerializableRunMeta sRun{};
        SerializableExtractionMeta sMeta{};
        SerializableStashState sStash{};
        SerializableRpgStateBundle sRpg{};
        SerializableRaidLoadout sLoadout{};

        if (!Deserialize(reader, sRun))     return false;
        if (!Deserialize(reader, sMeta))    return false;
        if (!Deserialize(reader, sStash))   return false;
        if (!Deserialize(reader, sRpg))     return false;
        if (!Deserialize(reader, sLoadout)) return false;

        FromSerializable(sRun, run);
        FromSerializable(sMeta, meta);
        if (!FromSerializable(sStash, meta.stash))   return false;
        FromSerializable(sRpg, rpg);
        if (!FromSerializable(sLoadout, loadout))    return false;

        return true;
    }
}