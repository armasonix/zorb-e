#include "pch.h"
#include "platform/Window.h"
#include "render/RenderBackend.h"
#include "gtest/gtest.h"
#include <vector>
#include <string>

using namespace Zorb::Platform;
using namespace Zorb::Render;

// fake window for testing

namespace
{

    class FakeWindow : public IWindow
    {
    public:
        explicit FakeWindow(WindowSize size)
            : m_size(size)
        {
        }

        void PumpEvents() override
        {
            // in real window this would process OS events
            // for testing, just count calls
            ++pumpCount;
        }

        bool ShouldClose() const override
        {
            return m_shouldClose;
        }

        WindowSize GetSize() const override
        {
            return m_size;
        }

        void SetTitle(const std::string& title) override
        {
            m_title = title;
        }

        const std::string& GetTitle() const noexcept
        {
            return m_title;
        }

        // test handler to request window close
        void RequestClose()
        {
            m_shouldClose = true;
        }

        int pumpCount = 0;

    private:
        WindowSize m_size;
        bool       m_shouldClose = false;
        std::string  m_title;
    };

    // fake render backend for testing

    struct RenderCall
    {
        std::string name;
        Color       color;
        RectF       rect;
    };

    class FakeRenderBackend : public IRenderBackend
    {
    public:
        void BeginFrame() override
        {
            calls.push_back(RenderCall{ "BeginFrame", {}, {} });
        }

        void EndFrame() override
        {
            calls.push_back(RenderCall{ "EndFrame", {}, {} });
        }

        void Clear(const Color& color) override
        {
            calls.push_back(RenderCall{ "Clear", color, {} });
        }

        void DrawFilledRect(const RectF& rect, const Color& color) override
        {
            calls.push_back(RenderCall{ "DrawFilledRect", color, rect });
        }

        void DrawText(const std::string& /*text*/,
            float /*x*/,
            float /*y*/,
            const Color& /*color*/) override
        {}

        std::vector<RenderCall> calls;
    };

} // namespace

TEST(RenderPlatformInterfacesTests, WindowReportsSizeAndCloseFlag)
{
    WindowSize initialSize{ 800, 600 };
    FakeWindow window(initialSize);

    IWindow& api = window;

    auto size = api.GetSize();
    EXPECT_EQ(800, size.width);
    EXPECT_EQ(600, size.height);

    EXPECT_FALSE(api.ShouldClose());
    window.RequestClose();
    EXPECT_TRUE(api.ShouldClose());

    EXPECT_EQ(0, window.pumpCount);
    api.PumpEvents();
    EXPECT_EQ(1, window.pumpCount);

    api.SetTitle("Test Title");
    EXPECT_EQ("Test Title", window.GetTitle());
}

TEST(RenderPlatformInterfacesTests, RenderBackendRecordsCallsInOrder)
{
    FakeRenderBackend backend;
    IRenderBackend& api = backend;

    Color red{ 1.0f, 0.0f, 0.0f, 1.0f };
    Color green{ 0.0f, 1.0f, 0.0f, 1.0f };
    RectF rect{ 10.0f, 20.0f, 100.0f, 50.0f };

    api.BeginFrame();
    api.Clear(red);
    api.DrawFilledRect(rect, green);
    api.EndFrame();

    ASSERT_EQ(4u, backend.calls.size());

    EXPECT_EQ("BeginFrame", backend.calls[0].name);

    EXPECT_EQ("Clear", backend.calls[1].name);
    EXPECT_EQ(red, backend.calls[1].color);

    EXPECT_EQ("DrawFilledRect", backend.calls[2].name);
    EXPECT_EQ(green, backend.calls[2].color);
    EXPECT_FLOAT_EQ(rect.x, backend.calls[2].rect.x);
    EXPECT_FLOAT_EQ(rect.y, backend.calls[2].rect.y);
    EXPECT_FLOAT_EQ(rect.width, backend.calls[2].rect.width);
    EXPECT_FLOAT_EQ(rect.height, backend.calls[2].rect.height);

    EXPECT_EQ("EndFrame", backend.calls[3].name);
}