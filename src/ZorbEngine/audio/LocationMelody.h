#pragma once

namespace Zorb::Audio
{
    struct MelodyStep
    {
        float leadHz = 0.0f;
        float bassHz = 0.0f;
        float duty = 0.5f;
    };

    struct LocationMelody
    {
        static constexpr int kSteps = 16;
        float samplesPerStep = 8000.0f;
        MelodyStep steps[kSteps]{};
    };

    inline LocationMelody MakeLocationMelody(int missionId) noexcept
    {
        LocationMelody melody{};

        if (missionId == 1)
        {
            // forest
            melody.samplesPerStep = 15000.0f;
            const float lead[16] = {
                196.0f, 220.0f, 246.9f, 220.0f,
                293.7f, 246.9f, 220.0f, 196.0f,
                174.6f, 196.0f, 220.0f, 246.9f,
                220.0f, 196.0f, 174.6f, 164.8f
            };
            const float bass[16] = {
                98.0f, 0.0f, 82.4f, 0.0f,
                110.0f, 0.0f, 98.0f, 0.0f,
                87.3f, 0.0f, 98.0f, 0.0f,
                82.4f, 0.0f, 73.4f, 0.0f
            };
            for (int i = 0; i < LocationMelody::kSteps; ++i)
            {
                melody.steps[i].leadHz = lead[i];
                melody.steps[i].bassHz = bass[i];
                melody.steps[i].duty = 0.5f;
            }
        }
        else if (missionId == 2)
        {
            // warehouse
            melody.samplesPerStep = 6200.0f;
            const float lead[16] = {
                0.0f, 392.0f, 0.0f, 0.0f,
                349.2f, 0.0f, 0.0f, 311.1f,
                0.0f, 0.0f, 415.3f, 0.0f,
                0.0f, 349.2f, 0.0f, 293.7f
            };
            const float bass[16] = {
                55.0f, 55.0f, 73.4f, 55.0f,
                49.0f, 49.0f, 65.4f, 49.0f,
                61.7f, 55.0f, 41.2f, 55.0f,
                73.4f, 49.0f, 55.0f, 41.2f
            };
            for (int i = 0; i < LocationMelody::kSteps; ++i)
            {
                melody.steps[i].leadHz = lead[i];
                melody.steps[i].bassHz = bass[i];
                melody.steps[i].duty = 0.18f;
            }
        }
        else
        {
            // city
            melody.samplesPerStep = 7200.0f;
            const float lead[16] = {
                220.0f, 261.6f, 329.6f, 392.0f,
                349.2f, 329.6f, 261.6f, 220.0f,
                196.0f, 233.1f, 293.7f, 349.2f,
                329.6f, 293.7f, 246.9f, 196.0f
            };
            const float bass[16] = {
                110.0f, 0.0f, 0.0f, 0.0f,
                87.3f, 0.0f, 0.0f, 0.0f,
                98.0f, 0.0f, 0.0f, 0.0f,
                82.4f, 0.0f, 0.0f, 0.0f
            };
            for (int i = 0; i < LocationMelody::kSteps; ++i)
            {
                melody.steps[i].leadHz = lead[i];
                melody.steps[i].bassHz = bass[i];
                melody.steps[i].duty = 0.25f;
            }
        }

        return melody;
    }
}