#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "Gameplay/RaidDiceModifiers.h"
#include "core/RaidDice.h"
#include "core/RaidModifiers.h"
#include "core/DebugOverlay.h"
#include "gtest/gtest.h"
#include <string>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Core;
using namespace Zorb::World;

TEST(GameplayDebugOverlayRaidDiceTests, BuildsRaidSectionWhenRaidDataProvided)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    DebugOverlayState state;
    state.SetVisible(true);

    // explicit raid data single source of truth
    RaidDiceRoll roll{};
    roll.d1 = 5;
    roll.d2 = 10;
    roll.rawTotal = roll.d1 + roll.d2; // 15

    RaidDiceModifierBreakdown diceMods{};
    diceMods.fromCharacterPerks = 2;
    diceMods.fromItemPerks = -1; // total = +1

    RaidScenarioTier scenario = RaidScenarioTier::Hard;

    RaidModifiers raidMods{};
    raidMods.enemyCountMul = 1.25f;
    raidMods.enemyHpMul = 1.5f;
    raidMods.enemyDamageMul = 1.2f;
    raidMods.lootQuantityMul = 0.8f;
    raidMods.lootQualityBias = -0.3f;
    raidMods.survivalDecayMul = 1.1f;

    const int effectiveTotal = roll.rawTotal + diceMods.Total(); // 16

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr, // runMetadata
        nullptr, // fov
        nullptr, // worldTime
        &roll,
        &raidMods,
        &diceMods,
        &scenario,
        effectiveTotal);

    const auto& sections = state.GetSections();

    const DebugOverlaySection* raidSection = nullptr;
    for (const auto& sec : sections)
    {
        if (sec.title == "Raid")
        {
            raidSection = &sec;
            break;
        }
    }

    ASSERT_NE(nullptr, raidSection);
    ASSERT_GE(raidSection->lines.size(), 3u);

    const auto& l0 = raidSection->lines[0];
    EXPECT_NE(std::string::npos, l0.find("Roll:"));
    EXPECT_NE(std::string::npos, l0.find("d1=5"));
    EXPECT_NE(std::string::npos, l0.find("d2=10"));
    EXPECT_NE(std::string::npos, l0.find("raw=15"));
    EXPECT_NE(std::string::npos, l0.find("mods=1"));
    EXPECT_NE(std::string::npos, l0.find("eff=16"));

    const auto& l1 = raidSection->lines[1];
    EXPECT_EQ("Scenario: Hard", l1);

    bool hasPerkLine = false;
    bool hasDangerLine = false;
    bool hasLootLine = false;
    bool hasSurvivalLine = false;

    for (const auto& line : raidSection->lines)
    {
        if (line.find("Perk mods:") != std::string::npos)
        {
            hasPerkLine = true;
            EXPECT_NE(std::string::npos, line.find("char=2"));
            EXPECT_NE(std::string::npos, line.find("items=-1"));
        }
        if (line.find("Danger:") != std::string::npos)
        {
            hasDangerLine = true;
        }
        if (line.find("Loot:") != std::string::npos)
        {
            hasLootLine = true;
        }
        if (line.find("Survival:") != std::string::npos)
        {
            hasSurvivalLine = true;
        }
    }

    EXPECT_TRUE(hasPerkLine);
    EXPECT_TRUE(hasDangerLine);
    EXPECT_TRUE(hasLootLine);
    EXPECT_TRUE(hasSurvivalLine);
}

TEST(GameplayDebugOverlayRaidDiceTests, DoesNotAddRaidSectionWhenRaidDataMissing)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    DebugOverlayState state;
    state.SetVisible(true);

    // No raidRoll / raidScenario -> Raid section is not added
    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,   // runMetadata
        nullptr,   // fov
        nullptr,   // worldTime
        nullptr,   // raidRoll
        nullptr,   // raidMods
        nullptr,   // raidDiceMods
        nullptr);  // raidScenario effectiveRaidTotal by default

    const auto& sections = state.GetSections();
    for (const auto& sec : sections)
    {
        EXPECT_NE("Raid", sec.title);
    }
}