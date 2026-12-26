#include "pch.h"
#include "core/Profiler.h"
#include "gtest/gtest.h"

using namespace Zorb::Core;

TEST(CoreProfilerTests, NewProfilerHasNoSamples)
{
    Profiler::Get().Reset();
    EXPECT_TRUE(Profiler::Get().GetSamples().empty());
}

TEST(CoreProfilerTests, ScopeAddsSampleWithPositiveTime)
{
    Profiler::Get().Reset();

    {
        ProfilerScope scope("TestScope");
        volatile int sum = 0;
        for (int i = 0; i < 10000; ++i)
            sum += i;
    }

    const auto& samples = Profiler::Get().GetSamples();
    auto it = samples.find("TestScope");
    ASSERT_NE(it, samples.end());
    EXPECT_EQ(1u, it->second.callCount);
    EXPECT_GT(it->second.totalSeconds, 0.0);
}

TEST(CoreProfilerTests, MultipleScopesAccumulateTimeAndCount)
{
    Profiler::Get().Reset();

    for (int i = 0; i < 3; ++i)
    {
        ProfilerScope scope("AccumulatedScope");
        volatile int x = i;
        (void)x;
    }

    const auto& samples = Profiler::Get().GetSamples();
    auto it = samples.find("AccumulatedScope");
    ASSERT_NE(it, samples.end());
    EXPECT_EQ(3u, it->second.callCount);
    EXPECT_GT(it->second.totalSeconds, 0.0);
}