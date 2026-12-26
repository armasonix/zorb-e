#pragma once
#include "Window.h"
#include <string>

// fwd declaration SDL_Window to avoid pulling SDL.h into the header
struct SDL_Window;

namespace Zorb::Platform
{
	/// implementation of IWindow using SDL2
    class SDL2Window : public IWindow
    {
    public:
        SDL2Window(const std::string& title, WindowSize size);
        ~SDL2Window() override;

        void        PumpEvents() override;
        bool        ShouldClose() const override;
        WindowSize  GetSize() const override;
        void        SetTitle(const std::string& title) override;

		/// access to the native SDL_Window handle
        SDL_Window* GetNativeHandle() const noexcept { return m_window; }

    private:
        SDL_Window* m_window = nullptr;
        bool        m_shouldClose = false;
    };
}