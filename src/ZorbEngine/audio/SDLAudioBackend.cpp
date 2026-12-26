#include "pch.h"
#include "SDLAudioBackend.h"
#include "LocationMelody.h"
#include "core/Logger.h"
#include <SDL.h>
#include <cmath>
#include <cstdint>
#include <string>
#include <vector>

namespace Zorb::Audio
{
    namespace
    {
        constexpr int kSampleRate = 44100;
        constexpr int kOneShotSamples = 2205;

        float Pulse(double phase, float duty) noexcept
        {
            const double wrapped = phase - std::floor(phase);
            const float width = (duty < 0.05f) ? 0.05f : (duty > 0.5f ? 0.5f : duty);
            return (wrapped < width) ? 0.2f : -0.12f;
        }
    }

    struct SDLAudioBackend::MixState
    {
        SDL_AudioDeviceID device = 0;
        bool musicOn = false;
        int musicId = 0;
        float musicVolume = 0.35f;
        double leadPhase = 0.0;
        double bassPhase = 0.0;
        int step = 0;
        double stepCursor = 0.0;
        LocationMelody melody{};
        std::vector<float> oneShot;
        std::size_t oneShotPos = 0;

        static void Callback(void* userdata, Uint8* stream, int len)
        {
            auto* mix = static_cast<MixState*>(userdata);
            float* out = reinterpret_cast<float*>(stream);
            const int frames = len / static_cast<int>(sizeof(float));
            for (int i = 0; i < frames; ++i)
            {
                float sample = 0.0f;
                if (mix->musicOn)
                {
                    if (mix->stepCursor >= mix->melody.samplesPerStep)
                    {
                        mix->stepCursor = 0.0;
                        mix->step = (mix->step + 1) % LocationMelody::kSteps;
                    }
                    const MelodyStep& note = mix->melody.steps[mix->step];
                    if (note.leadHz > 0.0f)
                    {
                        sample += Pulse(mix->leadPhase, note.duty) * mix->musicVolume;
                        mix->leadPhase += static_cast<double>(note.leadHz) / static_cast<double>(kSampleRate);
                    }
                    if (note.bassHz > 0.0f)
                    {
                        sample += Pulse(mix->bassPhase, 0.5f) * mix->musicVolume * 0.55f;
                        mix->bassPhase += static_cast<double>(note.bassHz) / static_cast<double>(kSampleRate);
                    }
                    mix->stepCursor += 1.0;
                }
                if (mix->oneShotPos < mix->oneShot.size())
                {
                    sample += mix->oneShot[mix->oneShotPos];
                    ++mix->oneShotPos;
                }
                if (sample > 1.0f) sample = 1.0f;
                if (sample < -1.0f) sample = -1.0f;
                out[i] = sample;
            }
        }
    };

    SDLAudioBackend::SDLAudioBackend()
        : m_mix(std::make_unique<MixState>())
    {
        if ((SDL_WasInit(SDL_INIT_AUDIO) & SDL_INIT_AUDIO) == 0)
        {
            if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0)
            {
                Zorb::Core::ReportCritical(
                    std::string("SDL_InitSubSystem(SDL_INIT_AUDIO) failed: ") + SDL_GetError()
                    + "; continuing without audio");
                return;
            }
        }

        SDL_AudioSpec want{};
        want.freq = kSampleRate;
        want.format = AUDIO_F32;
        want.channels = 1;
        want.samples = 1024;
        want.callback = &MixState::Callback;
        want.userdata = m_mix.get();

        SDL_AudioSpec got{};
        m_mix->device = SDL_OpenAudioDevice(nullptr, 0, &want, &got, 0);
        if (m_mix->device != 0)
        {
            SDL_PauseAudioDevice(m_mix->device, 0);
        }
        else
        {
            Zorb::Core::ReportCritical(
                std::string("SDL_OpenAudioDevice failed: ") + SDL_GetError()
                + "; continuing muted");
        }
    }

    SDLAudioBackend::~SDLAudioBackend()
    {
        if (m_mix && m_mix->device != 0)
        {
            SDL_CloseAudioDevice(m_mix->device);
            m_mix->device = 0;
        }
    }

    void SDLAudioBackend::PlaySound(SoundId id, float volume)
    {
        if (!m_mix)
            return;
        if (volume < 0.0f) volume = 0.0f;
        if (volume > 1.0f) volume = 1.0f;
        volume *= m_masterVolume;

        const float hz = 180.0f + static_cast<float>(id.value) * 90.0f;
        std::vector<float> tone(static_cast<std::size_t>(kOneShotSamples));
        for (int i = 0; i < kOneShotSamples; ++i)
        {
            const float env = 1.0f - (static_cast<float>(i) / static_cast<float>(kOneShotSamples));
            const float t = static_cast<float>(i) / static_cast<float>(kSampleRate);
            tone[static_cast<std::size_t>(i)] =
                ((std::fmod(t * hz, 1.0f) < 0.5f) ? 1.0f : -1.0f) * volume * env * 0.35f;
        }

        if (m_mix->device != 0)
            SDL_LockAudioDevice(m_mix->device);
        m_mix->oneShot = std::move(tone);
        m_mix->oneShotPos = 0;
        if (m_mix->device != 0)
            SDL_UnlockAudioDevice(m_mix->device);
    }

    void SDLAudioBackend::PlayMusic(SoundId id, float volume)
    {
        if (!m_mix)
            return;
        if (volume < 0.0f) volume = 0.0f;
        if (volume > 1.0f) volume = 1.0f;

        if (m_mix->device != 0)
            SDL_LockAudioDevice(m_mix->device);
        m_mix->musicOn = true;
        m_mix->musicId = id.value;
        m_mix->musicVolume = volume * m_masterVolume;
        m_mix->leadPhase = 0.0;
        m_mix->bassPhase = 0.0;
        m_mix->step = 0;
        m_mix->stepCursor = 0.0;
        m_mix->melody = MakeLocationMelody(id.value);
        if (m_mix->device != 0)
            SDL_UnlockAudioDevice(m_mix->device);
    }

    void SDLAudioBackend::StopAllSounds()
    {
        if (!m_mix)
            return;
        if (m_mix->device != 0)
            SDL_LockAudioDevice(m_mix->device);
        m_mix->musicOn = false;
        m_mix->oneShot.clear();
        m_mix->oneShotPos = 0;
        if (m_mix->device != 0)
            SDL_UnlockAudioDevice(m_mix->device);
    }

    void SDLAudioBackend::SetMasterVolume(float volume)
    {
        if (volume < 0.0f) volume = 0.0f;
        if (volume > 1.0f) volume = 1.0f;
        m_masterVolume = volume;
    }
}