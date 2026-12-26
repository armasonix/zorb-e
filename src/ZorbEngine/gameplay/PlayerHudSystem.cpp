#include "pch.h"
#include "Gameplay/PlayerHudSystem.h"
#include "Platform/Window.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void PlayerHudSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        (void)registry;
        (void)m_player;
        (void)m_hasPlayer;
        (void)m_runMetadata;
        (void)m_fovGrid;

        if (!m_window)
            return;

        if (!m_titleSet)
        {
            m_window->SetTitle(m_baseTitle);
            m_titleSet = true;
        }
    }
}