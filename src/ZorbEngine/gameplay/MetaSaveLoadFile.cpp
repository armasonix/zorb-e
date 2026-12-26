#include "pch.h"
#include "MetaSaveLoadFile.h"
#include "SaveLoadMeta.h"
#include <fstream>
#include <vector>

namespace
{
    bool WriteBufferToFile(const std::vector<std::uint8_t>& buffer, const char* path)
    {
        if (!path)
            return false;

        std::ofstream file(path, std::ios::binary | std::ios::trunc);
        if (!file.is_open())
            return false;

        if (!buffer.empty())
        {
            file.write(reinterpret_cast<const char*>(buffer.data()),
                static_cast<std::streamsize>(buffer.size()));
        }

        return file.good();
    }

    bool ReadFileToBuffer(const char* path, std::vector<std::uint8_t>& outBuffer)
    {
        outBuffer.clear();

        if (!path)
            return false;

        std::ifstream file(path, std::ios::binary);
        if (!file.is_open())
            return false;

        file.seekg(0, std::ios::end);
        const std::streamoff size = file.tellg();
        if (size <= 0)
            return false;

        file.seekg(0, std::ios::beg);
        outBuffer.resize(static_cast<std::size_t>(size));
        file.read(reinterpret_cast<char*>(outBuffer.data()), size);

        return file.good();
    }
}

bool Zorb::Gameplay::SaveMetaToFile(
    const ExtractionMetaState& meta,
    const Zorb::Core::RunMetadata& run,
    const RpgStateBundle& rpg,
    const RaidLoadout& loadout,
    const char* path)
{
    std::vector<std::uint8_t> buffer;
    if (!SaveMetaToBuffer(meta, run, rpg, loadout, buffer))
        return false;

    if (!WriteBufferToFile(buffer, path))
        return false;

    return true;
}

bool Zorb::Gameplay::LoadMetaFromFile(
    ExtractionMetaState& meta,
    Zorb::Core::RunMetadata& run,
    RpgStateBundle& rpg,
    RaidLoadout& loadout,
    const char* path)
{
    std::vector<std::uint8_t> buffer;
    if (!ReadFileToBuffer(path, buffer))
        return false;

    ExtractionMetaState loadedMeta{};
    Zorb::Core::RunMetadata loadedRun(run.runIndex, run.baseSeed);
    RpgStateBundle loadedRpg{};
    RaidLoadout loadedLoadout{};

    if (!LoadMetaFromBuffer(loadedMeta, loadedRun, loadedRpg, loadedLoadout, buffer))
        return false;

    meta = loadedMeta;
    run = loadedRun;
    rpg = loadedRpg;
    loadout = loadedLoadout;

    return true;
}