#pragma once
#include "Time.h"
#include "ECS/Registry.h"
#include "ECS/System.h"

namespace Zorb::Core
{
	// allows to test Run() by controlling the number of loop steps
    class ILoopCondition
    {
    public:
        virtual ~ILoopCondition() = default;

		// return true when loop should continue
        virtual bool ShouldContinue() const = 0;
    };

	// on each step:
    // updates GameTime with TimeController
    // set deltaTime in SystemScheduler.
    class GameLoop
    {
    public:
        GameLoop(ITimeSource& timeSource,
            Zorb::ECS::Registry& registry,
            Zorb::ECS::SystemScheduler& scheduler,
            ILoopCondition& condition);

        // one loop step = one frame
        void TickOnce();

		// full loop calling TickOnce until ShouldContinue() == true
        void Run();

		// access current game time.
        const GameTime& GetGameTime() const noexcept { return m_timeController.GetGameTime(); }

    private:
        TimeController          m_timeController;
        Zorb::ECS::Registry& m_registry;
        Zorb::ECS::SystemScheduler& m_scheduler;
        ILoopCondition& m_condition;
    };
}