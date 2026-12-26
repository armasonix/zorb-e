#include "pch.h"
#include "HubCommerce.h"
#include "JigsawInventory.h"
#include "Stash.h"

namespace Zorb::Gameplay
{
    void FillTraderOffers(NpcId traderId, std::vector<TradeOffer>& outOffers)
    {
        outOffers.clear();
        if (traderId == 2002)
        {
            outOffers.push_back(TradeOffer{ ItemKind::Sword, 40, "Sword" });
            outOffers.push_back(TradeOffer{ ItemKind::Axe, 45, "Axe" });
            outOffers.push_back(TradeOffer{ ItemKind::Colt1911, 80, "Pistol" });
            outOffers.push_back(TradeOffer{ ItemKind::AK47, 140, "AK-47" });
            outOffers.push_back(TradeOffer{ ItemKind::Ammo_9mm, 10, "9mm ammo" });
            return;
        }
        if (traderId == 2003)
        {
            outOffers.push_back(TradeOffer{ ItemKind::ArmorHelmet, 50, "Helmet" });
            outOffers.push_back(TradeOffer{ ItemKind::ArmorVest, 70, "Vest" });
            outOffers.push_back(TradeOffer{ ItemKind::ArmorGloves, 30, "Gloves" });
            outOffers.push_back(TradeOffer{ ItemKind::ArmorPants, 55, "Pants" });
            outOffers.push_back(TradeOffer{ ItemKind::ArmorBoots, 40, "Boots" });
            return;
        }

        outOffers.push_back(TradeOffer{ ItemKind::HealthPotion, 25, "Medkit" });
        outOffers.push_back(TradeOffer{ ItemKind::FoodRation, 15, "Ration" });
        outOffers.push_back(TradeOffer{ ItemKind::WaterBottle, 12, "Water" });
        outOffers.push_back(TradeOffer{ ItemKind::Bandage, 20, "Bandage" });
        outOffers.push_back(TradeOffer{ ItemKind::Antidote, 30, "Antidote" });
    }

    bool TryPurchaseOffer(ExtractionMetaState& meta, const TradeOffer& offer)
    {
        if (offer.kind == ItemKind::None || offer.price <= 0)
            return false;
        if (meta.credits < offer.price)
            return false;
        if (!meta.stash.grid.IsValid())
            return false;

        JigsawItemInstance inst{};
        inst.kind = offer.kind;
        inst.shape = GetShapeForItemKind(offer.kind);
        int x = 0;
        int y = 0;
        if (!FindFreeSpot(meta.stash.grid, inst, x, y))
            return false;

        meta.stash.items.push_back(inst);
        const int index = static_cast<int>(meta.stash.items.size()) - 1;
        if (!Place(meta.stash.grid, meta.stash.items, index, x, y))
        {
            meta.stash.items.pop_back();
            return false;
        }

        meta.credits -= offer.price;
        return true;
    }

    bool TryBuyOfferIntoLoadout(ExtractionMetaState& meta, RaidLoadout& loadout, const TradeOffer& offer)
    {
        if (offer.kind == ItemKind::None || offer.price <= 0)
            return false;
        if (meta.credits < offer.price)
            return false;

        const bool gear = offer.kind == ItemKind::AK47
            || offer.kind == ItemKind::Colt1911
            || offer.kind == ItemKind::Sword
            || offer.kind == ItemKind::Axe
            || IsArmorItem(offer.kind);
        if (gear)
        {
            if (!TryEquipCarriedGear(loadout, offer.kind))
                return false;
            meta.credits -= offer.price;
            return true;
        }

        const bool stored = TryStoreLootItem(loadout, offer.kind);
        if (!stored)
            return false;
        meta.credits -= offer.price;
        return true;
    }

    int SellPriceFor(ItemKind kind) noexcept
    {
        switch (kind)
        {
        case ItemKind::HealthPotion: return 12;
        case ItemKind::FoodRation: return 7;
        case ItemKind::WaterBottle: return 8;
        case ItemKind::Bandage: return 10;
        case ItemKind::Antidote: return 10;
        case ItemKind::Ammo_9mm: return 4;
        case ItemKind::Artifact: return 50;
        case ItemKind::ExitKey: return 15;
        case ItemKind::ArmorHelmet:
        case ItemKind::ArmorVest:
        case ItemKind::ArmorPants:
            return 20;
        case ItemKind::ArmorGloves:
        case ItemKind::ArmorBoots:
            return 12;
        default: return 5;
        }
    }

