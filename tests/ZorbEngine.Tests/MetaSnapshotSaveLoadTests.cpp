#include "pch.h"
#include "gtest/gtest.h"
#include "core/RunMetadata.h"
#include "gameplay/Components.h"
#include "gameplay/RpgState.h"
#include "gameplay/ExtractionLoop.h"
#include "gameplay/Stash.h"
#include "gameplay/JigsawInventory.h"
#include "gameplay/RaidLoadout.h"
#include "gameplay/SaveLoadMeta.h"

using namespace Zorb::Core;
using namespace Zorb::Gameplay;

TEST(MetaSnapshotSaveLoadTests, FullMetaSnapshotRoundTripsThroughBuffer)
{
    // build synthetic runtime state

    RunMetadata run(3, 123456u);
    run.currentDepth = 2;

    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 2);
    meta.metaRunIndex = 5;
    meta.totalItemsExtracted = 7;
    meta.totalItemsLost = 2;
    meta.lastOutcome = RaidOutcomeType::Extracted;

    // pre-fill stash with one 1x1 item at 0,0
    JigsawItemInstance stashItem{};
    stashItem.kind = ItemKind::FoodRation;
    stashItem.shape = GetShapeForItemKind(stashItem.kind);
    meta.stash.items.push_back(stashItem);
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, 0, 0));

    RpgStateBundle rpg{};
    rpg.attributes.strength = 8;
    rpg.attributes.dexterity = 6;
    rpg.attributes.intellect = 4;
    rpg.attributes.constitution = 9;
    rpg.attributes.luck = 5;

    rpg.progression.level = 2;
    rpg.progression.currentXp = 25;
    rpg.progression.xpToNext = 60;
    rpg.progression.attributePoints = 1;
    rpg.progression.perkPoints = 1;

    rpg.ownedPerks.unlocked.push_back(PerkId::StrongBack);
    rpg.ownedPerks.unlocked.push_back(PerkId::QuickReflexes);

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    // equip a sword in primary weapon
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon,
        ItemKind::Sword));
    // equip a small chest rig and store one item
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::ChestRig,
        ItemKind::ChestRig_Small));
    ASSERT_TRUE(loadout.chestRig.grid.IsValid());

    {
        JigsawItemInstance rigItem{};
        rigItem.kind = ItemKind::HealthPotion;
        rigItem.shape = GetShapeForItemKind(rigItem.kind);
        ASSERT_TRUE(TryStoreLootItem(loadout, rigItem.kind));
    }

    // save

    std::vector<std::uint8_t> buffer;
    ASSERT_TRUE(SaveMetaToBuffer(meta, run, rpg, loadout, buffer));
    ASSERT_FALSE(buffer.empty());

    // load into fresh state

    RunMetadata run2(0, 0u);
    ExtractionMetaState meta2{};
    RpgStateBundle rpg2{};
    RaidLoadout loadout2{};

    ASSERT_TRUE(LoadMetaFromBuffer(meta2, run2, rpg2, loadout2, buffer));

    // checks run

    EXPECT_EQ(run.runIndex, run2.runIndex);
    EXPECT_EQ(run.baseSeed, run2.baseSeed);
    EXPECT_EQ(run.currentDepth, run2.currentDepth);

    // checks extraction meta

    EXPECT_EQ(meta.metaRunIndex, meta2.metaRunIndex);
    EXPECT_EQ(meta.totalItemsExtracted, meta2.totalItemsExtracted);
    EXPECT_EQ(meta.totalItemsLost, meta2.totalItemsLost);
    EXPECT_EQ(meta.lastOutcome, meta2.lastOutcome);

    // stash dimensions should match
    EXPECT_EQ(meta.stash.grid.width, meta2.stash.grid.width);
    EXPECT_EQ(meta.stash.grid.height, meta2.stash.grid.height);
    // there should be at least one item
    EXPECT_EQ(meta.stash.items.size(), meta2.stash.items.size());

    // checks RPG state

    EXPECT_EQ(rpg.attributes.strength, rpg2.attributes.strength);
    EXPECT_EQ(rpg.attributes.dexterity, rpg2.attributes.dexterity);
    EXPECT_EQ(rpg.attributes.intellect, rpg2.attributes.intellect);
    EXPECT_EQ(rpg.attributes.constitution, rpg2.attributes.constitution);
    EXPECT_EQ(rpg.attributes.luck, rpg2.attributes.luck);

    EXPECT_EQ(rpg.progression.level, rpg2.progression.level);
    EXPECT_EQ(rpg.progression.currentXp, rpg2.progression.currentXp);
    EXPECT_EQ(rpg.progression.xpToNext, rpg2.progression.xpToNext);
    EXPECT_EQ(rpg.progression.attributePoints, rpg2.progression.attributePoints);
    EXPECT_EQ(rpg.progression.perkPoints, rpg2.progression.perkPoints);

    ASSERT_EQ(rpg.ownedPerks.unlocked.size(),
        rpg2.ownedPerks.unlocked.size());

    // checks loadout

    {
        ItemKind weaponKind{};
        ASSERT_TRUE(GetEquippedItemKind(loadout2,
            EquipmentSlotType::PrimaryWeapon,
            weaponKind));
        EXPECT_EQ(ItemKind::Sword, weaponKind);
    }

    // chest rig container should be valid and contain at least one item
    EXPECT_TRUE(loadout2.chestRig.grid.IsValid());
    EXPECT_FALSE(loadout2.chestRig.items.empty());
}