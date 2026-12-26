#pragma once
#include <cstdint>

namespace Zorb::Core
{
    class WorldTime;
}

namespace Zorb::Gameplay
{
    enum class TimeOfDayPhase
    {
        Day,
        Night
    };

    struct TimeOfDayState
    {
        // normalized time-of-day in [0, 1) where 0 = start of the day
        float normalizedTimeOfDay = 0.0f;
        TimeOfDayPhase phase = TimeOfDayPhase::Day;
    };

    enum class EnvironmentFlags : std::uint32_t
    {
        None = 0,
        Cold = 1u << 0,
        Heat = 1u << 1,
        Rain = 1u << 2
    };

    struct EnvironmentState
    {
        EnvironmentFlags flags = EnvironmentFlags::None;
    };

    // bit helpers for EnvironmentFlags

    inline EnvironmentFlags operator|(EnvironmentFlags a, EnvironmentFlags b)
    {
        return static_cast<EnvironmentFlags>(
            static_cast<std::uint32_t>(a) | static_cast<std::uint32_t>(b));
    }

    inline EnvironmentFlags& operator|=(EnvironmentFlags& a, EnvironmentFlags b)
    {
        a = a | b;
        return a;
    }

    inline EnvironmentFlags operator&(EnvironmentFlags a, EnvironmentFlags b)
    {
        return static_cast<EnvironmentFlags>(
            static_cast<std::uint32_t>(a) & static_cast<std::uint32_t>(b));
    }

    inline bool HasEnvironmentFlag(EnvironmentFlags flags, EnvironmentFlags flag)
    {
        return static_cast<std::uint32_t>(flags & flag) != 0u;
    }

    // timeOfDay helpers

    // low-level helper from elapsed world seconds and day length
    TimeOfDayState ComputeTimeOfDay(float elapsedSeconds, float dayLengthSeconds);

    // helper drive TimeOfDay from Core::WorldTime
    TimeOfDayState ComputeTimeOfDayFromWorldTime(const Zorb::Core::WorldTime& worldTime,
        float dayLengthSeconds);
}