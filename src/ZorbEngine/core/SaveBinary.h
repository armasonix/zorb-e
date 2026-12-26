#pragma once
#include <cstdint>
#include <cstddef>
#include <vector>

namespace Zorb::Core
{
    class SaveBinaryWriter
    {
    public:
        explicit SaveBinaryWriter(std::vector<std::uint8_t>& buffer) noexcept;

        // append an block of bytes.
        void WriteBytes(const void* data, std::size_t size);

        // wrappers over primitives.
        void WriteU32(std::uint32_t v);
        void WriteI32(std::int32_t v);
        void WriteU64(std::uint64_t v);
        void WriteBool(bool v);

        const std::vector<std::uint8_t>& Buffer() const noexcept { return m_buffer; }

    private:
        std::vector<std::uint8_t>& m_buffer;
    };

    class SaveBinaryReader
    {
    public:
        explicit SaveBinaryReader(const std::vector<std::uint8_t>& buffer) noexcept;

        // read size byte into dst.
        bool ReadBytes(void* dst, std::size_t size);

        bool ReadU32(std::uint32_t& out);
        bool ReadI32(std::int32_t& out);
        bool ReadU64(std::uint64_t& out);
        bool ReadBool(bool& out);

        bool IsEOF() const noexcept;

    private:
        const std::vector<std::uint8_t>& m_buffer;
        std::size_t m_offset;
    };
}