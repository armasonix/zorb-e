#include "pch.h"
#include "gameplay/SaveLoadMetaModel.h"

namespace Zorb::Gameplay
{
    using Zorb::Core::SaveBinaryWriter;
    using Zorb::Core::SaveBinaryReader;

    // SerializableRunMeta

    void Serialize(SaveBinaryWriter& w, const SerializableRunMeta& value)
    {
        w.WriteU32(value.runIndex);
        w.WriteU32(value.baseSeed);
        w.WriteU32(value.currentDepth);
    }

    bool Deserialize(SaveBinaryReader& r, SerializableRunMeta& out)
    {
        std::uint32_t runIndex = 0;
        std::uint32_t baseSeed = 0;
        std::uint32_t depth = 0;

        if (!r.ReadU32(runIndex)) return false;
        if (!r.ReadU32(baseSeed)) return false;
        if (!r.ReadU32(depth))    return false;

        out.runIndex = runIndex;
        out.baseSeed = baseSeed;
        out.currentDepth = depth;
        return true;
    }

    // SerializableExtractionMeta

    void Serialize(SaveBinaryWriter& w, const SerializableExtractionMeta& value)
    {
        w.WriteU32(value.metaRunIndex);
        w.WriteU32(value.totalItemsExtracted);
        w.WriteU32(value.totalItemsLost);
        w.WriteI32(static_cast<std::int32_t>(value.lastOutcome));
    }

    bool Deserialize(SaveBinaryReader& r, SerializableExtractionMeta& out)
    {
        std::uint32_t metaRunIndex = 0;
        std::uint32_t totalItemsExtracted = 0;
        std::uint32_t totalItemsLost = 0;
        std::int32_t  lastOutcomeRaw = 0;

        if (!r.ReadU32(metaRunIndex))        return false;
        if (!r.ReadU32(totalItemsExtracted)) return false;
        if (!r.ReadU32(totalItemsLost))      return false;
        if (!r.ReadI32(lastOutcomeRaw))      return false;

        out.metaRunIndex = metaRunIndex;
        out.totalItemsExtracted = totalItemsExtracted;
        out.totalItemsLost = totalItemsLost;
        out.lastOutcome = static_cast<SerializableRaidOutcomeType>(lastOutcomeRaw);
        return true;
    }

    // SerializableRpgStateBundle

    namespace
    {
        void Serialize(SaveBinaryWriter& w, const SerializableRpgAttributes& a)
        {
            w.WriteI32(a.strength);
            w.WriteI32(a.dexterity);
            w.WriteI32(a.intellect);
            w.WriteI32(a.constitution);
            w.WriteI32(a.luck);
        }

        bool Deserialize(SaveBinaryReader& r, SerializableRpgAttributes& a)
        {
            std::int32_t s = 0, d = 0, i = 0, c = 0, l = 0;
            if (!r.ReadI32(s)) return false;
            if (!r.ReadI32(d)) return false;
            if (!r.ReadI32(i)) return false;
            if (!r.ReadI32(c)) return false;
            if (!r.ReadI32(l)) return false;

            a.strength = s;
            a.dexterity = d;
            a.intellect = i;
            a.constitution = c;
            a.luck = l;
            return true;
        }

        void Serialize(SaveBinaryWriter& w, const SerializableRpgProgression& p)
        {
            w.WriteI32(p.level);
            w.WriteI32(p.currentXp);
            w.WriteI32(p.xpToNext);
            w.WriteI32(p.attributePoints);
            w.WriteI32(p.perkPoints);
        }

        bool Deserialize(SaveBinaryReader& r, SerializableRpgProgression& p)
        {
            std::int32_t level = 0, curXp = 0, xpToNext = 0;
            std::int32_t attr = 0, perk = 0;

            if (!r.ReadI32(level))    return false;
            if (!r.ReadI32(curXp))    return false;
            if (!r.ReadI32(xpToNext)) return false;
            if (!r.ReadI32(attr))     return false;
            if (!r.ReadI32(perk))     return false;

            p.level = level;
            p.currentXp = curXp;
            p.xpToNext = xpToNext;
            p.attributePoints = attr;
            p.perkPoints = perk;
            return true;
        }
    }

    void Serialize(SaveBinaryWriter& w, const SerializableRpgStateBundle& value)
    {
        Serialize(w, value.attributes);
        Serialize(w, value.progression);

        const std::uint32_t count =
            static_cast<std::uint32_t>(value.ownedPerkIds.size());
        w.WriteU32(count);
        for (std::int32_t perkId : value.ownedPerkIds)
        {
            w.WriteI32(perkId);
        }
    }

