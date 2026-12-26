#include "pch.h"
#include "Gameplay/GameFlowSystem.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::Input::InputState;

    void GameFlowSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        if (!m_state.isGameOver)
        {
            auto* health = registry.GetComponent<Health>(m_player);
            auto* playerTag = registry.GetComponent<PlayerTag>(m_player);

            if (!health || !playerTag)
            {
                return;
            }

            if (health->current <= 0 || registry.HasComponent<DeadTag>(m_player))
            {
                m_state.isGameOver = true;
            }
        }

        // without input source no continuing
        if (!m_inputSource)
            return;

        InputState state = m_inputSource->GetState();
        const bool confirmPressed = state.confirm;
        const bool confirmJustPressed = confirmPressed && !m_wasConfirmPressed;
        m_wasConfirmPressed = confirmPressed;

        if (m_state.isGameOver && confirmJustPressed)
        {
            m_state.restartRequested = true;
        }
    }
}