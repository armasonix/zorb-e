#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "World/FovGrid.h"
#include "core/RunMetadata.h"
#include "core/WorldTime.h"
#include "gtest/gtest.h"
#include <sstream>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;
using namespace Zorb::Core;

TEST(GameplayDebugOverlayInstrumentationTests, BuildsPlayerAndSurvivalSection)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 3.0f, 4.0f });
    registry.AddComponent<Health>(player, Health{ 7, 10 });
    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    auto& stats = registry.AddComponent<SurvivalStats>(player, SurvivalStats{});

    inv.items.push_back(ItemKind::FoodRation);
    stats.hunger = 50.0f;
    stats.thirst = 20.0f;
    //stats.fatigue = 10.0f;

    DebugOverlayState state;
    state.SetVisible(true);

    // raid-arguments = nullptr
    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto& sections = state.GetSections();
    ASSERT_FALSE(sections.empty());

    int playerIndex = -1;
    for (std::size_t i = 0; i < sections.size(); ++i)
    {
        if (sections[i].title == "Player")
        {
            playerIndex = static_cast<int>(i);
            break;
        }
    }

    ASSERT_NE(-1, playerIndex);
    const auto& playerSection = sections[static_cast<std::size_t>(playerIndex)];

    ASSERT_GE(playerSection.lines.size(), 3u);

    EXPECT_EQ("HP: 7/10", playerSection.lines[0]);
    EXPECT_EQ("Pos: (3,4)", playerSection.lines[1]);
    EXPECT_EQ("Survival: H=50 T=20",
        playerSection.lines.back());
}

TEST(GameplayDebugOverlayInstrumentationTests, BuildsRunFovAndTimeSections)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });

    RunMetadata meta(2u, 1234u);
    meta.currentDepth = 3u;

    FovGrid fov(3, 1);
    fov.SetState(0, 0, VisibilityState::Visible);
    fov.SetState(1, 0, VisibilityState::Explored);
    fov.SetState(2, 0, VisibilityState::Unseen);

    WorldTime time;
    time.AddSeconds(3600.0f); // 1 hour

    DebugOverlayState state;
    state.SetVisible(true);

    // raid-arguments = nullptr
    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        &meta,
        &fov,
        &time,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto& sections = state.GetSections();
    ASSERT_GE(sections.size(), 3u);

    int runIndex = -1;
    int fovIndex = -1;
    int timeIndex = -1;

    for (std::size_t i = 0; i < sections.size(); ++i)
    {
        const auto& sec = sections[i];
        if (sec.title == "Run")   runIndex = static_cast<int>(i);
        if (sec.title == "FOV")   fovIndex = static_cast<int>(i);
        if (sec.title == "Time")  timeIndex = static_cast<int>(i);
    }

    ASSERT_NE(-1, runIndex);
    ASSERT_NE(-1, fovIndex);
    ASSERT_NE(-1, timeIndex);

    const auto& runSection = sections[static_cast<std::size_t>(runIndex)];
    const auto& fovSection = sections[static_cast<std::size_t>(fovIndex)];
    const auto& timeSection = sections[static_cast<std::size_t>(timeIndex)];

    // run section
    ASSERT_GE(runSection.lines.size(), 3u);
    EXPECT_EQ("Run: #2", runSection.lines[0]);
    EXPECT_EQ("Depth: 3", runSection.lines[1]);
    {
        std::ostringstream oss;
        oss << "Level seed: " << meta.GetCurrentLevelSeed();
        EXPECT_EQ(oss.str(), runSection.lines[2]);
    }

    // FOV 1 visible, 2 explored
    ASSERT_FALSE(fovSection.lines.empty());
    EXPECT_EQ("Tiles: visible=1 explored=2",
        fovSection.lines[0]);

    // time - just check that the seconds are 3600
    ASSERT_FALSE(timeSection.lines.empty());
    EXPECT_NE(std::string::npos,
        timeSection.lines[0].find("3600"));
}

