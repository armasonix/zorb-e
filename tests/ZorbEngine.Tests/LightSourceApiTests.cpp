#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/LightSourceApi.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(LightSourceApiTests, CollectsOnlyValidEnabledLightsWithPosition)
{
    Registry registry;

    // I valid light source
    EntityId e1 = registry.CreateEntity();
    registry.AddComponent<Position>(e1, Position{ 2.5f, 3.2f });
    registry.AddComponent<PointLight>(e1, PointLight{ 4, 1.0f, true });

    // II there is a PointLight, but no Position -> ignore
    EntityId e2 = registry.CreateEntity();
    registry.AddComponent<PointLight>(e2, PointLight{ 5, 1.0f, true });

    // III there is a Position, but no PointLight -> ignore
    EntityId e3 = registry.CreateEntity();
    registry.AddComponent<Position>(e3, Position{ 10.0f, 10.0f });

    // IV disabled light -> ignore
    EntityId e4 = registry.CreateEntity();
    registry.AddComponent<Position>(e4, Position{ 1.0f, 1.0f });
    registry.AddComponent<PointLight>(e4, PointLight{ 3, 1.0f, false });

    // V radius <= 0 -> ignore
    EntityId e5 = registry.CreateEntity();
    registry.AddComponent<Position>(e5, Position{ 4.0f, 4.0f });
    registry.AddComponent<PointLight>(e5, PointLight{ 0, 1.0f, true });

    // VI intensity <= 0 -> ignore
    EntityId e6 = registry.CreateEntity();
    registry.AddComponent<Position>(e6, Position{ 6.0f, 6.0f });
    registry.AddComponent<PointLight>(e6, PointLight{ 3, 0.0f, true });

    std::vector<EntityId> candidates{ e1, e2, e3, e4, e5, e6 };

    auto lights = CollectLightSources(registry, candidates);

    ASSERT_EQ(1u, lights.size());

    const auto& l = lights[0];
    // Position(2.5, 3.2) -> tile (2,3)
    EXPECT_EQ(2, l.tileX);
    EXPECT_EQ(3, l.tileY);
    EXPECT_EQ(4, l.radius);
    EXPECT_FLOAT_EQ(1.0f, l.intensity);
}

TEST(LightSourceApiTests, PositionsAreFlooredWhenConvertingToTileCoords)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    registry.AddComponent<Position>(e, Position{ 7.9f, 1.1f });
    registry.AddComponent<PointLight>(e, PointLight{ 5, 0.5f, true });

    std::vector<EntityId> candidates{ e };

    auto lights = CollectLightSources(registry, candidates);

    ASSERT_EQ(1u, lights.size());
    EXPECT_EQ(7, lights[0].tileX);
    EXPECT_EQ(1, lights[0].tileY);
    EXPECT_EQ(5, lights[0].radius);
    EXPECT_FLOAT_EQ(0.5f, lights[0].intensity);
}