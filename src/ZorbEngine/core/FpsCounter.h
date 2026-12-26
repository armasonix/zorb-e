#pragma once

namespace Zorb::Core
{
    // FPS counter
    class FpsCounter
    {
    public:
        explicit FpsCounter(float smoothingIntervalSeconds = 0.5f) noexcept
            : m_smoothingInterval(smoothingIntervalSeconds)
        {
        }

        // reset accumulated data and current FPS
        void Reset() noexcept
        {
            m_accumTime = 0.0f;
            m_frameCount = 0;
            m_currentFps = 0.0f;
        }

        void AddFrame(float deltaSeconds) noexcept
        {
            m_accumTime += deltaSeconds;
            m_frameCount += 1;

            if (m_accumTime >= m_smoothingInterval && m_accumTime > 0.0f)
            {
                m_currentFps = static_cast<float>(m_frameCount) / m_accumTime;
                m_accumTime = 0.0f;
                m_frameCount = 0;
            }
        }

        // last computed FPS value
        [[nodiscard]] float GetFps() const noexcept { return m_currentFps; }

        // length of the smoothing interval in seconds
        [[nodiscard]] float GetSmoothingInterval() const noexcept
        {
            return m_smoothingInterval;
        }

    private:
        float m_smoothingInterval = 0.5f;
        float m_accumTime = 0.0f;
        int   m_frameCount = 0;
        float m_currentFps = 0.0f;
    };
}