    bool Deserialize(SaveBinaryReader& r, SerializableRpgStateBundle& out)
    {
        if (!Deserialize(r, out.attributes))
            return false;

        if (!Deserialize(r, out.progression))
            return false;

        std::uint32_t count = 0;
        if (!r.ReadU32(count))
            return false;

        out.ownedPerkIds.clear();
        out.ownedPerkIds.resize(count);

        for (std::uint32_t i = 0; i < count; ++i)
        {
            std::int32_t perkId = 0;
            if (!r.ReadI32(perkId))
                return false;

            out.ownedPerkIds[i] = perkId;
        }

        return true;
    }

    // SerializableStashState

    void Serialize(SaveBinaryWriter& w, const SerializableStashState& value)
    {
        w.WriteI32(value.width);
        w.WriteI32(value.height);

        const std::uint32_t count =
            static_cast<std::uint32_t>(value.items.size());
        w.WriteU32(count);

        for (const auto& item : value.items)
        {
            w.WriteI32(item.kind);
            w.WriteI32(item.x);
            w.WriteI32(item.y);
        }
    }

    bool Deserialize(SaveBinaryReader& r, SerializableStashState& out)
    {
        std::int32_t width = 0;
        std::int32_t height = 0;

        if (!r.ReadI32(width))  return false;
        if (!r.ReadI32(height)) return false;

        std::uint32_t count = 0;
        if (!r.ReadU32(count)) return false;

        out.width = width;
        out.height = height;
        out.items.clear();
        out.items.resize(count);

        for (std::uint32_t i = 0; i < count; ++i)
        {
            SerializableStashItem item{};
            if (!r.ReadI32(item.kind)) return false;
            if (!r.ReadI32(item.x))    return false;
            if (!r.ReadI32(item.y))    return false;

            out.items[i] = item;
        }

        return true;
    }

    // SerializableRaidLoadout

    void Serialize(SaveBinaryWriter& w, const SerializableRaidLoadout& value)
    {
        const std::uint32_t slotCount =
            static_cast<std::uint32_t>(value.slots.size());
        w.WriteU32(slotCount);
        for (const auto& s : value.slots)
        {
            w.WriteI32(s.type);
            w.WriteI32(s.occupied);
            w.WriteI32(s.itemKind);
            w.WriteI32(s.durability);
        }

        auto writeContainer = [&w](const SerializableContainerInstance& c)
            {
                w.WriteI32(c.width);
                w.WriteI32(c.height);
                w.WriteI32(c.containerKind);

                const std::uint32_t count =
                    static_cast<std::uint32_t>(c.items.size());
                w.WriteU32(count);

                for (const auto& item : c.items)
                {
                    w.WriteI32(item.kind);
                    w.WriteI32(item.x);
                    w.WriteI32(item.y);
                }
            };

        writeContainer(value.pockets);
        writeContainer(value.chestRig);
        writeContainer(value.backpack);
    }

    bool Deserialize(SaveBinaryReader& r, SerializableRaidLoadout& out)
    {
        std::uint32_t slotCount = 0;
        if (!r.ReadU32(slotCount))
            return false;

        out.slots.clear();
        out.slots.resize(slotCount);

        for (std::uint32_t i = 0; i < slotCount; ++i)
        {
            SerializableEquipmentSlot s{};
            if (!r.ReadI32(s.type))     return false;
            if (!r.ReadI32(s.occupied)) return false;
            if (!r.ReadI32(s.itemKind)) return false;
            if (!r.ReadI32(s.durability)) return false;
            out.slots[i] = s;
        }

        auto readContainer = [&r](SerializableContainerInstance& c) -> bool
            {
                std::int32_t width = 0;
                std::int32_t height = 0;
                std::int32_t kind = 0;

                if (!r.ReadI32(width))  return false;
                if (!r.ReadI32(height)) return false;
                if (!r.ReadI32(kind))   return false;

                std::uint32_t count = 0;
                if (!r.ReadU32(count))  return false;

                c.width = width;
                c.height = height;
                c.containerKind = kind;
                c.items.clear();
                c.items.resize(count);

                for (std::uint32_t i = 0; i < count; ++i)
                {
                    SerializableContainerItem item{};
                    if (!r.ReadI32(item.kind)) return false;
                    if (!r.ReadI32(item.x))    return false;
                    if (!r.ReadI32(item.y))    return false;
                    c.items[i] = item;
                }

                return true;
            };

        if (!readContainer(out.pockets))  return false;
        if (!readContainer(out.chestRig)) return false;
        if (!readContainer(out.backpack)) return false;

        return true;
    }
}