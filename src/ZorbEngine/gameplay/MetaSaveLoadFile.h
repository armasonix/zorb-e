#pragma once
#include <cstdint>
#include "ExtractionLoop.h"
#include "RaidLoadout.h"
#include "RpgState.h"
#include "core/RunMetadata.h"

namespace Zorb::Gameplay
{
    bool SaveMetaToFile(
        const ExtractionMetaState& meta,
        const Zorb::Core::RunMetadata& run,
        const RpgStateBundle& rpg,
        const RaidLoadout& loadout,
        const char* path);

    bool LoadMetaFromFile(
        ExtractionMetaState& meta,
        Zorb::Core::RunMetadata& run,
        RpgStateBundle& rpg,
        RaidLoadout& loadout,
        const char* path);
}