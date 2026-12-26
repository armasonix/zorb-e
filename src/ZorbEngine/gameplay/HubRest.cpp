#include "pch.h"
#include "HubRest.h"
#include "Components.h"
#include <algorithm>

namespace Zorb::Gameplay
{
    namespace
    {
        constexpr float kSecondsPerHour = 3600.0f;
        // imple parameterization: how much HP is healed per hour of rest.
        // at max=10 and restHours=8 => +8 HP (full heal).
        constexpr float kHubHpRegenPerHour = 1.0f;

        inline int ClampInt(int v, int lo, int hi) noexcept
        {
            if (v < lo) return lo;
            if (v > hi) return hi;
            return v;
        }
    }

    void ApplyHubRest(Health& health,
        StatusEffects& status,
        float restHours)
    {
        if (restHours <= 0.0f)
        {
            // zero or neg rest not change the state
            return;
        }


        if (health.max > 0 && health.current < health.max)
        {
            const int missingHp = health.max - health.current;

            const float regenFloat = restHours * kHubHpRegenPerHour;
            // truncate to int
            int regen = static_cast<int>(regenFloat);
            if (regen < 0)
                regen = 0;

            if (regen > missingHp)
                regen = missingHp;

            health.current += regen;
            health.current = ClampInt(health.current, 0, health.max);
        }


        const float restSeconds = restHours * kSecondsPerHour;

        for (auto& effect : status.active)
        {
            effect.timeLeftSeconds -= restSeconds;
            if (effect.timeLeftSeconds < 0.0f)
            {
                effect.timeLeftSeconds = 0.0f;
                effect.intensity = 0.0f;
            }
        }

        status.active.erase(
            std::remove_if(status.active.begin(), status.active.end(),
                [](const StatusEffect& e)
                {
                    return e.timeLeftSeconds <= 0.0f;
                }),
            status.active.end());
    }
}