#pragma once
#include <cstdint>

namespace Zorb::Core
{
	// snapshot of the game time at a certain frame.
    struct GameTime
    {
        float        deltaSeconds = 0.0f;  // time of frame
        double       totalSeconds = 0.0;   // sum of time
		std::uint64_t frameNumber = 0;     // frame count
    };

	// abstract source of time
    class ITimeSource
    {
    public:
        virtual ~ITimeSource() = default;

		// current time in seconds
        virtual double GetSeconds() const = 0;
    };

	// game time controller stores GameTime
	// first Update() initializes last time from source, sets delta to 0
	// laster Update() computes delta from source, accumulates total time and frame count
    class TimeController
    {
    public:
        explicit TimeController(ITimeSource& source);

		// game time reset to zero.
        void Reset();

		// update game time from the time source
        void Update();

		// current game time snapshot
        const GameTime& GetGameTime() const noexcept { return m_time; }

    private:
        ITimeSource& m_source;
        bool         m_hasLastTime = false;
        double       m_lastSeconds = 0.0;
        GameTime     m_time;
    };
}