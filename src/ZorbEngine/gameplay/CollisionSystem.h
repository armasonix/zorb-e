#pragma once
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "World/TileMap.h"
#include <vector>

namespace Zorb::Gameplay
{
	// collision system
	// position stores coordinates in tile units (0.0, 0.0) top-left corner of tile (0,0)
	// Velocity sets movement in tiles per second on each frame
	// for each registered entity with Position and Velocity,
	// if target tile is walkable, the entity is moved there
    class CollisionSystem : public Zorb::ECS::ISystem
    {
    public:
        explicit CollisionSystem(const Zorb::World::TileMap& map);

		// register entity for collision processing
        void RegisterEntity(Zorb::ECS::EntityId id);

        void Update(Zorb::ECS::Registry& registry, float deltaTime) override;

    private:
        const Zorb::World::TileMap* m_tileMap;
        std::vector<Zorb::ECS::EntityId> m_entities;
    };
}