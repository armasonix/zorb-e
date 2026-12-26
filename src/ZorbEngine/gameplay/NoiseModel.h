#pragma once
#include <vector>

namespace Zorb::Gameplay
{
    // kind of noise source for debugging
    enum class NoiseSourceType
    {
        Generic,
        Footstep,
        Attack
        // TODO Gunshot, Explosion...
    };

    // single noise event in world space
    // position in world units or tile coords
    struct NoiseEvent
    {
        float x = 0.0f;
        float y = 0.0f;
        float radius = 0.0f;      // maximum propagation radius
        float strength = 1.0f;    // relative loudness for tuning
        NoiseSourceType type = NoiseSourceType::Generic;
    };

    // per-frame noise buffer cleared at the start of frame
    // player and other systems push NoiseEvent entries during frame
    // aiPerceptionSystem reads it for update hearing flags
    class NoiseBuffer
    {
    public:
        void Clear() noexcept
        {
            m_events.clear();
        }

        void Add(const NoiseEvent& evt)
        {
            m_events.push_back(evt);
        }

        [[nodiscard]] bool Empty() const noexcept
        {
            return m_events.empty();
        }

        [[nodiscard]] const std::vector<NoiseEvent>& GetEvents() const noexcept
        {
            return m_events;
        }

    private:
        std::vector<NoiseEvent> m_events;
    };

    // footstep noise
    // walking small radius local to few tiles
    // running more larger radius, attracts nearby groups
    inline NoiseEvent MakeFootstepNoise(float x, float y, bool running) noexcept
    {
        NoiseEvent evt;
        evt.x = x;
        evt.y = y;
        evt.type = NoiseSourceType::Footstep;

        if (running)
        {
            // loud movement mid-range radius boosted strength
            evt.radius = 6.0f;
            evt.strength = 1.5f;
        }
        else
        {
            // walking shorter reach below strong noise threshold
            evt.radius = 3.0f;
            evt.strength = 0.5f;
        }

        return evt;
    }

    // melee attack noise
    // loud as running
    // used for hits, and similar cqb
    inline NoiseEvent MakeAttackNoise(float x, float y) noexcept
    {
        NoiseEvent evt;
        evt.x = x;
        evt.y = y;
        evt.type = NoiseSourceType::Attack;

        // medium-high radius similar to running
        evt.radius = 6.0f;
        evt.strength = 2.0f;

        return evt;
    }
}