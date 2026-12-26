#include "pch.h"
#include "Render/OpenGLRenderBackend.h"
#include "gtest/gtest.h"
#include <SDL.h>

using namespace Zorb::Render;

TEST(OpenGLRenderBackendTests, ClearAndPresentDoesNotCrash)
{
    ASSERT_EQ(0, SDL_Init(SDL_INIT_VIDEO)) << SDL_GetError();

    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MAJOR_VERSION, 2);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_MINOR_VERSION, 1);
    SDL_GL_SetAttribute(SDL_GL_CONTEXT_PROFILE_MASK, SDL_GL_CONTEXT_PROFILE_COMPATIBILITY);

    SDL_Window* window = SDL_CreateWindow(
        "OpenGL Render Test",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        320,
        240,
        SDL_WINDOW_OPENGL | SDL_WINDOW_HIDDEN);

    ASSERT_NE(nullptr, window);

    OpenGLRenderBackend backend(window);

    backend.BeginFrame();
    backend.Clear(Color::Black());
    backend.DrawFilledRect(RectF{ 10.0f, 10.0f, 40.0f, 30.0f }, Color::Green());
    backend.EndFrame();

    SDL_DestroyWindow(window);
    SDL_Quit();
}