    bool TrySellContainerItem(ExtractionMetaState& meta, ContainerInstance& container, int itemIndex)
    {
        if (itemIndex < 0 || itemIndex >= static_cast<int>(container.items.size()))
            return false;
        const int price = SellPriceFor(container.items[static_cast<std::size_t>(itemIndex)].kind);
        if (price <= 0)
            return false;

        container.items.erase(container.items.begin() + itemIndex);
        const int width = container.grid.IsValid() ? container.grid.width : 0;
        const int height = container.grid.IsValid() ? container.grid.height : 0;
        const std::vector<JigsawItemInstance> kept = container.items;
        if (width > 0 && height > 0)
            container.grid = MakeJigsawGrid(width, height);
        container.items.clear();
        for (JigsawItemInstance inst : kept)
        {
            if (!inst.shape.IsValid() || inst.shape.IsEmpty())
                inst.shape = GetShapeForItemKind(inst.kind);
            int x = 0;
            int y = 0;
            if (!container.grid.IsValid() || !FindFreeSpot(container.grid, inst, x, y))
                continue;
            container.items.push_back(inst);
            const int index = static_cast<int>(container.items.size()) - 1;
            if (!Place(container.grid, container.items, index, x, y))
                container.items.pop_back();
        }
        meta.credits += price;
        return true;
    }

    int DefaultQuestGiver(HubQuestKind quest) noexcept
    {
        switch (quest)
        {
        case HubQuestKind::Extract:
        case HubQuestKind::FindKey:
        case HubQuestKind::OpenDoor:
            return 2001;
        case HubQuestKind::Eliminate:
        case HubQuestKind::KillBoss:
            return 2002;
        case HubQuestKind::RecoverArtifact:
        case HubQuestKind::OpenExit:
            return 2003;
        default:
            return 0;
        }
    }

    const char* QuestGiverName(int giverId) noexcept
    {
        if (giverId == 2001)
            return "Mira";
        if (giverId == 2002)
            return "Rook";
        if (giverId == 2003)
            return "Vasil";
        return "Trader";
    }

    const char* QuestTitle(HubQuestKind quest) noexcept
    {
        switch (quest)
        {
        case HubQuestKind::Extract: return "Extract from the raid";
        case HubQuestKind::Eliminate: return "Eliminate 3 enemies";
        case HubQuestKind::FindKey: return "Find a door key";
        case HubQuestKind::OpenDoor: return "Open a locked door";
        case HubQuestKind::KillBoss: return "Kill the boss";
        case HubQuestKind::RecoverArtifact: return "Bring the artifact";
        case HubQuestKind::OpenExit: return "Open the exit";
        default: return "Quest";
        }
    }

    bool QuestOfferedBy(int traderId, HubQuestKind quest) noexcept
    {
        return traderId != 0 && DefaultQuestGiver(quest) == traderId;
    }

    bool IsQuestTurnedIn(const ExtractionMetaState& meta, HubQuestKind quest) noexcept
    {
        const int bit = 1 << static_cast<int>(quest);
        return (meta.turnedInQuestMask & bit) != 0;
    }

    bool IsQuestAccepted(const ExtractionMetaState& meta, HubQuestKind quest) noexcept
    {
        const int kind = static_cast<int>(quest);
        for (int i = 0; i < meta.acceptedQuestCount; ++i)
        {
            if (meta.acceptedQuests[i].kind == kind)
                return true;
        }
        return false;
    }

    bool IsQuestReady(const ExtractionMetaState& meta, HubQuestKind quest) noexcept
    {
        if (!IsQuestAccepted(meta, quest))
            return false;
        switch (quest)
        {
        case HubQuestKind::Extract:
            return meta.extractReady;
        case HubQuestKind::Eliminate:
            return meta.questKills >= meta.questKillGoal;
        case HubQuestKind::FindKey:
            return meta.keysFound >= 1;
        case HubQuestKind::OpenDoor:
            return meta.doorsOpened >= 1;
        case HubQuestKind::KillBoss:
            return meta.bossKilled >= 1;
        case HubQuestKind::RecoverArtifact:
            return meta.artifactFound >= 1;
        case HubQuestKind::OpenExit:
            return meta.exitOpened >= 1;
        default:
            return false;
        }
    }

