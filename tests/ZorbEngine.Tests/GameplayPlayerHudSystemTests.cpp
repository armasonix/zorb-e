#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PlayerHudSystem.h"
#include "Platform/Window.h"
#include "core/RunMetadata.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"
#include <string>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Platform;
using namespace Zorb::World;
using Zorb::Core::RunMetadata;

namespace
{
    class FakeHudWindow : public IWindow
    {
    public:
        explicit FakeHudWindow(WindowSize size)
            : m_size(size)
        {
        }

        void PumpEvents() override {}
        bool ShouldClose() const override { return false; }
        WindowSize GetSize() const override { return m_size; }

        void SetTitle(const std::string& title) override
        {
            m_title = title;
        }

        std::string GetTitle() const { return m_title; }

    private:
        WindowSize   m_size;
        std::string  m_title;
    };
} // namespace

TEST(PlayerHudSystemTests, SetsBaseTitleOnly)
{
    Registry registry;

    FakeHudWindow window(WindowSize{ 800, 600 });

    const std::string baseTitle = "Zorb Engine Demo - Survival Slice";

    SystemScheduler scheduler;
    auto& hud = scheduler.AddSystem<PlayerHudSystem>(baseTitle, &window);

    // even without player/metadata - title should just be basic
    scheduler.UpdateAll(registry, 0.016f);

    std::string title = window.GetTitle();
    EXPECT_EQ(baseTitle, title);
}

TEST(PlayerHudSystemTests, KeepsBaseTitleEvenWithPlayerAndMetadata)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Health>(player, Health{ 7, 10 });

    FakeHudWindow window(WindowSize{ 800, 600 });

    RunMetadata meta(2, 123u);
    meta.currentDepth = 3;

    FovGrid fov(4, 4);
    fov.SetState(1, 1, VisibilityState::Visible);
    fov.SetState(2, 1, VisibilityState::Explored);

    const std::string baseTitle = "Zorb Engine Demo - Survival Slice";

    SystemScheduler scheduler;
    auto& hud = scheduler.AddSystem<PlayerHudSystem>(baseTitle, &window);
    hud.RegisterPlayer(player);
    hud.SetRunMetadata(&meta);
    hud.SetFovGrid(&fov);

    scheduler.UpdateAll(registry, 0.016f);

    std::string title = window.GetTitle();

    // strictly just the base title, without HP/Items/Depth/Seed/FOV/Game Over
    EXPECT_EQ(baseTitle, title);
    EXPECT_EQ(std::string::npos, title.find("7/10"));
    EXPECT_EQ(std::string::npos, title.find("Items"));
    EXPECT_EQ(std::string::npos, title.find("Depth"));
    EXPECT_EQ(std::string::npos, title.find("Seed"));
    EXPECT_EQ(std::string::npos, title.find("FOV"));
    EXPECT_EQ(std::string::npos, title.find("Game Over"));
}