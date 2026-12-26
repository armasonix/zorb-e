#include "pch.h"
#include "Gameplay/HubCommerce.h"
#include "Gameplay/Stash.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(HubCommerceTests, StashItemMovesIntoEmptyBackpack)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 4);
    JigsawItemInstance food{};
    food.kind = ItemKind::FoodRation;
    food.shape = MakeRectShape(1, 1);
    int x = 0;
    int y = 0;
    ASSERT_TRUE(FindFreeSpot(meta.stash.grid, food, x, y));
    meta.stash.items.push_back(food);
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, x, y));

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));
    ASSERT_TRUE(TryMoveStashItemToLoadout(meta, loadout, 0));
    EXPECT_TRUE(meta.stash.items.empty());
    ASSERT_EQ(1u, loadout.backpack.items.size());
    EXPECT_EQ(ItemKind::FoodRation, loadout.backpack.items[0].kind);

    JigsawItemInstance extra{};
    extra.kind = ItemKind::Bandage;
    extra.shape = MakeRectShape(1, 1);
    ASSERT_TRUE(FindFreeSpot(meta.stash.grid, extra, x, y));
    meta.stash.items.push_back(extra);
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, x, y));
    ASSERT_TRUE(TryMoveStashItemToLoadout(meta, loadout, 0));
    EXPECT_FALSE(TryMoveStashItemToLoadout(meta, loadout, 0));
    EXPECT_TRUE(meta.stash.items.empty());
    for (const auto& slot : meta.stash.grid.slots)
    {
        if (!slot.occupied)
            continue;
        EXPECT_GE(slot.itemIndex, 0);
        EXPECT_LT(slot.itemIndex, static_cast<int>(meta.stash.items.size()));
    }
}

TEST(HubCommerceTests, WaterKeepsTwoCellShapeInBackpack)
{
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));
    ASSERT_TRUE(TryStoreLootItem(loadout, ItemKind::WaterBottle));
    ASSERT_EQ(1u, loadout.backpack.items.size());
    EXPECT_EQ(2, loadout.backpack.items[0].shape.height);
}

TEST(HubCommerceTests, PurchaseSpendsCreditsAndFillsStash)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 4, 4);
    meta.credits = 40;

    TradeOffer offer{ ItemKind::FoodRation, 15, "Ration" };
    ASSERT_TRUE(TryPurchaseOffer(meta, offer));
    EXPECT_EQ(25, meta.credits);
    EXPECT_EQ(1u, meta.stash.items.size());
    EXPECT_FALSE(TryPurchaseOffer(meta, TradeOffer{ ItemKind::HealthPotion, 100, "Medkit" }));
}

TEST(HubCommerceTests, ExtractQuestPaysOnSuccessfulRaid)
{
    ExtractionMetaState meta{};
    meta.credits = 10;
    ASSERT_TRUE(AcceptHubQuest(meta, HubQuestKind::Extract));
    GrantRaidQuestRewards(meta, true);
    EXPECT_TRUE(IsQuestReady(meta, HubQuestKind::Extract));
    EXPECT_EQ(10, meta.credits);
    ASSERT_TRUE(TryTurnInQuest(meta, HubQuestKind::Extract));
    EXPECT_EQ(70, meta.credits);
    EXPECT_EQ(0, meta.acceptedQuestCount);
    EXPECT_TRUE(IsQuestTurnedIn(meta, HubQuestKind::Extract));
    EXPECT_FALSE(TraderListsQuest(meta, 2001, HubQuestKind::Extract));
}

TEST(HubCommerceTests, KillQuestPaysWhenGoalMet)
{
    ExtractionMetaState meta{};
    meta.credits = 0;
    ASSERT_TRUE(AcceptHubQuest(meta, HubQuestKind::Eliminate));
    NoteQuestKill(meta);
    NoteQuestKill(meta);
    NoteQuestKill(meta);
    GrantRaidQuestRewards(meta, true);
    EXPECT_TRUE(IsQuestReady(meta, HubQuestKind::Eliminate));
    ASSERT_TRUE(TryTurnInQuest(meta, HubQuestKind::Eliminate));
    EXPECT_EQ(80, meta.credits);
}

