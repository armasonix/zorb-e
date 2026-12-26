#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "NoiseModel.h"
#include "Input/Input.h"
#include "Audio/AudioBackend.h"
#include "World/TileMap.h"
#include "Gameplay/CombatRng.h"
#include <vector>
#include <cmath>

namespace Zorb::Gameplay
{
    // player melee attack system
    // listen attackHeld
    // on new press attacks targets within meleeRange creating damage on them
    class PlayerAttackSystem : public Zorb::ECS::ISystem
    {
    public:
        PlayerAttackSystem(int damagePerHit = 1, float meleeRange = 1.0f)
            : m_damagePerHit(damagePerHit)
            , m_meleeRange(meleeRange)
        {}

        void SetInputSource(Zorb::Input::IInputSource* source) noexcept
        {
            m_inputSource = source;
        }

        void SetTileMap(const Zorb::World::TileMap* map) noexcept
        {
            m_tileMap = map;
        }

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // registers entity as potential attack target
        void RegisterTarget(Zorb::ECS::EntityId id)
        {
            m_targets.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

        void SetAudioBackend(Zorb::Audio::IAudioBackend* backend,
            Zorb::Audio::SoundId hitSound) noexcept
        {
            m_audio = backend;
            m_hitSound = hitSound;
        }

        void SetNoiseBuffer(Zorb::Gameplay::NoiseBuffer* buffer) noexcept
        {
            m_noise = buffer;
        }

    private:
        Zorb::Input::IInputSource* m_inputSource = nullptr;

        Zorb::Audio::IAudioBackend* m_audio = nullptr;
        Zorb::Audio::SoundId        m_hitSound{};
        CombatRng                   m_rng{};

        const Zorb::World::TileMap* m_tileMap = nullptr;

        Zorb::ECS::EntityId m_player{};
        bool                m_hasPlayer = false;

        std::vector<Zorb::ECS::EntityId> m_targets;

        int   m_damagePerHit = 1;
        float m_meleeRange = 1.0f;

        bool  m_wasAttackPressed = false;

        static bool IsInMeleeRange(const Position& a, const Position& b, float range) noexcept
        {
            const float dx = std::fabs(a.x - b.x);
            const float dy = std::fabs(a.y - b.y);
            return (dx + dy) <= range;
        }

        static bool IsAdjacentManhattan1(const Position& a, const Position& b) noexcept
        {
            const float dx = std::fabs(a.x - b.x);
            const float dy = std::fabs(a.y - b.y);
            return (dx + dy) <= 1.0f && (dx + dy) > 0.0f;
        }

        bool HasClearMeleeLine(const Position& playerPos, const Position& targetPos) const noexcept
        {
            if (!m_tileMap)
                return true;

            const int px = static_cast<int>(std::floor(playerPos.x));
            const int py = static_cast<int>(std::floor(playerPos.y));
            const int tx = static_cast<int>(std::floor(targetPos.x));
            const int ty = static_cast<int>(std::floor(targetPos.y));

            if (!m_tileMap->IsWalkable(px, py))
                return false;
            if (!m_tileMap->IsWalkable(tx, ty))
                return false;

            return true;
        }

        Zorb::Gameplay::NoiseBuffer* m_noise = nullptr;
    };
}