#include "pch.h"
#include "EnemyPrefab.h"
#include "SpriteAppearanceSetup.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    EntityId CreateEnemy(Registry& registry, float x, float y, int hp)
    {
        EntityId e = registry.CreateEntity();

        registry.AddComponent<Position>(e, Position{ x, y });
        registry.AddComponent<Velocity>(e, Velocity{ 0.0f, 0.0f });

        if (hp < 0)
            hp = 0;

        registry.AddComponent<Health>(e, Health{ hp, hp });
        registry.AddComponent<Faction>(e, Faction{ FactionType::Enemy });
        registry.AddComponent<EnemyTag>(e, EnemyTag{});
        registry.AddComponent<SpriteAppearance>(e, AppearanceForEnemy(y));

        return e;
    }
}