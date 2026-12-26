#pragma once
#include <cstdint>

namespace Zorb::Gameplay
{
    struct CombatRng
    {
        std::uint32_t state = 0x12345678u;

        CombatRng() = default;
        explicit CombatRng(std::uint32_t seed) noexcept
            : state(seed)
        {
        }

        void SetSeed(std::uint32_t seed) noexcept
        {
            state = seed;
        }

        float NextFloat01() noexcept
        {
            state = state * 1664525u + 1013904223u;
            constexpr float inv24 = 1.0f / 16777216.0f; // 2^24
            return static_cast<float>(state >> 8) * inv24;
        }
    };
}