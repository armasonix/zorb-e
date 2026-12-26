#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Gameplay/Components.h"
#include <vector>

namespace Zorb::Gameplay
{
    class AiStateMachineSystem : public Zorb::ECS::ISystem
    {
    public:
        AiStateMachineSystem() = default;

        // registers an AI-controlled enemy entity to be processed by system
        void RegisterEnemy(Zorb::ECS::EntityId id);

        // system update. deltaTime in seconds
        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        std::vector<Zorb::ECS::EntityId> m_enemies;

        static void UpdateSingle(
            AiState& state,
            const AiPerception& perception,
            const Health* health,
            const PatrolRoute* patrol,
            float                       deltaTime);
    };
}