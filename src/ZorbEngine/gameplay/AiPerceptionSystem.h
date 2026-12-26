#pragma once
#include "ECS/System.h"
#include "ECS/Entity.h"
#include "Components.h"
#include "NoiseModel.h"
#include "World/TileMap.h"
#include "World/LightLevelGrid.h"
#include "core/FovCalculator.h"
#include <vector>

namespace Zorb::Gameplay
{
    // uses TileMap + FovCalculator for line-of-sight checks
    // applies LightLevelGrid to scale vision radius Bright/Dim/Dark
    // updates AiPerception: seesPlayer, lastKnownPlayerX/Y, timeSinceLastSighting
    class AiPerceptionSystem : public Zorb::ECS::ISystem
    {
    public:
        AiPerceptionSystem(const Zorb::World::TileMap& map,
            const Zorb::World::LightLevelGrid& lightGrid);

        // register the player entity that enemies are trying to see
        void RegisterPlayer(Zorb::ECS::EntityId id) noexcept
        {
            m_player = id;
            m_hasPlayer = true;
        }

        void RegisterEnemy(Zorb::ECS::EntityId id);

        // attach a per-frame noise buffer. may be null if hearing is disabled
        void SetNoiseBuffer(const NoiseBuffer* buffer) noexcept
        {
            m_noise = buffer;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

        // test-only helper light-level radius
        static float Debug_GetLightLevelRadiusFactorForTests(
            Zorb::World::LightLevel level) noexcept
        {
            return LightLevelToRadiusFactor(level);
        }

    private:
        const Zorb::World::TileMap&        m_map;
        const Zorb::World::LightLevelGrid& m_light;
        Zorb::Core::FovCalculator          m_fovCalc;

        std::vector<Zorb::ECS::EntityId>   m_enemies;
        Zorb::ECS::EntityId                m_player{};
        bool                               m_hasPlayer = false;
        const NoiseBuffer*                 m_noise = nullptr;

        static float LightLevelToRadiusFactor(Zorb::World::LightLevel level) noexcept;
    };
}