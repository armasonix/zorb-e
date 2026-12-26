#pragma once
#include <cstddef>

namespace Zorb::Core
{
    struct IWriteStream
    {
        virtual ~IWriteStream() = default;
        virtual bool Write(const void* data, std::size_t size) = 0;
    };

    struct IReadStream
    {
        virtual ~IReadStream() = default;
        virtual bool Read(void* dst, std::size_t size) = 0;
    };
}