#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Gameplay/Components.h"
#include "Input/Input.h"

namespace Zorb::Gameplay
{
    // game flow state shared between systems and demo
    struct GameFlowState
    {
        bool isGameOver = false;
        bool restartRequested = false;

        void Reset() noexcept
        {
            isGameOver = false;
            restartRequested = false;
        }

        void ClearRestartRequest() noexcept
        {
            restartRequested = false;
        }
    };

    // game flow system detects when the player is dead
    class GameFlowSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit GameFlowSystem(GameFlowState& state)
            : m_state(state)
        {}

        void SetInputSource(Zorb::Input::IInputSource* source) noexcept
        {
            m_inputSource = source;
        }

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        GameFlowState& m_state;
        Zorb::Input::IInputSource* m_inputSource = nullptr;
        Zorb::ECS::EntityId        m_player{};
        bool                       m_hasPlayer = false;
        bool                       m_wasConfirmPressed = false;
    };
}