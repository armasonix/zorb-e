#pragma once
#include <string>

namespace Zorb::Platform
{
    struct WindowSize
    {
        int width = 0;
        int height = 0;

        bool operator==(const WindowSize& other) const = default;
    };

	// abstract interface for window provided by the platform
    class IWindow
    {
    public:
        virtual ~IWindow() = default;

        // processes window events
        virtual void PumpEvents() = 0;

		// window should close
        [[nodiscard]] virtual bool ShouldClose() const = 0;

		// current size of window in pixels
        [[nodiscard]] virtual WindowSize GetSize() const = 0;

        // sets the window title
        virtual void SetTitle(const std::string& title) = 0;
    };
}