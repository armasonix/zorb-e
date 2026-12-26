#include "pch.h"
#include "SDL2Window.h"
#include <SDL.h>
#include <stdexcept>
#include <string>

namespace Zorb::Platform
{
    SDL2Window::SDL2Window(const std::string& title, WindowSize size)
    {
		// initialize video subsystem if not already initialized
        if ((SDL_WasInit(SDL_INIT_VIDEO) & SDL_INIT_VIDEO) == 0)
        {
            if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0)
            {
                throw std::runtime_error(std::string("SDL_InitSubSystem(SDL_INIT_VIDEO) failed: ") +
                    SDL_GetError());
            }
        }

        m_window = SDL_CreateWindow(
            title.c_str(),
            SDL_WINDOWPOS_CENTERED,
            SDL_WINDOWPOS_CENTERED,
            size.width,
            size.height,
            SDL_WINDOW_SHOWN
        );

        if (!m_window)
        {
            throw std::runtime_error(std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        }
    }

    SDL2Window::~SDL2Window()
    {
        if (m_window)
        {
            SDL_DestroyWindow(m_window);
            m_window = nullptr;
        }

		// end video subsystem
        SDL_QuitSubSystem(SDL_INIT_VIDEO);
    }

    void SDL2Window::PumpEvents()
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            switch (e.type)
            {
            case SDL_QUIT:
                m_shouldClose = true;
                break;

            case SDL_WINDOWEVENT:
                if (e.window.event == SDL_WINDOWEVENT_CLOSE &&
                    e.window.windowID == SDL_GetWindowID(m_window))
                {
                    m_shouldClose = true;
                }
                break;

            default:
                break;
            }
        }
    }

    bool SDL2Window::ShouldClose() const
    {
        return m_shouldClose;
    }

    WindowSize SDL2Window::GetSize() const
    {
        int w = 0;
        int h = 0;
        SDL_GetWindowSize(m_window, &w, &h);
        return WindowSize{ w, h };
    }

    void SDL2Window::SetTitle(const std::string& title)
    {
        if (m_window)
        {
            SDL_SetWindowTitle(m_window, title.c_str());
        }
    }
}