TEST(HubCommerceTests, FindKeyAndOpenDoorQuestsTurnInAtTheTrader)
{
    ExtractionMetaState keyQuest{};
    ASSERT_TRUE(AcceptHubQuest(keyQuest, HubQuestKind::FindKey));
    keyQuest.keysFound = 1;
    GrantRaidQuestRewards(keyQuest, true);
    EXPECT_TRUE(IsQuestReady(keyQuest, HubQuestKind::FindKey));
    EXPECT_EQ("Find a key: 1/1 ready", QuestProgressText(keyQuest, HubQuestKind::FindKey));
    ASSERT_TRUE(TryTurnInQuest(keyQuest, HubQuestKind::FindKey));
    EXPECT_EQ(140, keyQuest.credits);

    ExtractionMetaState doorQuest{};
    ASSERT_TRUE(AcceptHubQuest(doorQuest, HubQuestKind::OpenDoor));
    EXPECT_EQ("Open a door: 0/1", QuestProgressText(doorQuest, HubQuestKind::OpenDoor));
    doorQuest.doorsOpened = 1;
    GrantRaidQuestRewards(doorQuest, true);
    ASSERT_TRUE(TryTurnInQuest(doorQuest, HubQuestKind::OpenDoor));
    EXPECT_EQ(170, doorQuest.credits);
    EXPECT_EQ(0, doorQuest.acceptedQuestCount);
}

TEST(HubCommerceTests, TradersSellDifferentGoodsAndArmorEquips)
{
    std::vector<TradeOffer> provisions;
    std::vector<TradeOffer> weapons;
    std::vector<TradeOffer> armor;
    FillTraderOffers(2001, provisions);
    FillTraderOffers(2002, weapons);
    FillTraderOffers(2003, armor);

    ASSERT_FALSE(provisions.empty());
    ASSERT_FALSE(weapons.empty());
    ASSERT_FALSE(armor.empty());
    EXPECT_EQ(ItemKind::FoodRation, provisions[1].kind);
    EXPECT_EQ(ItemKind::AK47, weapons[3].kind);
    EXPECT_EQ(ItemKind::ArmorVest, armor[1].kind);

    ExtractionMetaState meta{};
    meta.credits = 100;
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryBuyOfferIntoLoadout(meta, loadout, armor[1]));
    EXPECT_EQ(30, meta.credits);
    const EquipmentSlot* chest = FindSlot(loadout, EquipmentSlotType::Chest);
    ASSERT_NE(nullptr, chest);
    EXPECT_TRUE(chest->occupied);
    EXPECT_EQ(ItemKind::ArmorVest, chest->itemKind);
    EXPECT_EQ(8, chest->durability);
}

TEST(HubCommerceTests, BossArtifactAndExitQuestsTurnInAtTheTrader)
{
    ExtractionMetaState boss{};
    ASSERT_TRUE(AcceptHubQuest(boss, HubQuestKind::KillBoss));
    EXPECT_EQ("Kill the boss: 0/1", QuestProgressText(boss, HubQuestKind::KillBoss));
    boss.bossKilled = 1;
    GrantRaidQuestRewards(boss, true);
    ASSERT_TRUE(TryTurnInQuest(boss, HubQuestKind::KillBoss));
    EXPECT_EQ(220, boss.credits);

    ExtractionMetaState artifact{};
    ASSERT_TRUE(AcceptHubQuest(artifact, HubQuestKind::RecoverArtifact));
    artifact.artifactFound = 1;
    GrantRaidQuestRewards(artifact, true);
    EXPECT_EQ("Bring the artifact: 1/1 ready", QuestProgressText(artifact, HubQuestKind::RecoverArtifact));
    ASSERT_TRUE(TryTurnInQuest(artifact, HubQuestKind::RecoverArtifact));
    EXPECT_EQ(200, artifact.credits);

    ExtractionMetaState exitQuest{};
    ASSERT_TRUE(AcceptHubQuest(exitQuest, HubQuestKind::OpenExit));
    exitQuest.exitOpened = 1;
    GrantRaidQuestRewards(exitQuest, true);
    ASSERT_TRUE(TryTurnInQuest(exitQuest, HubQuestKind::OpenExit));
    EXPECT_EQ(190, exitQuest.credits);
}

