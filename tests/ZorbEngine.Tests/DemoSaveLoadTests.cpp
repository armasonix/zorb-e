#include "pch.h"
#include "gtest/gtest.h"
#include "Gameplay/MetaSaveLoadFile.h"
#include "Gameplay/ExtractionLoop.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/RpgState.h"
#include "Gameplay/Stash.h"
#include "core/RunMetadata.h"

using namespace Zorb::Gameplay;
using Zorb::Core::RunMetadata;

TEST(DemoSaveLoadTests, MetaRoundTripThroughFilePreservesKeyFields)
{
    const char* kTestPath = "zorb_demo_meta_test.sav";

    // --- original meta state ---
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 6, 4); // 24 cells

    // put a simple 1x1 item into the stash.
    JigsawItemInstance item{};
    item.kind = ItemKind::Sword;
    item.shape = MakeRectShape(1, 1);
    meta.stash.items.push_back(item);

    int px = 0;
    int py = 0;
    ASSERT_TRUE(FindFreeSpot(meta.stash.grid, item, px, py));
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, px, py));

    meta.metaRunIndex = 5;
    meta.totalItemsExtracted = 7;
    meta.totalItemsLost = 1;
    meta.lastOutcome = RaidOutcomeType::Extracted;

    // Run metadata
    RunMetadata run(2u, 12345u);
    run.currentDepth = 3;

    // RPG bundle
    RpgStateBundle rpg{};
    rpg.attributes.strength = 8;
    rpg.attributes.dexterity = 6;
    rpg.attributes.intellect = 4;
    rpg.attributes.constitution = 7;
    rpg.attributes.luck = 3;

    rpg.progression.level = 4;
    rpg.progression.currentXp = 50;
    rpg.progression.xpToNext = RpgProgression::ComputeXpToNext(4);
    rpg.progression.attributePoints = 2;
    rpg.progression.perkPoints = 1;

    rpg.ownedPerks.unlocked.push_back(static_cast<PerkId>(1));
    rpg.ownedPerks.unlocked.push_back(static_cast<PerkId>(3));

    // Simple loadout: one pocket container, no backpack
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    loadout.pockets.containerKind = ItemKind::Pockets_Default;
    loadout.pockets.grid = MakeJigsawGrid(2, 1);

    // --- save to file ---
    ASSERT_TRUE(SaveMetaToFile(meta, run, rpg, loadout, kTestPath));

    // --- load into a fresh set of structures ---
    ExtractionMetaState loadedMeta{};
    InitializeStash(loadedMeta.stash, 1, 1); // will be overwritten

    RunMetadata loadedRun(0u, 0u);
    RpgStateBundle loadedRpg{};
    RaidLoadout loadedLoadout{};

    ASSERT_TRUE(LoadMetaFromFile(
        loadedMeta,
        loadedRun,
        loadedRpg,
        loadedLoadout,
        kTestPath));

    // Meta invariants
    EXPECT_EQ(5u, loadedMeta.metaRunIndex);
    EXPECT_EQ(7u, loadedMeta.totalItemsExtracted);
    EXPECT_EQ(1u, loadedMeta.totalItemsLost);
    EXPECT_EQ(RaidOutcomeType::Extracted, loadedMeta.lastOutcome);

    EXPECT_EQ(6, loadedMeta.stash.grid.width);
    EXPECT_EQ(4, loadedMeta.stash.grid.height);
    EXPECT_EQ(1u, loadedMeta.stash.items.size());

    // Run metadata invariants
    EXPECT_EQ(run.runIndex, loadedRun.runIndex);
    EXPECT_EQ(run.baseSeed, loadedRun.baseSeed);
    EXPECT_EQ(run.currentDepth, loadedRun.currentDepth);

    // RPG attributes and progression
    EXPECT_EQ(rpg.attributes.strength, loadedRpg.attributes.strength);
    EXPECT_EQ(rpg.attributes.dexterity, loadedRpg.attributes.dexterity);
    EXPECT_EQ(rpg.attributes.constitution, loadedRpg.attributes.constitution);
    EXPECT_EQ(rpg.progression.level, loadedRpg.progression.level);
    EXPECT_EQ(rpg.progression.currentXp, loadedRpg.progression.currentXp);
    EXPECT_EQ(rpg.progression.perkPoints, loadedRpg.progression.perkPoints);

    ASSERT_EQ(rpg.ownedPerks.unlocked.size(), loadedRpg.ownedPerks.unlocked.size());
    EXPECT_EQ(rpg.ownedPerks.unlocked[0], loadedRpg.ownedPerks.unlocked[0]);
    EXPECT_EQ(rpg.ownedPerks.unlocked[1], loadedRpg.ownedPerks.unlocked[1]);

    // Loadout basics pockets container preserved
    EXPECT_EQ(loadout.pockets.grid.width, loadedLoadout.pockets.grid.width);
    EXPECT_EQ(loadout.pockets.grid.height, loadedLoadout.pockets.grid.height);
    EXPECT_EQ(loadout.pockets.containerKind, loadedLoadout.pockets.containerKind);
}