    bool TraderListsQuest(const ExtractionMetaState& meta, int traderId, HubQuestKind quest) noexcept
    {
        return QuestOfferedBy(traderId, quest) && !IsQuestTurnedIn(meta, quest);
    }

    bool AcceptHubQuest(ExtractionMetaState& meta, HubQuestKind quest, int giverId)
    {
        if (quest == HubQuestKind::None || IsQuestTurnedIn(meta, quest) || IsQuestAccepted(meta, quest))
            return false;
        if (meta.acceptedQuestCount >= kMaxAcceptedQuests)
            return false;
        if (giverId == 0)
            giverId = DefaultQuestGiver(quest);
        AcceptedHubQuest accepted{};
        accepted.kind = static_cast<int>(quest);
        accepted.giverId = giverId;
        meta.acceptedQuests[meta.acceptedQuestCount] = accepted;
        ++meta.acceptedQuestCount;
        meta.questKillGoal = 3;
        return true;
    }

    bool AcceptHubQuest(ExtractionMetaState& meta, HubQuestKind quest)
    {
        return AcceptHubQuest(meta, quest, DefaultQuestGiver(quest));
    }

    bool TryTurnInQuest(ExtractionMetaState& meta, HubQuestKind quest)
    {
        if (!IsQuestReady(meta, quest))
            return false;
        if (quest == HubQuestKind::Extract)
            meta.credits += 60;
        else if (quest == HubQuestKind::Eliminate)
            meta.credits += 80;
        else if (quest == HubQuestKind::FindKey)
            meta.credits += 40;
        else if (quest == HubQuestKind::OpenDoor)
            meta.credits += 70;
        else if (quest == HubQuestKind::KillBoss)
            meta.credits += 120;
        else if (quest == HubQuestKind::RecoverArtifact)
            meta.credits += 100;
        else if (quest == HubQuestKind::OpenExit)
            meta.credits += 90;
        else
            return false;

        const int kind = static_cast<int>(quest);
        for (int i = 0; i < meta.acceptedQuestCount; ++i)
        {
            if (meta.acceptedQuests[i].kind != kind)
                continue;
            for (int j = i; j + 1 < meta.acceptedQuestCount; ++j)
                meta.acceptedQuests[j] = meta.acceptedQuests[j + 1];
            --meta.acceptedQuestCount;
            meta.acceptedQuests[meta.acceptedQuestCount] = {};
            break;
        }
        meta.turnedInQuestMask |= (1 << kind);
        if (quest == HubQuestKind::Extract)
            meta.extractReady = false;
        return true;
    }

    void NoteQuestKill(ExtractionMetaState& meta)
    {
        if (!IsQuestAccepted(meta, HubQuestKind::Eliminate))
            return;
        ++meta.questKills;
    }

    const char* ItemKindLabel(ItemKind kind) noexcept
    {
        switch (kind)
        {
        case ItemKind::HealthPotion: return "Health potion";
        case ItemKind::FoodRation: return "Food";
        case ItemKind::WaterBottle: return "Water";
        case ItemKind::Bandage: return "Bandage";
        case ItemKind::Antidote: return "Antidote";
        case ItemKind::Ammo_9mm: return "9mm ammo";
        case ItemKind::DoorKey: return "Door key";
        case ItemKind::ExitKey: return "Exit key";
        case ItemKind::Artifact: return "Artifact";
        case ItemKind::ArmorHelmet: return "Helmet";
        case ItemKind::ArmorVest: return "Vest";
        case ItemKind::ArmorGloves: return "Gloves";
        case ItemKind::ArmorPants: return "Pants";
        case ItemKind::ArmorBoots: return "Boots";
        case ItemKind::Sword: return "Sword";
        case ItemKind::Axe: return "Axe";
        case ItemKind::AK47: return "AK-47";
        case ItemKind::Colt1911: return "Pistol";
        case ItemKind::Backpack_3x3:
        case ItemKind::Backpack_5x5:
        case ItemKind::Backpack_7x7:
            return "Backpack";
        default:
            return "Item";
        }
    }