TEST(HubCommerceTests, SeveralQuestsTurnInOneByOneAndLeaveTheTrader)
{
    ExtractionMetaState meta{};
    meta.credits = 0;
    ASSERT_TRUE(AcceptHubQuest(meta, HubQuestKind::FindKey));
    ASSERT_TRUE(AcceptHubQuest(meta, HubQuestKind::Eliminate));
    EXPECT_EQ(2, meta.acceptedQuestCount);
    meta.keysFound = 1;
    EXPECT_TRUE(IsQuestReady(meta, HubQuestKind::FindKey));
    EXPECT_FALSE(IsQuestReady(meta, HubQuestKind::Eliminate));

    std::vector<std::string> lines;
    FillQuestJournalLines(meta, lines);
    ASSERT_EQ(2u, lines.size());
    EXPECT_EQ("Mira: Find a key: 1/1 ready", lines[0]);
    EXPECT_EQ("Rook: Eliminate 0/3", lines[1]);

    ASSERT_TRUE(TryTurnInQuest(meta, HubQuestKind::FindKey));
    EXPECT_TRUE(IsQuestTurnedIn(meta, HubQuestKind::FindKey));
    EXPECT_FALSE(IsQuestAccepted(meta, HubQuestKind::FindKey));
    EXPECT_TRUE(IsQuestAccepted(meta, HubQuestKind::Eliminate));
    EXPECT_FALSE(TraderListsQuest(meta, 2001, HubQuestKind::FindKey));
    EXPECT_FALSE(AcceptHubQuest(meta, HubQuestKind::FindKey));
    EXPECT_EQ(40, meta.credits);
    meta.questKills = 2;

    RefreshTraderQuests(meta);
    EXPECT_TRUE(TraderListsQuest(meta, 2001, HubQuestKind::FindKey));
    EXPECT_EQ(0, meta.keysFound);
    EXPECT_TRUE(IsQuestAccepted(meta, HubQuestKind::Eliminate));
    EXPECT_EQ(2, meta.questKills);
}

TEST(HubCommerceTests, BuyAndSellLoadoutItemsChangeCredits)
{
    ExtractionMetaState meta{};
    meta.credits = 40;
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));

    TradeOffer offer{ ItemKind::FoodRation, 15, "Ration" };
    ASSERT_TRUE(TryBuyOfferIntoLoadout(meta, loadout, offer));
    EXPECT_EQ(25, meta.credits);
    ASSERT_EQ(1u, loadout.backpack.items.size());

    ASSERT_TRUE(TrySellContainerItem(meta, loadout.backpack, 0));
    EXPECT_EQ(32, meta.credits);
    EXPECT_TRUE(loadout.backpack.items.empty());
    EXPECT_FALSE(TrySellContainerItem(meta, loadout.backpack, 0));
}

TEST(HubCommerceTests, StashArmorGoesIntoBackpackNotOntoTheBody)
{
    ExtractionMetaState meta{};
    InitializeStash(meta.stash, 6, 6);
    JigsawItemInstance vest{};
    vest.kind = ItemKind::ArmorVest;
    vest.shape = GetShapeForItemKind(ItemKind::ArmorVest);
    int x = 0;
    int y = 0;
    ASSERT_TRUE(FindFreeSpot(meta.stash.grid, vest, x, y));
    meta.stash.items.push_back(vest);
    ASSERT_TRUE(Place(meta.stash.grid, meta.stash.items, 0, x, y));

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));
    ASSERT_TRUE(TryMoveStashItemToLoadout(meta, loadout, 0));
    EXPECT_TRUE(meta.stash.items.empty());
    ASSERT_EQ(1u, loadout.backpack.items.size());
    EXPECT_EQ(ItemKind::ArmorVest, loadout.backpack.items[0].kind);
    const EquipmentSlot* chest = FindSlot(loadout, EquipmentSlotType::Chest);
    ASSERT_NE(nullptr, chest);
    EXPECT_FALSE(chest->occupied);
}