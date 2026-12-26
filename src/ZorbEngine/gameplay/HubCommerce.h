#pragma once
#include "ExtractionLoop.h"
#include "RaidLoadout.h"
#include <string>
#include <vector>

namespace Zorb::Gameplay
{
    enum class HubQuestKind : int
    {
        None = 0,
        Extract = 1,
        Eliminate = 2,
        FindKey = 3,
        OpenDoor = 4,
        KillBoss = 5,
        RecoverArtifact = 6,
        OpenExit = 7
    };

    struct TradeOffer
    {
        ItemKind kind = ItemKind::None;
        int price = 0;
        const char* label = "";
    };

    void FillTraderOffers(NpcId traderId, std::vector<TradeOffer>& outOffers);
    bool TryPurchaseOffer(ExtractionMetaState& meta, const TradeOffer& offer);
    bool TryBuyOfferIntoLoadout(ExtractionMetaState& meta, RaidLoadout& loadout, const TradeOffer& offer);
    bool TrySellContainerItem(ExtractionMetaState& meta, ContainerInstance& container, int itemIndex);
    int SellPriceFor(ItemKind kind) noexcept;
    int DefaultQuestGiver(HubQuestKind quest) noexcept;
    const char* QuestGiverName(int giverId) noexcept;
    const char* QuestTitle(HubQuestKind quest) noexcept;
    bool QuestOfferedBy(int traderId, HubQuestKind quest) noexcept;
    bool IsQuestTurnedIn(const ExtractionMetaState& meta, HubQuestKind quest) noexcept;
    bool IsQuestAccepted(const ExtractionMetaState& meta, HubQuestKind quest) noexcept;
    bool IsQuestReady(const ExtractionMetaState& meta, HubQuestKind quest) noexcept;
    bool TraderListsQuest(const ExtractionMetaState& meta, int traderId, HubQuestKind quest) noexcept;
    bool AcceptHubQuest(ExtractionMetaState& meta, HubQuestKind quest, int giverId);
    bool AcceptHubQuest(ExtractionMetaState& meta, HubQuestKind quest);
    bool TryTurnInQuest(ExtractionMetaState& meta, HubQuestKind quest);
    void NoteQuestKill(ExtractionMetaState& meta);
    void GrantRaidQuestRewards(ExtractionMetaState& meta, bool extracted);
    void RefreshTraderQuests(ExtractionMetaState& meta);

    const char* ItemKindLabel(ItemKind kind) noexcept;
    std::string QuestProgressText(const ExtractionMetaState& meta, HubQuestKind quest);
    void FillQuestJournalLines(const ExtractionMetaState& meta, std::vector<std::string>& outLines);

    /// moves one stash item into an empty equipment slot or a raid container.
    /// returns false when the item does not fit; stash is unchanged then.
    bool TryMoveStashItemToLoadout(ExtractionMetaState& meta, RaidLoadout& loadout, int itemIndex);
}