    bool TryMoveStashItemToLoadout(ExtractionMetaState& meta, RaidLoadout& loadout, int itemIndex)
    {
        if (itemIndex < 0 || itemIndex >= static_cast<int>(meta.stash.items.size()))
            return false;

        const ItemKind kind = meta.stash.items[static_cast<std::size_t>(itemIndex)].kind;
        bool stored = false;

        const bool gear = kind == ItemKind::AK47
            || kind == ItemKind::Colt1911
            || kind == ItemKind::Sword
            || kind == ItemKind::Axe
            || IsBackpackItem(kind);
        if (IsArmorItem(kind))
            stored = TryStoreLootItem(loadout, kind);
        else if (gear)
            stored = TryEquipCarriedGear(loadout, kind);
        else
            stored = TryStoreLootItem(loadout, kind);

        if (!stored)
            return false;

        meta.stash.items.erase(meta.stash.items.begin() + itemIndex);
        const int width = meta.stash.grid.IsValid() ? meta.stash.grid.width : 10;
        const int height = meta.stash.grid.IsValid() ? meta.stash.grid.height : 10;
        const std::vector<JigsawItemInstance> kept = meta.stash.items;
        InitializeStash(meta.stash, width, height);
        for (JigsawItemInstance inst : kept)
        {
            if (!inst.shape.IsValid() || inst.shape.IsEmpty())
                inst.shape = GetShapeForItemKind(inst.kind);
            int x = 0;
            int y = 0;
            if (!FindFreeSpot(meta.stash.grid, inst, x, y))
                continue;
            meta.stash.items.push_back(inst);
            const int index = static_cast<int>(meta.stash.items.size()) - 1;
            if (!Place(meta.stash.grid, meta.stash.items, index, x, y))
                meta.stash.items.pop_back();
        }
        return true;
    }

    void GrantRaidQuestRewards(ExtractionMetaState& meta, bool extracted)
    {
        if (!extracted)
        {
            meta.questKills = 0;
            meta.keysFound = 0;
            meta.doorsOpened = 0;
            meta.bossKilled = 0;
            meta.artifactFound = 0;
            meta.exitOpened = 0;
            meta.extractReady = false;
            return;
        }

        if (IsQuestAccepted(meta, HubQuestKind::Extract))
            meta.extractReady = true;
    }

    void RefreshTraderQuests(ExtractionMetaState& meta)
    {
        meta.turnedInQuestMask = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::Extract))
            meta.extractReady = false;
        if (!IsQuestAccepted(meta, HubQuestKind::Eliminate))
            meta.questKills = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::FindKey))
            meta.keysFound = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::OpenDoor))
            meta.doorsOpened = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::KillBoss))
            meta.bossKilled = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::RecoverArtifact))
            meta.artifactFound = 0;
        if (!IsQuestAccepted(meta, HubQuestKind::OpenExit))
            meta.exitOpened = 0;
    }

    std::string QuestProgressText(const ExtractionMetaState& meta, HubQuestKind quest)
    {
        switch (quest)
        {
        case HubQuestKind::Extract:
            return meta.extractReady ? "Reach the exit: ready" : "Reach the exit";
        case HubQuestKind::Eliminate:
        {
            std::string line = "Eliminate " + std::to_string(meta.questKills)
                + "/" + std::to_string(meta.questKillGoal);
            if (meta.questKills >= meta.questKillGoal)
                line += " ready";
            return line;
        }
        case HubQuestKind::FindKey:
            return meta.keysFound >= 1 ? "Find a key: 1/1 ready" : "Find a key: 0/1";
        case HubQuestKind::OpenDoor:
            return meta.doorsOpened >= 1 ? "Open a door: 1/1 ready" : "Open a door: 0/1";
        case HubQuestKind::KillBoss:
            return meta.bossKilled >= 1 ? "Kill the boss: 1/1 ready" : "Kill the boss: 0/1";
        case HubQuestKind::RecoverArtifact:
            return meta.artifactFound >= 1 ? "Bring the artifact: 1/1 ready" : "Bring the artifact: 0/1";
        case HubQuestKind::OpenExit:
            return meta.exitOpened >= 1 ? "Open the exit: 1/1 ready" : "Open the exit: 0/1";
        default:
            return "No active quest";
        }
    }

    void FillQuestJournalLines(const ExtractionMetaState& meta, std::vector<std::string>& outLines)
    {
        outLines.clear();
        for (int i = 0; i < meta.acceptedQuestCount; ++i)
        {
            const HubQuestKind kind = static_cast<HubQuestKind>(meta.acceptedQuests[i].kind);
            std::string line = QuestGiverName(meta.acceptedQuests[i].giverId);
            line += ": ";
            line += QuestProgressText(meta, kind);
            outLines.push_back(line);
        }
    }
}