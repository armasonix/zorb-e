#include "pch.h"
#include "OpenGLRenderBackend.h"
#include <windows.h>
#include <SDL.h>
#include <SDL_opengl.h>
#include <stdexcept>
#include <string>

#ifdef DrawText
#undef DrawText
#endif

namespace Zorb::Render
{
    OpenGLRenderBackend::OpenGLRenderBackend(SDL_Window* window)
        : m_window(window)
    {
        if (!m_window)
            throw std::invalid_argument("OpenGLRenderBackend requires non-null SDL_Window*");

        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
        SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);
        SDL_GL_SetAttribute(SDL_GL_DOUBLEBUFFER, 1);

        if (!SDL_GL_CreateContext(m_window))
            throw std::runtime_error(std::string("SDL_GL_CreateContext failed: ") + SDL_GetError());

        InitGlObjects();
    }

    OpenGLRenderBackend::~OpenGLRenderBackend()
    {
        ShutdownGlObjects();
        if (m_window)
        {
            SDL_GL_DeleteContext(SDL_GL_GetCurrentContext());
        }
    }

    void OpenGLRenderBackend::InitGlObjects()
    {
        glEnable(GL_BLEND);
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void OpenGLRenderBackend::ShutdownGlObjects()
    {
    }

    void OpenGLRenderBackend::BeginFrame()
    {
        int w = 0;
        int h = 0;
        SDL_GL_GetDrawableSize(m_window, &w, &h);
        glViewport(0, 0, w, h);

        glMatrixMode(GL_PROJECTION);
        glLoadIdentity();
        glOrtho(0.0, static_cast<double>(w), static_cast<double>(h), 0.0, -1.0, 1.0);
        glMatrixMode(GL_MODELVIEW);
        glLoadIdentity();
    }

    void OpenGLRenderBackend::Clear(const Color& color)
    {
        glClearColor(color.r, color.g, color.b, color.a);
        glClear(GL_COLOR_BUFFER_BIT);
    }

    void OpenGLRenderBackend::DrawColorRect(const RectF& rect, const Color& color)
    {
        glColor4f(color.r, color.g, color.b, color.a);
        glBegin(GL_QUADS);
        glVertex2f(rect.x, rect.y);
        glVertex2f(rect.x + rect.width, rect.y);
        glVertex2f(rect.x + rect.width, rect.y + rect.height);
        glVertex2f(rect.x, rect.y + rect.height);
        glEnd();
    }

    void OpenGLRenderBackend::DrawFilledRect(const RectF& rect, const Color& color)
    {
        DrawColorRect(rect, color);
    }

    void OpenGLRenderBackend::DrawSprite(std::uint32_t textureId,
        const RectF& rect,
        const Color& tint)
    {
        (void)textureId;
        DrawColorRect(rect, tint);
    }

    void OpenGLRenderBackend::DrawText(const std::string& /*text*/,
        float /*x*/,
        float /*y*/,
        const Color& /*color*/)
    {
    }

    void OpenGLRenderBackend::EndFrame()
    {
        SDL_GL_SwapWindow(m_window);
    }
}