#include "pch.h"
#include "Profiler.h"
#include <SDL.h>

namespace Zorb::Core
{
    Profiler& Profiler::Get() noexcept
    {
        static Profiler g_instance;
        return g_instance;
    }

    void Profiler::Reset() noexcept
    {
        m_samples.clear();
    }

    void Profiler::AddSample(const char* tag, double seconds) noexcept
    {
        if (!tag || seconds <= 0.0)
            return;

        auto& s = m_samples[tag]; // std::string is constructed once on the first call
        s.totalSeconds += seconds;
        ++s.callCount;
    }

    ProfilerScope::ProfilerScope(const char* tag) noexcept
        : m_tag(tag)
        , m_startTicks(SDL_GetPerformanceCounter())
    {}

    ProfilerScope::~ProfilerScope() noexcept
    {
        if (!m_tag)
            return;

        const std::uint64_t end = SDL_GetPerformanceCounter();
        const std::uint64_t freq = SDL_GetPerformanceFrequency();

        if (freq == 0)
            return;

        double dt = 0.0;

        if (end > m_startTicks)
        {
            dt = static_cast<double>(end - m_startTicks) /
                static_cast<double>(freq);
        }

        if (dt <= 0.0)
        {
            dt = 1.0 / static_cast<double>(freq);
        }

        Profiler::Get().AddSample(m_tag, dt);
    }
}