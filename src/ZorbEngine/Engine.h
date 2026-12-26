#pragma once
#include <string>

namespace Zorb
{
    struct Version
    {
        int major = 0;
        int minor = 0;
        int patch = 0;

        std::string ToString() const;

        // for ease of comparison in tests
        bool operator==(const Version& other) const = default;
    };

    namespace Engine
    {
        // engine name "Zorb Engine"
        std::string GetName();

        // engine version (0.1.0 on start)
        Version GetVersion();
    }
}