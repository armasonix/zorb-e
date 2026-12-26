#pragma once
#include "ECS/System.h"
#include "World/TileMap.h"

namespace Zorb::Gameplay
{
    struct RaidLoadout;

    class ProjectileSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit ProjectileSystem(const Zorb::World::TileMap& tileMap)
            : m_tileMap(tileMap)
        {
        }

        void SetLoadout(RaidLoadout* loadout) noexcept
        {
            m_loadout = loadout;
        }

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        const Zorb::World::TileMap& m_tileMap;
        RaidLoadout* m_loadout = nullptr;
    };
}