TEST(GameplayDebugOverlayInstrumentationTests, ShowsCarryCapacityWithRpgComponents)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 2.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    // 3 items
    inv.items.push_back(ItemKind::Sword);
    inv.items.push_back(ItemKind::HealthPotion);
    inv.items.push_back(ItemKind::FoodRation);

    // RPG components: STR=5, CON=5 -> carryCapacity = 25
    RpgAttributes attrs{};
    attrs.strength = 5;
    attrs.dexterity = 5;
    attrs.intellect = 5;
    attrs.constitution = 5;
    attrs.luck = 5;
    registry.AddComponent<RpgAttributes>(player, attrs);

    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);
    prog.attributePoints = 0;
    prog.perkPoints = 0;
    registry.AddComponent<RpgProgression>(player, prog);

    OwnedPerks perks{};
    registry.AddComponent<OwnedPerks>(player, perks);

    DebugOverlayState state;
    state.SetVisible(true);

    // raid-arguments = nullptr
    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto& sections = state.GetSections();
    ASSERT_FALSE(sections.empty());

    const DebugOverlaySection* playerSection = nullptr;
    for (const auto& sec : sections)
    {
        if (sec.title == "Player")
        {
            playerSection = &sec;
            break;
        }
    }

    ASSERT_NE(nullptr, playerSection);

    bool foundCarryLine = false;
    for (const auto& line : playerSection->lines)
    {
        if (line.find("Carry:") != std::string::npos)
        {
            foundCarryLine = true;
            EXPECT_NE(std::string::npos, line.find("3/25"));
        }
    }

    EXPECT_TRUE(foundCarryLine);
}

TEST(GameplayDebugOverlayInstrumentationTests, BuildsRpgSectionWithAttributesAndDerivedStats)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 2.0f, 3.0f });
    registry.AddComponent<Health>(player, Health{ 15, 20 });

    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    inv.items.push_back(ItemKind::Sword);

    RpgAttributes attrs{};
    attrs.strength = 8;
    attrs.dexterity = 6;
    attrs.intellect = 4;
    attrs.constitution = 7;
    attrs.luck = 3;
    registry.AddComponent<RpgAttributes>(player, attrs);

    RpgProgression prog{};
    prog.level = 4;
    prog.currentXp = 50;
    prog.xpToNext = RpgProgression::ComputeXpToNext(4);
    prog.attributePoints = 2;
    prog.perkPoints = 1;
    registry.AddComponent<RpgProgression>(player, prog);

    OwnedPerks perks{};
    // presence of the component for ComputeDerivedStats is enough for us
    registry.AddComponent<OwnedPerks>(player, perks);

    DebugOverlayState state;
    state.SetVisible(true);

    // raid-arguments = nullptr
    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto& sections = state.GetSections();
    ASSERT_FALSE(sections.empty());

    const DebugOverlaySection* rpgSection = nullptr;
    for (const auto& sec : sections)
    {
        if (sec.title == "RPG")
        {
            rpgSection = &sec;
            break;
        }
    }

    ASSERT_NE(nullptr, rpgSection);
    ASSERT_FALSE(rpgSection->lines.empty());

    bool hasLevelLine = false;
    bool hasAttrLine = false;
    bool hasDerivedLine = false;

    for (const auto& line : rpgSection->lines)
    {
        if (line.find("Level:") != std::string::npos &&
            line.find("XP") != std::string::npos)
        {
            hasLevelLine = true;
        }
        if (line.find("ATTR:") != std::string::npos &&
            line.find("STR=") != std::string::npos &&
            line.find("DEX=") != std::string::npos)
        {
            hasAttrLine = true;
        }
        if (line.find("Derived:") != std::string::npos &&
            line.find("Atk=") != std::string::npos &&
            line.find("Crit=") != std::string::npos &&
            line.find("Evade=") != std::string::npos &&
            line.find("Carry=") != std::string::npos)
        {
            hasDerivedLine = true;
        }
    }

    EXPECT_TRUE(hasLevelLine);
    EXPECT_TRUE(hasAttrLine);
    EXPECT_TRUE(hasDerivedLine);
}

TEST(GameplayDebugOverlayInstrumentationTests, ShowsEquippedMeleeWeaponInPlayerSection)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    // inventory present but content is not critical for this test
    registry.AddComponent<Inventory>(player, Inventory{});

    EquippedWeapon eq{};
    eq.kind = ItemKind::Sword;
    eq.bonusDamage = 2;
    eq.damageMultiplier = 1.0f;
    registry.AddComponent<EquippedWeapon>(player, eq);

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto& sections = state.GetSections();
    const DebugOverlaySection* playerSection = nullptr;
    for (const auto& sec : sections)
    {
        if (sec.title == "Player")
        {
            playerSection = &sec;
            break;
        }
    }

    ASSERT_NE(nullptr, playerSection);

    bool foundMeleeLine = false;
    for (const auto& line : playerSection->lines)
    {
        if (line.find("Melee:") != std::string::npos)
        {
            foundMeleeLine = true;
            EXPECT_NE(std::string::npos, line.find("Sword"));
            break;
        }
    }

    EXPECT_TRUE(foundMeleeLine);
}