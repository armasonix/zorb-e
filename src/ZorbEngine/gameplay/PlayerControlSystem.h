#pragma once
#include "ECS/System.h"
#include "NoiseModel.h"
#include "Components.h"
#include "Input/Input.h"
#include <vector>

namespace Zorb::Gameplay
{
	// player control system
	// listens to input source and updates player entities velocities accordingly
    class PlayerControlSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit PlayerControlSystem(float moveSpeed = 100.0f);

		// sets input source for the system
        void SetInputSource(Zorb::Input::IInputSource* source) noexcept;

		// registers player entity to be controlled
        void RegisterPlayer(Zorb::ECS::EntityId id);

        // per-frame noise sink shared NoiseBuffer
        void SetNoiseBuffer(Zorb::Gameplay::NoiseBuffer* buffer) noexcept
        {
            m_noise = buffer;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_players;
        Zorb::Input::IInputSource* m_inputSource = nullptr;
        float m_moveSpeed = 0.0f;
        Zorb::Gameplay::NoiseBuffer* m_noise = nullptr;

        // sneak toggle state and edge detector
        bool m_sneakEnabled = false;
        bool m_prevToggleSneak = false;
    };
}