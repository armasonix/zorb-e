#pragma once

namespace Zorb::Audio
{
    // handle for a sound or music asset
    struct SoundId
    {
        int value = -1;

        bool operator==(const SoundId& other) const = default;
        bool operator!=(const SoundId& other) const = default;
    };

    // abstract audio backend interface
    class IAudioBackend
    {
    public:
        virtual ~IAudioBackend() = default;

        // one-shot sound effect
        virtual void PlaySound(SoundId id, float volume) = 0;

        // music track
        virtual void PlayMusic(SoundId id, float volume) = 0;

        // stops all currently playing sounds and music
        virtual void StopAllSounds() = 0;

        // global master volume [0..1]
        virtual void SetMasterVolume(float volume) = 0;
    };
}