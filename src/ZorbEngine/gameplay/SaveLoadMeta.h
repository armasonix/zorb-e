#pragma once
#include <vector>
#include "SaveLoadMetaModel.h"

namespace Zorb::Core
{
    struct RunMetadata;
}

namespace Zorb::Gameplay
{
    // Serialize/Deserialize from SaveLoadMetaModel.h/.cpp
    struct ExtractionMetaState;
    struct StashState;
    struct RaidLoadout;
    struct RpgStateBundle;

    // bridge: runtime <-> serializable

    SerializableRunMeta          ToSerializable(const Zorb::Core::RunMetadata& src);
    void                         FromSerializable(const SerializableRunMeta& src,
        Zorb::Core::RunMetadata& dst);

    SerializableExtractionMeta   ToSerializable(const ExtractionMetaState& src);
    void                         FromSerializable(const SerializableExtractionMeta& src,
        ExtractionMetaState& dst);

    SerializableRpgStateBundle   ToSerializable(const RpgStateBundle& src);
    void                         FromSerializable(const SerializableRpgStateBundle& src,
        RpgStateBundle& dst);

    SerializableStashState       ToSerializable(const StashState& src);
    bool                         FromSerializable(const SerializableStashState& src,
        StashState& dst);

    SerializableRaidLoadout      ToSerializable(const RaidLoadout& src);
    bool                         FromSerializable(const SerializableRaidLoadout& src,
        RaidLoadout& dst);

    // meta snapshot: Run + ExtractionMeta + Stash + RPG build + RaidLoadout
    // works in memory with std::vector<std::uint8_t>.

    bool SaveMetaToBuffer(const ExtractionMetaState& meta,
        const Zorb::Core::RunMetadata& run,
        const RpgStateBundle& rpg,
        const RaidLoadout& loadout,
        std::vector<std::uint8_t>& outBuffer);

    bool LoadMetaFromBuffer(ExtractionMetaState& meta,
        Zorb::Core::RunMetadata& run,
        RpgStateBundle& rpg,
        RaidLoadout& loadout,
        const std::vector<std::uint8_t>& buffer);
}