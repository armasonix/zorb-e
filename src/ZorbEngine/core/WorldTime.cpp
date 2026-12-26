#include "pch.h"
#include "WorldTime.h"
#include <algorithm>
#include <cmath>

namespace Zorb::Core
{
    void WorldTime::SetMaxDeltaSeconds(float maxDeltaSeconds) noexcept
    {
        // avoid maxDelta be <= 0
        constexpr float kMin = 0.001f;
        if (maxDeltaSeconds < kMin)
            maxDeltaSeconds = kMin;

        m_maxDeltaSeconds = maxDeltaSeconds;
    }

    float WorldTime::Tick(float realDeltaSeconds) noexcept
    {
        if (realDeltaSeconds <= 0.0f)
            return 0.0f;

        // spikes protection
        if (realDeltaSeconds > m_maxDeltaSeconds)
        {
            realDeltaSeconds = m_maxDeltaSeconds;
        }

        // timeScale is already clamped when SetTimeScale (>= 0)
        const float scaled = realDeltaSeconds * m_timeScale;

        if (scaled <= 0.0f)
            return 0.0f;

        m_totalSeconds += scaled;
        return scaled;
    }

    int WorldTime::GetTotalMinutes() const noexcept
    {
        if (m_totalSeconds <= 0.0f)
            return 0;

        return static_cast<int>(m_totalSeconds / 60.0f);
    }

    int WorldTime::GetTotalHours() const noexcept
    {
        if (m_totalSeconds <= 0.0f)
            return 0;

        return static_cast<int>(m_totalSeconds / 3600.0f);
    }
}