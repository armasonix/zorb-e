#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Audio/AudioBackend.h"
#include "Components.h"
#include <vector>
#include <cmath>

namespace Zorb::Gameplay
{
    struct RaidLoadout;
    // enemy melee attack system
    // checks the distance between the enemy and the player
    // when in meleeRange, creates Damage on the player
    class EnemyAttackSystem : public Zorb::ECS::ISystem
    {
    public:
        EnemyAttackSystem(int damagePerHit = 1, float meleeRange = 1.0f)
            : m_damagePerHit(damagePerHit)
            , m_meleeRange(meleeRange)
        {
        }

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void RegisterEnemy(Zorb::ECS::EntityId id)
        {
            m_enemies.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

        void SetAudioBackend(Zorb::Audio::IAudioBackend* backend,
            Zorb::Audio::SoundId hitSound) noexcept
        {
            m_audio = backend;
            m_hitSound = hitSound;
        }

        void SetLoadout(RaidLoadout* loadout) noexcept
        {
            m_loadout = loadout;
        }

    private:
        Zorb::ECS::EntityId              m_player{};

        Zorb::Audio::IAudioBackend* m_audio = nullptr;
        Zorb::Audio::SoundId        m_hitSound{};
        RaidLoadout*                m_loadout = nullptr;

        bool                             m_hasPlayer = false;
        std::vector<Zorb::ECS::EntityId> m_enemies;
        int                              m_damagePerHit = 1;
        float                            m_meleeRange = 1.0f;

        static bool IsInMeleeRange(const Position& a, const Position& b, float range) noexcept
        {
            const float dx = std::fabs(a.x - b.x);
            const float dy = std::fabs(a.y - b.y);
            // similar to PlayerAttackSystem
            return (dx + dy) <= range;
        }
    };
}