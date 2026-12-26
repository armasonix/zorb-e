#pragma once
#include <cstdint>

namespace Zorb::Core
{
    // world-time accumulator with time scale and max-delta clamping
    // accumulate "game time" in seconds
    // provide scaled dt per frame (pause)
    // clamp per-frame real dt to avoid spikes
    class WorldTime
    {
    public:
        WorldTime() = default;
        explicit WorldTime(float maxDeltaSeconds)
        {
            SetMaxDeltaSeconds(maxDeltaSeconds);
        }

        // world time by real (unscaled) deltaSeconds
        // returns scaled delta (realDelta * timeScale)
        float Tick(float realDeltaSeconds) noexcept;

        // resets accumulated time to zero.
        void Reset() noexcept
        {
            m_totalSeconds = 0.0f;
        }

        // sets time scale neg values are clamped to 0
        void SetTimeScale(float scale) noexcept
        {
            if (scale < 0.0f)
                scale = 0.0f;
            m_timeScale = scale;
        }

        [[nodiscard]] float GetTimeScale() const noexcept { return m_timeScale; }

        // sets per-frame max delta in real seconds clamped to a small pos number
        void SetMaxDeltaSeconds(float maxDeltaSeconds) noexcept;

        [[nodiscard]] float GetMaxDeltaSeconds() const noexcept { return m_maxDeltaSeconds; }

        [[nodiscard]] float GetTotalSeconds() const noexcept { return m_totalSeconds; }

        // minutes passed in world-time
        [[nodiscard]] int GetTotalMinutes() const noexcept;

        // hours passed in world-time
        [[nodiscard]] int GetTotalHours() const noexcept;

        // helper adds seconds to accumulated world time (debug)
        void AddSeconds(float seconds) noexcept
        {
            if (seconds <= 0.0f)
                return;

            m_totalSeconds += seconds;
        }

    private:
        float m_totalSeconds = 0.0f;
        float m_timeScale = 1.0f;
        float m_maxDeltaSeconds = 3600.0f; // safe default value
    };
}