#include "pch.h"
#include "TimeOfDayEnvironment.h"
#include "Core/WorldTime.h"
#include <cmath>

namespace Zorb::Gameplay
{
    TimeOfDayState ComputeTimeOfDay(float elapsedSeconds, float dayLengthSeconds)
    {
        TimeOfDayState state{};

        if (dayLengthSeconds <= 0.0f)
        {
            state.normalizedTimeOfDay = 0.0f;
            state.phase = TimeOfDayPhase::Day;
            return state;
        }

        const float daysFloat = elapsedSeconds / dayLengthSeconds;
        float fraction = daysFloat - std::floor(daysFloat);
        if (fraction < 0.0f)
        {
            fraction += 1.0f;
        }

        state.normalizedTimeOfDay = fraction;

        // split first half of cycle is Day second half is Night
        state.phase = (fraction >= 0.5f)
            ? TimeOfDayPhase::Night
            : TimeOfDayPhase::Day;

        return state;
    }

    TimeOfDayState ComputeTimeOfDayFromWorldTime(const Zorb::Core::WorldTime& worldTime,
        float dayLengthSeconds)
    {
        // WorldTime already stores game seconds taking into account timeScale / clamping
        // reuse ComputeTimeOfDay
        return ComputeTimeOfDay(worldTime.GetTotalSeconds(), dayLengthSeconds);
    }
}