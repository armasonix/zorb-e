#include "pch.h"
#include "core/DebugOverlay.h"
#include "gtest/gtest.h"

using Zorb::Core::DebugOverlayState;
using Zorb::Core::IDebugOverlayProvider;
using Zorb::Core::DebugOverlaySection;

TEST(DebugOverlayStateTests, StartsInvisibleAndEmpty)
{
    DebugOverlayState state;

    EXPECT_FALSE(state.IsVisible());
    EXPECT_TRUE(state.GetSections().empty());
}

TEST(DebugOverlayStateTests, AddSectionStoresTitleAndKeepsOrder)
{
    DebugOverlayState state;

    auto& s1 = state.AddSection("Gameplay");
    s1.AddLine("Player HP: 10/20");

    auto& s2 = state.AddSection("World");
    s2.AddLine("Level: 2");

    const auto& sections = state.GetSections();
    ASSERT_EQ(sections.size(), 2u);

    EXPECT_EQ(sections[0].title, "Gameplay");
    EXPECT_EQ(sections[1].title, "World");

    ASSERT_EQ(sections[0].lines.size(), 1u);
    EXPECT_EQ(sections[0].lines[0], "Player HP: 10/20");
}

TEST(DebugOverlayStateTests, ClearResetsSectionsButNotVisibility)
{
    DebugOverlayState state;
    state.SetVisible(true);

    state.AddSection("Test").AddLine("Line");

    state.Clear();

    EXPECT_TRUE(state.GetSections().empty());
    EXPECT_TRUE(state.IsVisible()); // clear does not touch the visibility flag
}

namespace
{
    class TestProvider : public IDebugOverlayProvider
    {
    public:
        void BuildDebugOverlay(DebugOverlayState& state) override
        {
            auto& sec = state.AddSection("Provider");
            sec.AddLine("line A");
            sec.AddLine("line B");
        }
    };
}

TEST(DebugOverlayProviderTests, ProviderCanPopulateState)
{
    DebugOverlayState state;
    TestProvider provider;

    provider.BuildDebugOverlay(state);

    const auto& sections = state.GetSections();
    ASSERT_EQ(sections.size(), 1u);
    EXPECT_EQ(sections[0].title, "Provider");

    ASSERT_EQ(sections[0].lines.size(), 2u);
    EXPECT_EQ(sections[0].lines[0], "line A");
    EXPECT_EQ(sections[0].lines[1], "line B");
}