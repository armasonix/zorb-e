#include "pch.h"
#include "World/TileMap.h"
#include "World/FovGrid.h" 
#include "Render/RenderBackend.h"
#include "Render/TileMapRenderer.h"
#include "gtest/gtest.h"
#include <vector>

using namespace Zorb::World;
using namespace Zorb::Render;

// fake render backend for call verification
namespace
{
struct TileDrawCall
{
    RectF rect;
    Color color;
};

class FakeRenderBackend : public IRenderBackend
{
public:
    void BeginFrame() override
    {
        // not needed for this test
    }

    void Clear(const Color& color) override
    {
        (void)color;
        // not take Clear into count in calls
    }

    void DrawFilledRect(const RectF& rect, const Color& color) override
    {
        calls.push_back(TileDrawCall{ rect, color });
    }

    void EndFrame() override
    {
        // not needed for this test
    }

    void DrawText(const std::string& /*text*/,
        float /*x*/,
        float /*y*/,
        const Color& /*color*/) override
    {}

    std::vector<TileDrawCall> calls;
};

} // namespace

TEST(TileMapRendererTests, RendersAllTilesWithCorrectRectsAndColors)
{
    // map 2x2:
    // W .
    // . W
    TileMap map(2, 2);
    map.SetTile(0, 0, TileType::Wall, false);
    map.SetTile(1, 0, TileType::Empty, true);
    map.SetTile(0, 1, TileType::Empty, true);
    map.SetTile(1, 1, TileType::Wall, false);

    FakeRenderBackend backend;

    TileRenderConfig cfg;
    cfg.tileWidth = 10.0f;
    cfg.tileHeight = 20.0f;
    cfg.wallColor = Color::Red();
    cfg.floorColor = Color::Green();

    TileMapRenderer renderer(backend, cfg);

    renderer.Render(map, 0.0f, 0.0f);

    ASSERT_EQ(4u, backend.calls.size());

    auto expectRectColor = [&](int index, float x, float y, const Color& c)
        {
            const auto& call = backend.calls.at(static_cast<std::size_t>(index));
            EXPECT_FLOAT_EQ(x, call.rect.x);
            EXPECT_FLOAT_EQ(y, call.rect.y);
            EXPECT_FLOAT_EQ(10.0f, call.rect.width);
            EXPECT_FLOAT_EQ(20.0f, call.rect.height);
            EXPECT_EQ(c, call.color);
        };

    // order: row by row, left to right (y=0..1, x=0..1)

    // 0,0 Wall -> Red at 0,0
    expectRectColor(0, 0.0f, 0.0f, Color::Red());

    // 1,0 Empty -> Green at 10,0
    expectRectColor(1, 10.0f, 0.0f, Color::Green());

    // 0,1 Empty -> Green at 0,20
    expectRectColor(2, 0.0f, 20.0f, Color::Green());

    // 1,1 Wall -> Red at 10,20
    expectRectColor(3, 10.0f, 20.0f, Color::Red());
}

TEST(TileMapRendererTests, AppliesOriginOffsetToTilePositions)
{
    TileMap map(2, 1);
    map.SetTile(0, 0, TileType::Empty, true);
    map.SetTile(1, 0, TileType::Wall, false);

    FakeRenderBackend backend;

    TileRenderConfig cfg;
    cfg.tileWidth  = 16.0f;
    cfg.tileHeight = 16.0f;
    cfg.wallColor  = Color::Red();
    cfg.floorColor = Color::Green();

    TileMapRenderer renderer(backend, cfg);

    // originX = 100, originY = 200
    renderer.Render(map, 100.0f, 200.0f);

    std::cout << "map width=" << map.GetWidth()
        << " height=" << map.GetHeight() << std::endl;

    ASSERT_EQ(2u, backend.calls.size());

    const auto& c0 = backend.calls[0];
    EXPECT_FLOAT_EQ(100.0f, c0.rect.x);
    EXPECT_FLOAT_EQ(200.0f, c0.rect.y);
    EXPECT_FLOAT_EQ(16.0f,  c0.rect.width);
    EXPECT_FLOAT_EQ(16.0f,  c0.rect.height);

    const auto& c1 = backend.calls[1];
    EXPECT_FLOAT_EQ(100.0f + 16.0f, c1.rect.x);
    EXPECT_FLOAT_EQ(200.0f,         c1.rect.y);
    EXPECT_FLOAT_EQ(16.0f,          c1.rect.width);
    EXPECT_FLOAT_EQ(16.0f,          c1.rect.height);
}

TEST(TileMapRendererTests, UsesFovGridToApplyFogOfWarColors)
{
    // 3 tiles in a row, all floor walkable
    TileMap map(3, 1);
    map.SetTile(0, 0, TileType::Empty, true);
    map.SetTile(1, 0, TileType::Empty, true);
    map.SetTile(2, 0, TileType::Empty, true);

    FovGrid fov(3, 1);

    // by default, everything is Unseen we set specific states.
    fov.SetState(0, 0, VisibilityState::Visible);
    fov.SetState(1, 0, VisibilityState::Explored);
    fov.SetState(2, 0, VisibilityState::Unseen);

    FakeRenderBackend backend;

    TileRenderConfig cfg;
    cfg.tileWidth = 10.0f;
    cfg.tileHeight = 10.0f;
    cfg.wallColor = Color::Red();
    cfg.floorColor = Color::Green();

    TileMapRenderer renderer(backend, cfg);
    renderer.SetFovGrid(&fov); // important!

    renderer.Render(map, 0.0f, 0.0f);

    ASSERT_EQ(3u, backend.calls.size());

    // base floor color
    Color visibleColor = cfg.floorColor;
    // should darken Explored, for example by 0.4x the same value we use in the implementation
    const float exploredFactor = 0.4f;
    Color exploredColor{
        cfg.floorColor.r * exploredFactor,
        cfg.floorColor.g * exploredFactor,
        cfg.floorColor.b * exploredFactor,
        cfg.floorColor.a
    };
    Color unseenColor = Color::Black();

    EXPECT_EQ(visibleColor, backend.calls[0].color); // Visible
    EXPECT_EQ(exploredColor, backend.calls[1].color); // Explored darkened field
    EXPECT_EQ(unseenColor, backend.calls[2].color); // Unseen full black
}

TEST(TileMapRendererTests, IsometricCameraOffsetsTileAwayFromTopDown)
{
    TileMap map(2, 1);
    map.SetTile(0, 0, TileType::Empty, true);
    map.SetTile(1, 0, TileType::Empty, true);

    FakeRenderBackend backend;
    TileRenderConfig cfg;
    cfg.tileWidth = 32.0f;
    cfg.tileHeight = 32.0f;

    Camera2D camera;
    camera.projection = ProjectionMode::Isometric;

    TileMapRenderer renderer(backend, cfg);
    renderer.SetCamera(&camera);
    renderer.Render(map, 0.0f, 0.0f);

    ASSERT_EQ(2u, backend.calls.size());
    EXPECT_FLOAT_EQ(0.0f, backend.calls[0].rect.x);
    EXPECT_NE(32.0f, backend.calls[1].rect.x);
}