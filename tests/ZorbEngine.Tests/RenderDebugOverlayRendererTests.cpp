#include "pch.h"
#include "Render/RenderBackend.h"
#include "Render/DebugOverlayRenderer.h"
#include "core/DebugOverlay.h"
#include "gtest/gtest.h"

using namespace Zorb::Render;
using namespace Zorb::Core;

namespace
{
    struct FakeRenderBackend : IRenderBackend
    {
        struct TextCall
        {
            std::string text;
            float x = 0.0f;
            float y = 0.0f;
        };

        std::vector<TextCall> textCalls;

        void BeginFrame() override {}
        void EndFrame() override {}

        void Clear(const Color& /*color*/) override {}
        void DrawFilledRect(const RectF&, const Color&) override {}

        void DrawText(const std::string& text,
            float x,
            float y,
            const Color& /*color*/) override
        {
            textCalls.push_back(TextCall{ text, x, y });
        }
    };
} // namespace

TEST(RenderDebugOverlayRendererTests, InvisibleStateProducesNoDrawCalls)
{
    FakeRenderBackend backend;
    DebugOverlayRenderer renderer(backend);

    DebugOverlayState state;        // invisible by default
    state.SetVisible(false);

    renderer.Render(state);

    EXPECT_TRUE(backend.textCalls.empty());
}

TEST(RenderDebugOverlayRendererTests, RendersSectionTitleAndLinesInOrder)
{
    FakeRenderBackend backend;
    DebugOverlayRenderer renderer(backend,
        10.0f,  // originX
        20.0f,  // originY
        12.0f); // lineHeight

    DebugOverlayState state;
    state.SetVisible(true);

    auto& section = state.AddSection("Player");
    section.lines.push_back("HP: 10/20");
    section.lines.push_back("Pos: (3,4)");

    renderer.Render(state);

    ASSERT_EQ(3u, backend.textCalls.size());

    EXPECT_EQ("Player", backend.textCalls[0].text);
    EXPECT_EQ("HP: 10/20", backend.textCalls[1].text);
    EXPECT_EQ("Pos: (3,4)", backend.textCalls[2].text);

    // checking rough geometry X/Y
    EXPECT_FLOAT_EQ(10.0f, backend.textCalls[0].x);
    EXPECT_FLOAT_EQ(20.0f, backend.textCalls[0].y);

    // lines - with a small indent to the right and below
    EXPECT_FLOAT_EQ(10.0f + 16.0f, backend.textCalls[1].x);
    EXPECT_FLOAT_EQ(20.0f + 12.0f, backend.textCalls[1].y);
}

TEST(RenderDebugOverlayRendererTests, MultipleSectionsHaveVerticalSpacing)
{
    FakeRenderBackend backend;
    DebugOverlayRenderer renderer(backend,
        0.0f,
        0.0f,
        10.0f); // lineHeight

    DebugOverlayState state;
    state.SetVisible(true);

    auto& s1 = state.AddSection("S1");
    s1.lines.push_back("L1");

    auto& s2 = state.AddSection("S2");
    s2.lines.push_back("L2");

    renderer.Render(state);

    // 4 texts: S1, L1, S2, L2
    ASSERT_EQ(4u, backend.textCalls.size());

    // check the order
    EXPECT_EQ("S1", backend.textCalls[0].text);
    EXPECT_EQ("L1", backend.textCalls[1].text);
    EXPECT_EQ("S2", backend.textCalls[2].text);
    EXPECT_EQ("L2", backend.textCalls[3].text);

    // check Y a bit there should be a gap between sections > lineHeight
    float yTitle1 = backend.textCalls[0].y;
    float yLine1 = backend.textCalls[1].y;
    float yTitle2 = backend.textCalls[2].y;

    EXPECT_GT(yLine1, yTitle1);
    EXPECT_GT(yTitle2, yLine1 + 0.5f * 10.0f); // tiny additional indent
}