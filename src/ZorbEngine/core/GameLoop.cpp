#include "pch.h"
#include "GameLoop.h"

namespace Zorb::Core
{
    GameLoop::GameLoop(ITimeSource& timeSource,
        Zorb::ECS::Registry& registry,
        Zorb::ECS::SystemScheduler& scheduler,
        ILoopCondition& condition)
        : m_timeController(timeSource)
        , m_registry(registry)
        , m_scheduler(scheduler)
        , m_condition(condition)
    {
    }

    void GameLoop::TickOnce()
    {
        m_timeController.Update();

        const GameTime& t = m_timeController.GetGameTime();
        const float     dt = t.deltaSeconds;

        m_scheduler.UpdateAll(m_registry, dt);
    }

    void GameLoop::Run()
    {
        while (m_condition.ShouldContinue())
        {
            TickOnce();
        }
    }
}