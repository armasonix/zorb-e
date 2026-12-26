#pragma once
#include "AudioBackend.h"
#include <memory>

namespace Zorb::Audio
{
    // SDL2 mixer
    class SDLAudioBackend : public IAudioBackend
    {
    public:
        SDLAudioBackend();
        ~SDLAudioBackend() override;

        void PlaySound(SoundId id, float volume) override;
        void PlayMusic(SoundId id, float volume) override;
        void StopAllSounds() override;
        void SetMasterVolume(float volume) override;

    private:
        struct MixState;
        std::unique_ptr<MixState> m_mix;
        float m_masterVolume = 1.0f;
    };
}