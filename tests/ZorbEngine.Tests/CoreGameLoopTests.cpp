#include "pch.h"
#include "core/Time.h"
#include "core/GameLoop.h"
#include "ECS/Registry.h"
#include "ECS/System.h"

#include "gtest/gtest.h"

using namespace Zorb::Core;
using namespace Zorb::ECS;

class FakeTimeSource : public ITimeSource
{
public:
    double currentSeconds = 0.0;

    double GetSeconds() const override
    {
        return currentSeconds;
    }
};

struct CountingSystem : public ISystem
{
    int   updateCount = 0;
    float lastDelta = 0.0f;

    void Update(Registry& registry, float deltaTime) override
    {
        (void)registry;
        ++updateCount;
        lastDelta = deltaTime;
    }
};

class NeverContinueCondition : public ILoopCondition
{
public:
    bool ShouldContinue() const override
    {
        return false;
    }
};

class FixedTicksCondition : public ILoopCondition
{
public:
    explicit FixedTicksCondition(int maxTicks)
        : m_maxTicks(maxTicks)
    {
    }

    bool ShouldContinue() const override
    {
        if (m_currentTicks >= m_maxTicks)
            return false;

        ++m_currentTicks;
        return true;
    }

    int GetTicks() const { return m_currentTicks; }

private:
    int m_maxTicks = 0;
    mutable int m_currentTicks = 0;
};

class AutoIncrementTimeSource : public ITimeSource
{
public:
    mutable double currentSeconds = 0.0;
    double stepSeconds = 0.01;

    double GetSeconds() const override
    {
        double value = currentSeconds;
        currentSeconds += stepSeconds;
        return value;
    }
};

TEST(CoreGameLoopTests, TickOnceUpdatesSystemsWithDeltaTime)
{
    FakeTimeSource timeSource;
    timeSource.currentSeconds = 0.0;

    Registry        registry;
    SystemScheduler scheduler;
    NeverContinueCondition condition;

    GameLoop loop(timeSource, registry, scheduler, condition);

    auto& system = scheduler.AddSystem<CountingSystem>();
    EXPECT_EQ(0, system.updateCount);

	// first tick: only initializes time, delta = 0
    loop.TickOnce();

    EXPECT_EQ(1, system.updateCount);
    EXPECT_FLOAT_EQ(0.0f, system.lastDelta);
    EXPECT_EQ(0u, loop.GetGameTime().frameNumber);

	// second tick: delta = 0.016
    timeSource.currentSeconds = 0.016;
    loop.TickOnce();

    EXPECT_EQ(2, system.updateCount);
    EXPECT_FLOAT_EQ(0.016f, system.lastDelta);
    EXPECT_EQ(1u, loop.GetGameTime().frameNumber);
}

TEST(CoreGameLoopTests, RunCallsTickUntilConditionStops)
{
	AutoIncrementTimeSource timeSource; // every call to GetSeconds adds 0.01s
    Registry                 registry;
    SystemScheduler          scheduler;

    auto& system = scheduler.AddSystem<CountingSystem>();

	FixedTicksCondition condition(3); // want 3 ticks
    GameLoop loop(timeSource, registry, scheduler, condition);

    loop.Run();

    EXPECT_EQ(3, system.updateCount);
	// after 3 ticks, time should be 0.03s
    EXPECT_EQ(2u, loop.GetGameTime().frameNumber);
}