#include "pch.h"
#include "ExtractionDemoEntry.h"
#include "core/Logger.h"
#include <SDL.h>
#include <string>

int main(int argc, char* argv[])
{
    (void)argc;
    (void)argv;

    if (!Zorb::Core::InitializeGameLogger("logs"))
    {
        Zorb::Core::LogError("Failed to initialize session logger; continuing with console fallback");
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO) != 0)
    {
        Zorb::Core::ReportCritical(
            std::string("SDL_Init failed: ") + SDL_GetError());
        Zorb::Core::ShutdownGameLogger();
        return 1;
    }

    const int windowWidth = 1280;
    const int windowHeight = 720;

    SDL_Window* sdlWindow = SDL_CreateWindow(
        "Zorb Engine Demo - Survival Slice",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        windowWidth,
        windowHeight,
        SDL_WINDOW_SHOWN);

    if (!sdlWindow)
    {
        Zorb::Core::ReportCritical(
            std::string("SDL_CreateWindow failed: ") + SDL_GetError());
        SDL_Quit();
        Zorb::Core::ShutdownGameLogger();
        return 1;
    }

    Zorb::Core::LogInfo(
        "Demo window created " + std::to_string(windowWidth) + "x" + std::to_string(windowHeight));

    int result = 1;
    try
    {
        result = Zorb::Demo::RunExtractionDemo(
            sdlWindow,
            windowWidth,
            windowHeight);
    }
    catch (const std::exception& ex)
    {
        Zorb::Core::ReportCritical(
            std::string("Unhandled exception in demo: ") + ex.what()
            + "; returning to shutdown");
        result = 1;
    }
    catch (...)
    {
        Zorb::Core::ReportCritical("Unhandled unknown exception in demo; returning to shutdown");
        result = 1;
    }

    SDL_DestroyWindow(sdlWindow);
    SDL_Quit();
    Zorb::Core::ShutdownGameLogger();
    return result;
}
