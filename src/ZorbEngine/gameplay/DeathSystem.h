#pragma once
#include "ECS/System.h"
#include "Audio/AudioBackend.h"
#include "Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    class DeathSystem : public Zorb::ECS::ISystem
    {
    public:
        void RegisterEntity(Zorb::ECS::EntityId id)
        {
            m_entities.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

        void SetAudioBackend(Zorb::Audio::IAudioBackend* backend,
            Zorb::Audio::SoundId deathSound) noexcept
        {
            m_audio = backend;
            m_deathSound = deathSound;
        }

    private:
        std::vector<Zorb::ECS::EntityId> m_entities;

        Zorb::Audio::IAudioBackend* m_audio = nullptr;
        Zorb::Audio::SoundId        m_deathSound{};
        bool                        m_playerDeathSoundPlayed = false;
    };
}