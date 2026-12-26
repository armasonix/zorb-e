#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Platform/Window.h"
#include "core/RunMetadata.h"
#include "World/FovGrid.h"
#include <string>

namespace Zorb::Gameplay
{
    /// player HUD system.
    class PlayerHudSystem : public Zorb::ECS::ISystem
    {
    public:
        PlayerHudSystem(const std::string& baseTitle,
            Zorb::Platform::IWindow* window) noexcept
            : m_baseTitle(baseTitle)
            , m_window(window)
        {}

        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void SetRunMetadata(Zorb::Core::RunMetadata* metadata) noexcept
        {
            m_runMetadata = metadata;
        }

        void SetFovGrid(const Zorb::World::FovGrid* fov) noexcept
        {
            m_fovGrid = fov;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::string                 m_baseTitle;
        Zorb::Platform::IWindow* m_window = nullptr;

        Zorb::ECS::EntityId         m_player{};
        bool                        m_hasPlayer = false;

        Zorb::Core::RunMetadata* m_runMetadata = nullptr;
        const Zorb::World::FovGrid* m_fovGrid = nullptr;

        bool                        m_titleSet = false;
    };
}