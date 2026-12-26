#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/Stash.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Missions.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/DebugOverlayExtraction.h"

using namespace Zorb::Gameplay;

TEST(DebugOverlayExtractionTests, MetaSectionShowsRunStashAndLastRaid)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 4); // 4x4 = 16 cells

    // put one simple 1x1 item in the stash so that used > 0
    JigsawItemInstance item;
    item.kind = ItemKind::Sword;
    item.shape = MakeRectShape(1, 1);
    meta.stash.items.push_back(item);

    int px = 0, py = 0;
    ASSERT_TRUE(FindFreeSpot(meta.stash.grid, item, px, py));
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, px, py));

    meta.metaRunIndex = 3;
    meta.totalItemsExtracted = 5;
    meta.totalItemsLost = 2;
    meta.lastOutcome = RaidOutcomeType::Extracted;

    RaidConfig cfg{};
    cfg.mission.name = "City Streets";

    ExtractionOverlaySummary summary;
    BuildExtractionOverlaySummary(meta, &cfg, summary);

    // check that at least key strings are present and contain the required numbers/words
    ASSERT_FALSE(summary.metaLines.empty());
    ASSERT_FALSE(summary.loadoutLines.empty());

    // Meta: Run#, Stash, Last raid, Last loot
    EXPECT_NE(summary.metaLines[0].find("Run#"), std::string::npos);
    EXPECT_NE(summary.metaLines[0].find("3"), std::string::npos);

    bool stashLineFound = false;
    bool lastRaidFound = false;
    bool lastLootFound = false;

    for (const auto& line : summary.metaLines)
    {
        if (line.find("Stash") != std::string::npos)
        {
            stashLineFound = true;
            EXPECT_NE(line.find("used="), std::string::npos);
            EXPECT_NE(line.find("/16"), std::string::npos);
            EXPECT_NE(line.find("items=1"), std::string::npos);
        }
        if (line.find("Last raid") != std::string::npos)
        {
            lastRaidFound = true;
            EXPECT_NE(line.find("Extracted"), std::string::npos);
        }
        if (line.find("Last loot") != std::string::npos)
        {
            lastLootFound = true;
            EXPECT_NE(line.find("transferred=5"), std::string::npos);
            EXPECT_NE(line.find("lost=2"), std::string::npos);
        }
    }

    EXPECT_TRUE(stashLineFound);
    EXPECT_TRUE(lastRaidFound);
    EXPECT_TRUE(lastLootFound);
}

TEST(DebugOverlayExtractionTests, LoadoutSectionShowsLocationAndContainers)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 2, 2);

    RaidConfig cfg{};
    cfg.mission.name = "Warehouse";

    // basic loadout: 2x1 pockets, 3x2 chest rig, empty backpack 0x0
    cfg.loadout = RaidLoadout{};
    cfg.loadout.pockets.containerKind = ItemKind::Pockets_Default;
    cfg.loadout.pockets.grid = MakeJigsawGrid(2, 1);

    cfg.loadout.chestRig.containerKind = ItemKind::ChestRig_Medium;
    cfg.loadout.chestRig.grid = MakeJigsawGrid(3, 2);

    // backpack will be left uninitialized (0x0), as none

    ExtractionOverlaySummary summary;
    BuildExtractionOverlaySummary(meta, &cfg, summary);

    ASSERT_FALSE(summary.loadoutLines.empty());

    bool locationFound = false;
    bool pocketsFound = false;
    bool chestFound = false;
    bool backpackFound = false;

    for (const auto& line : summary.loadoutLines)
    {
        if (line.find("Location") != std::string::npos)
        {
            locationFound = true;
            EXPECT_NE(line.find("Warehouse"), std::string::npos);
        }
        if (line.find("Pockets") != std::string::npos)
        {
            pocketsFound = true;
            EXPECT_NE(line.find("2x1"), std::string::npos);
        }
        if (line.find("ChestRig") != std::string::npos)
        {
            chestFound = true;
            EXPECT_NE(line.find("3x2"), std::string::npos);
        }
        if (line.find("Backpack") != std::string::npos)
        {
            backpackFound = true;
            // for empty we expect none
            EXPECT_NE(line.find("none"), std::string::npos);
        }
    }

    EXPECT_TRUE(locationFound);
    EXPECT_TRUE(pocketsFound);
    EXPECT_TRUE(chestFound);
    EXPECT_TRUE(backpackFound);
}