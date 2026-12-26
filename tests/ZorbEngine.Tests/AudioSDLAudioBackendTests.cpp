#include "pch.h"
#include "Audio/AudioBackend.h"
#include "Audio/SDLAudioBackend.h"
#include "gtest/gtest.h"
#include <SDL.h>

using namespace Zorb::Audio;

TEST(SDLAudioBackendTests, CanBeConstructedAndDestroyed)
{
    // guarantee the initialization of SDL if it is not already there.
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0)
    {
        ASSERT_EQ(0, SDL_InitSubSystem(SDL_INIT_AUDIO)) << SDL_GetError();
    }

    EXPECT_NO_THROW({
        SDLAudioBackend backend;
        });
}

TEST(SDLAudioBackendTests, PlayFunctionsDoNotCrash)
{
    if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0)
    {
        ASSERT_EQ(0, SDL_InitSubSystem(SDL_INIT_AUDIO)) << SDL_GetError();
    }

    SDLAudioBackend backend;

    EXPECT_NO_FATAL_FAILURE({
        backend.SetMasterVolume(1.0f);
        backend.PlaySound(SoundId{ 1 }, 0.8f);
        backend.PlayMusic(SoundId{ 2 }, 0.5f);
        backend.StopAllSounds();
        });
}