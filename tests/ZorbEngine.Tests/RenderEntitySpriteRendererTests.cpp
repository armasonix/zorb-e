#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/SpriteAppearanceSetup.h"
#include "Render/Camera2D.h"
#include "Render/RenderBackend.h"
#include "Render/EntitySpriteRenderer.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"
#include <vector>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Render;
using namespace Zorb::World;

namespace
{
    struct DrawCall
    {
        RectF rect;
        Color color;
    };

    class FakeRenderBackend : public IRenderBackend
    {
    public:
        void BeginFrame() override {}
        void EndFrame() override {}

        void Clear(const Color& /*color*/) override {}

        void DrawFilledRect(const RectF& rect, const Color& color) override
        {
            calls.push_back(DrawCall{ rect, color });
        }

        void DrawText(const std::string& /*text*/,
            float /*x*/,
            float /*y*/,
            const Color& /*color*/) override
        {}

        std::vector<DrawCall> calls;
    };
}

TEST(EntitySpriteRendererTests, RendersPlayerAndEnemyWithDifferentColors)
{
    Registry registry;

    // player at 1,1
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<SpriteAppearance>(player, AppearanceForPlayer(1.0f));

    // enemy at 2,1
    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 2.0f, 1.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<SpriteAppearance>(enemy, AppearanceForEnemy(1.0f));

    FakeRenderBackend backend;

    EntitySpriteRenderer renderer(backend);
    renderer.RegisterEntity(player);
    renderer.RegisterEntity(enemy);

    Camera2D cam;
    cam.x = 0.0f;
    cam.y = 0.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    const float tileWidth = 16.0f;
    const float tileHeight = 16.0f;

    renderer.Render(registry, cam, tileWidth, tileHeight);

    ASSERT_EQ(2u, backend.calls.size());

    const auto& playerCall = backend.calls[0];
    const auto& enemyCall = backend.calls[1];

    // player is blue, enemy is red
    EXPECT_EQ(Color::Blue(), playerCall.color);
    EXPECT_EQ(Color::Red(), enemyCall.color);

    // coordinates in world coordinates: x * tileWidth, y * tileHeight
    EXPECT_FLOAT_EQ(1.0f * tileWidth, playerCall.rect.x);
    EXPECT_FLOAT_EQ(1.0f * tileHeight, playerCall.rect.y);

    EXPECT_FLOAT_EQ(2.0f * tileWidth, enemyCall.rect.x);
    EXPECT_FLOAT_EQ(1.0f * tileHeight, enemyCall.rect.y);
}

TEST(EntitySpriteRendererTests, IgnoresEntitiesWithoutPositionOrTags)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    // by Position / by PlayerTag / by EnemyTag

    FakeRenderBackend backend;
    EntitySpriteRenderer renderer(backend);
    renderer.RegisterEntity(e);

    Camera2D cam;
    cam.x = 0.0f;
    cam.y = 0.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    renderer.Render(registry, cam, 16.0f, 16.0f);

    EXPECT_TRUE(backend.calls.empty());
}

TEST(EntitySpriteRendererVisibilityTests, SkipsEntitiesOnUnseenTilesWhenFovAttached)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    registry.AddComponent<Position>(e, Position{ 2.0f, 3.0f });
    registry.AddComponent<PlayerTag>(e, PlayerTag{});
    registry.AddComponent<SpriteAppearance>(e, AppearanceForPlayer(3.0f));

    FakeRenderBackend backend;

    EntitySpriteRenderer renderer(backend);
    renderer.RegisterEntity(e);

    // FOV 10x10, default all unseen
    FovGrid fov(10, 10);
    renderer.SetFovGrid(&fov);

    Camera2D cam;
    cam.x = 0.0f;
    cam.y = 0.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    const float tileWidth = 16.0f;
    const float tileHeight = 16.0f;

    renderer.Render(registry, cam, tileWidth, tileHeight);

    // tile(2, 3) Unseen->sprite not drawn
    EXPECT_TRUE(backend.calls.empty());
}

TEST(EntitySpriteRendererVisibilityTests, RendersEntitiesOnlyOnVisibleTiles)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<SpriteAppearance>(player, AppearanceForPlayer(5.0f));

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    registry.AddComponent<EnemyTag>(enemy, EnemyTag{});
    registry.AddComponent<SpriteAppearance>(enemy, AppearanceForEnemy(0.0f));

    FakeRenderBackend backend;

    EntitySpriteRenderer renderer(backend);
    renderer.RegisterEntity(player);
    renderer.RegisterEntity(enemy);

    FovGrid fov(10, 10);

    // only the players tile is visible
    fov.SetState(5, 5, VisibilityState::Visible);
    // mark the enemy tile as Explored but not Visible
    fov.SetState(0, 0, VisibilityState::Explored);

    renderer.SetFovGrid(&fov);

    Camera2D cam;
    cam.x = 0.0f;
    cam.y = 0.0f;
    cam.viewportWidth = 800.0f;
    cam.viewportHeight = 600.0f;

    const float tileWidth = 16.0f;
    const float tileHeight = 16.0f;

    renderer.Render(registry, cam, tileWidth, tileHeight);

    // only one sprite should be drawn the player on the Visible tile
    ASSERT_EQ(1u, backend.calls.size());
}