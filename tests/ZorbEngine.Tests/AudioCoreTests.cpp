#include "pch.h"
#include "Audio/AudioBackend.h"
#include "gtest/gtest.h"
#include <vector>

using namespace Zorb::Audio;

namespace
{
    struct PlayedSound
    {
        SoundId id;
        float   volume;
    };

    class FakeAudioBackend : public IAudioBackend
    {
    public:
        void PlaySound(SoundId id, float volume) override
        {
            calls.push_back(PlayedSound{ id, volume });
        }

        void PlayMusic(SoundId id, float volume) override
        {
            musicCalls.push_back(PlayedSound{ id, volume });
        }

        void StopAllSounds() override
        {
            stoppedAll = true;
        }

        void SetMasterVolume(float volume) override
        {
            masterVolume = volume;
        }

        std::vector<PlayedSound> calls;
        std::vector<PlayedSound> musicCalls;
        bool   stoppedAll = false;
        float  masterVolume = 1.0f;
    };
}

TEST(AudioCoreTests, FakeBackendRecordsPlaySoundCalls)
{
    FakeAudioBackend backend;

    backend.PlaySound(SoundId{ 1 }, 0.5f);
    backend.PlaySound(SoundId{ 2 }, 1.0f);

    ASSERT_EQ(2u, backend.calls.size());
    EXPECT_EQ(SoundId{ 1 }, backend.calls[0].id);
    EXPECT_FLOAT_EQ(0.5f, backend.calls[0].volume);

    EXPECT_EQ(SoundId{ 2 }, backend.calls[1].id);
    EXPECT_FLOAT_EQ(1.0f, backend.calls[1].volume);
}

TEST(AudioCoreTests, FakeBackendRecordsPlayMusicAndStopAll)
{
    FakeAudioBackend backend;

    backend.PlayMusic(SoundId{ 10 }, 0.8f);
    backend.StopAllSounds();

    ASSERT_EQ(1u, backend.musicCalls.size());
    EXPECT_EQ(SoundId{ 10 }, backend.musicCalls[0].id);
    EXPECT_FLOAT_EQ(0.8f, backend.musicCalls[0].volume);

    EXPECT_TRUE(backend.stoppedAll);
}

TEST(AudioCoreTests, FakeBackendTracksMasterVolume)
{
    FakeAudioBackend backend;

    backend.SetMasterVolume(0.25f);
    EXPECT_FLOAT_EQ(0.25f, backend.masterVolume);

    backend.SetMasterVolume(1.0f);
    EXPECT_FLOAT_EQ(1.0f, backend.masterVolume);
}