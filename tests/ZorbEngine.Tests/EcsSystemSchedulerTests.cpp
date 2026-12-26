#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;

struct TestSystem : public ISystem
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

struct LoggingSystem : public ISystem
{
    int                 id = 0;
    std::vector<int>* logPtr = nullptr;

    LoggingSystem(int id, std::vector<int>* log)
        : id(id), logPtr(log)
    {
    }

    void Update(Registry& registry, float deltaTime) override
    {
        (void)registry;
        (void)deltaTime;
        if (logPtr)
        {
            logPtr->push_back(id);
        }
    }
};

TEST(EcsSystemSchedulerTests, UpdateCallsAllSystemsOnce)
{
    Registry        registry;
    SystemScheduler scheduler;

    auto& s1 = scheduler.AddSystem<TestSystem>();
    auto& s2 = scheduler.AddSystem<TestSystem>();

    EXPECT_EQ(0, s1.updateCount);
    EXPECT_EQ(0, s2.updateCount);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(1, s1.updateCount);
    EXPECT_EQ(1, s2.updateCount);
    EXPECT_FLOAT_EQ(0.016f, s1.lastDelta);
    EXPECT_FLOAT_EQ(0.016f, s2.lastDelta);
}

TEST(EcsSystemSchedulerTests, SystemsAreUpdatedInOrderOfRegistration)
{
    Registry        registry;
    SystemScheduler scheduler;

    std::vector<int> log;

    scheduler.AddSystem<LoggingSystem>(1, &log);
    scheduler.AddSystem<LoggingSystem>(2, &log);
    scheduler.AddSystem<LoggingSystem>(3, &log);

    scheduler.UpdateAll(registry, 0.033f);

    ASSERT_EQ(3u, log.size());
    EXPECT_EQ(1, log[0]);
    EXPECT_EQ(2, log[1]);
    EXPECT_EQ(3, log[2]);
}

TEST(EcsSystemSchedulerTests, CanUpdateMultipleTimes)
{
    Registry        registry;
    SystemScheduler scheduler;

    auto& s = scheduler.AddSystem<TestSystem>();

    scheduler.UpdateAll(registry, 0.010f);
    scheduler.UpdateAll(registry, 0.020f);

    EXPECT_EQ(2, s.updateCount);
    EXPECT_FLOAT_EQ(0.020f, s.lastDelta);
}

TEST(EcsSystemSchedulerTests, UpdateAllDoesNotChangeSystemCount)
{
    Registry        registry;
    SystemScheduler scheduler;

    scheduler.AddSystem<TestSystem>();
    scheduler.AddSystem<TestSystem>();

    const auto before = scheduler.GetSystemCount();
    scheduler.UpdateAll(registry, 0.01f);
    const auto after = scheduler.GetSystemCount();

    EXPECT_EQ(before, after);
}

TEST(EcsSystemSchedulerTests, UpdateAllOnEmptySchedulerIsNoOp)
{
    Registry        registry;
    SystemScheduler scheduler;

    EXPECT_EQ(0u, scheduler.GetSystemCount());

    EXPECT_NO_THROW(scheduler.UpdateAll(registry, 0.016f));

    EXPECT_EQ(0u, scheduler.GetSystemCount());
}