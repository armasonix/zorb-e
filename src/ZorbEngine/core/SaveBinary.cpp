#include "pch.h"
#include "core/SaveBinary.h"
#include <cstring>

namespace Zorb::Core
{
    // write

    SaveBinaryWriter::SaveBinaryWriter(std::vector<std::uint8_t>& buffer) noexcept
        : m_buffer(buffer)
    {}

    void SaveBinaryWriter::WriteBytes(const void* data, std::size_t size)
    {
        if (!data || size == 0)
            return;

        const auto* bytes = static_cast<const std::uint8_t*>(data);
        m_buffer.insert(m_buffer.end(), bytes, bytes + size);
    }

    void SaveBinaryWriter::WriteU32(std::uint32_t v)
    {
        WriteBytes(&v, sizeof(v));
    }

    void SaveBinaryWriter::WriteI32(std::int32_t v)
    {
        WriteBytes(&v, sizeof(v));
    }

    void SaveBinaryWriter::WriteU64(std::uint64_t v)
    {
        WriteBytes(&v, sizeof(v));
    }

    void SaveBinaryWriter::WriteBool(bool v)
    {
        std::uint8_t b = v ? 1u : 0u;
        WriteBytes(&b, sizeof(b));
    }

    // read

    SaveBinaryReader::SaveBinaryReader(const std::vector<std::uint8_t>& buffer) noexcept
        : m_buffer(buffer)
        , m_offset(0)
    {}

    bool SaveBinaryReader::ReadBytes(void* dst, std::size_t size)
    {
        if (!dst || size == 0)
            return false;

        if (m_offset + size > m_buffer.size())
            return false;

        std::memcpy(dst, m_buffer.data() + m_offset, size);
        m_offset += size;
        return true;
    }

    bool SaveBinaryReader::ReadU32(std::uint32_t& out)
    {
        return ReadBytes(&out, sizeof(out));
    }

    bool SaveBinaryReader::ReadI32(std::int32_t& out)
    {
        return ReadBytes(&out, sizeof(out));
    }

    bool SaveBinaryReader::ReadU64(std::uint64_t& out)
    {
        return ReadBytes(&out, sizeof(out));
    }

    bool SaveBinaryReader::ReadBool(bool& out)
    {
        std::uint8_t b = 0;
        if (!ReadBytes(&b, sizeof(b)))
            return false;

        out = (b != 0);
        return true;
    }

    bool SaveBinaryReader::IsEOF() const noexcept
    {
        return m_offset >= m_buffer.size();
    }
}