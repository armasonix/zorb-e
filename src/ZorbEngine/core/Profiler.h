#pragma once
#include <cstdint>
#include <string>
#include <unordered_map>

namespace Zorb::Core
{
    struct ProfilerSample
    {
        double        totalSeconds = 0.0;
        std::uint64_t callCount = 0;
    };

    class Profiler
    {
    public:
        static Profiler& Get() noexcept;

        void Reset() noexcept;

        void AddSample(const char* tag, double seconds) noexcept;

        const std::unordered_map<std::string, ProfilerSample>& GetSamples() const noexcept
        {
            return m_samples;
        }

    private:
        std::unordered_map<std::string, ProfilerSample> m_samples;
    };

    class ProfilerScope
    {
    public:
        explicit ProfilerScope(const char* tag) noexcept;
        ~ProfilerScope() noexcept;

        ProfilerScope(const ProfilerScope&) = delete;
        ProfilerScope& operator=(const ProfilerScope&) = delete;

    private:
        const char* m_tag;
        std::uint64_t  m_startTicks;
    };
}