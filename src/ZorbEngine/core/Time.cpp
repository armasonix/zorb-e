#include "pch.h"
#include "Time.h"

namespace Zorb::Core
{
    TimeController::TimeController(ITimeSource& source)
        : m_source(source)
    {
        Reset();
    }

    void TimeController::Reset()
    {
        m_hasLastTime = false;
        m_lastSeconds = 0.0;
        m_time.deltaSeconds = 0.0f;
        m_time.totalSeconds = 0.0;
        m_time.frameNumber = 0;
    }

    void TimeController::Update()
    {
        const double currentSeconds = m_source.GetSeconds();

        if (!m_hasLastTime)
        {
			// first call initialize
            m_lastSeconds = currentSeconds;
            m_hasLastTime = true;
            m_time.deltaSeconds = 0.0f;
            m_time.totalSeconds = 0.0;
            m_time.frameNumber = 0;
            return;
        }

        double dt = currentSeconds - m_lastSeconds;
        if (dt < 0.0)
        {
			// if time went backwards, clamp to zero
            dt = 0.0;
        }

        m_lastSeconds = currentSeconds;

        m_time.deltaSeconds = static_cast<float>(dt);
        m_time.totalSeconds += dt;
        ++m_time.frameNumber;
    }
}