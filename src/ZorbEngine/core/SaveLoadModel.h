#pragma once
#include <cstdint>

namespace Zorb::Core
{
    // save files "ZSV1" Zorb Save Version 1.
    inline constexpr char kSaveMagic[4] = { 'Z', 'S', 'V', '1' };

    // save format version changes when layout changes incompatiblely
    inline constexpr std::uint32_t kCurrentSaveVersion = 1;

    // engine version for saves can be left unchanged for minor changes
    inline constexpr std::uint32_t kCurrentEngineSaveVersion = 1;

    struct SaveFileHeader
    {
        char magic[4];                // must be kSaveMagic.
        std::uint32_t saveVersion;    // save format.
        std::uint32_t engineVersion;  // engine version
        std::uint64_t contentHash;    // reserve for content hash

        SaveFileHeader() noexcept
            : magic{ kSaveMagic[0], kSaveMagic[1], kSaveMagic[2], kSaveMagic[3] }
            , saveVersion(kCurrentSaveVersion)
            , engineVersion(kCurrentEngineSaveVersion)
            , contentHash(0u)
        {}
    };

    inline bool HasValidMagic(const SaveFileHeader& header) noexcept
    {
        return header.magic[0] == kSaveMagic[0]
            && header.magic[1] == kSaveMagic[1]
            && header.magic[2] == kSaveMagic[2]
            && header.magic[3] == kSaveMagic[3];
    }
}