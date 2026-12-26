#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "LevelProgression.h"
#include <vector>

namespace Zorb::Gameplay
{
    // track one player entity Position + PlayerTag + !DeadTag
    // track one or more exit entities Position + ExitTag
    // when player stands on the same tile by integer coords as any exit
    class LevelExitSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit LevelExitSystem(LevelProgressionState& state)
            : m_state(state)
        {
        }

        // registers the player entity
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        // registers an exit entity candidate
        void RegisterExit(Zorb::ECS::EntityId id)
        {
            m_exits.push_back(id);
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        LevelProgressionState& m_state;
        Zorb::ECS::EntityId                 m_player{};
        bool                                m_hasPlayer = false;
        std::vector<Zorb::ECS::EntityId>    m_exits;
    };
}