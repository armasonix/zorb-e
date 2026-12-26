#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "Gameplay/CombatRng.h"
#include "Input/Input.h"
#include "World/FovGrid.h"
#include "Audio/AudioBackend.h"

namespace Zorb::Gameplay
{
    // firearm hitscan shooting system
    // listens to attackPressed
    // Single mode fires once
    class FirearmShootSystem : public Zorb::ECS::ISystem
    {
    public:
        void SetInputSource(Zorb::Input::IInputSource* source) noexcept
        {
            m_inputSource = source;
        }

        void SetFovGrid(const Zorb::World::FovGrid* fov) noexcept
        {
            m_fovGrid = fov;
        }

        void RegisterShooter(Zorb::ECS::EntityId id) noexcept
        {
            m_shooter = id;
            m_hasShooter = true;
            m_prevAttackHeld = false;
        }

        void SetRng(CombatRng* rng) noexcept
        {
            if (rng)
                m_rng = rng;
        }

        void SetAudioBackend(Zorb::Audio::IAudioBackend* audio, Zorb::Audio::SoundId shotSound) noexcept
        {
            m_audio = audio;
            m_shotSound = shotSound;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        Zorb::Input::IInputSource* m_inputSource = nullptr;
        const Zorb::World::FovGrid* m_fovGrid = nullptr;
        CombatRng m_defaultRng{};
        CombatRng* m_rng = &m_defaultRng;

        Zorb::Audio::IAudioBackend* m_audio = nullptr;
        Zorb::Audio::SoundId m_shotSound{};

        Zorb::ECS::EntityId m_shooter{};
        bool m_hasShooter = false;
        bool m_prevAttackHeld = false;
    };
}