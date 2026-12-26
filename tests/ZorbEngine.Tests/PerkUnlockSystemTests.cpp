#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PerkTree.h"
#include "Gameplay/PerkUnlockSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(PerkUnlockSystemTests, UnlocksPerkWhenRequirementsMet)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });

    RpgProgression prog{};
    prog.level = 3;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    prog.attributePoints = 0;
    prog.perkPoints = 2;
    registry.AddComponent<RpgProgression>(player, prog);

    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    OwnedPerks owned{};
    registry.AddComponent<OwnedPerks>(player, owned);

    PerkUnlockSystem system;
    system.RegisterPlayer(player);
    system.QueueUnlock(PerkId::StrongBack);

    system.Update(registry, 0.016f);

    auto* pProg = registry.GetComponent<RpgProgression>(player);
    auto* pOwned = registry.GetComponent<OwnedPerks>(player);
    ASSERT_NE(nullptr, pProg);
    ASSERT_NE(nullptr, pOwned);

    // StrongBack has cost 1
    EXPECT_TRUE(pOwned->HasPerk(PerkId::StrongBack));
    EXPECT_EQ(1, pProg->perkPoints);
}

TEST(PerkUnlockSystemTests, DoesNotUnlockWithoutPerkPoints)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    RpgProgression prog{};
    prog.level = 3;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    prog.perkPoints = 0;
    registry.AddComponent<RpgProgression>(player, prog);

    OwnedPerks owned{};
    registry.AddComponent<OwnedPerks>(player, owned);

    PerkUnlockSystem system;
    system.RegisterPlayer(player);
    system.QueueUnlock(PerkId::StrongBack);

    system.Update(registry, 0.016f);

    auto* pProg = registry.GetComponent<RpgProgression>(player);
    auto* pOwned = registry.GetComponent<OwnedPerks>(player);
    ASSERT_NE(nullptr, pProg);
    ASSERT_NE(nullptr, pOwned);

    EXPECT_FALSE(pOwned->HasPerk(PerkId::StrongBack));
    EXPECT_EQ(0, pProg->perkPoints); // points not consumed on failure
}

TEST(PerkUnlockSystemTests, DoesNotUnlockIfLevelTooLowOrMissingPrereqs)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    OwnedPerks owned{};
    registry.AddComponent<OwnedPerks>(player, owned);

    RpgProgression prog{};
    prog.level = 2; // too low for DeadlyPrecision requires 3
    prog.perkPoints = 5;
    prog.xpToNext = RpgProgression::ComputeXpToNext(2);
    registry.AddComponent<RpgProgression>(player, prog);

    PerkUnlockSystem system;
    system.RegisterPlayer(player);
    system.QueueUnlock(PerkId::DeadlyPrecision);

    system.Update(registry, 0.016f);

    auto* pProg = registry.GetComponent<RpgProgression>(player);
    auto* pOwned = registry.GetComponent<OwnedPerks>(player);
    ASSERT_NE(nullptr, pProg);
    ASSERT_NE(nullptr, pOwned);

    EXPECT_FALSE(pOwned->HasPerk(PerkId::DeadlyPrecision));
    EXPECT_EQ(5, pProg->perkPoints); // no cost

    // now level is enough, but still no QuickReflexes
    pProg->level = 3;
    system.QueueUnlock(PerkId::DeadlyPrecision);
    system.Update(registry, 0.016f);

    EXPECT_FALSE(pOwned->HasPerk(PerkId::DeadlyPrecision));
    EXPECT_EQ(5, pProg->perkPoints); // still no cost
}

TEST(PerkUnlockSystemTests, UnlocksDeadlyPrecisionAfterQuickReflexes)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    RpgProgression prog{};
    prog.level = 3;
    prog.perkPoints = 2;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    registry.AddComponent<RpgProgression>(player, prog);

    OwnedPerks owned{};
    registry.AddComponent<OwnedPerks>(player, owned);

    PerkUnlockSystem system;
    system.RegisterPlayer(player);
    system.QueueUnlock(PerkId::QuickReflexes);
    system.QueueUnlock(PerkId::DeadlyPrecision);

    system.Update(registry, 0.016f);

    auto* pProg = registry.GetComponent<RpgProgression>(player);
    auto* pOwned = registry.GetComponent<OwnedPerks>(player);
    ASSERT_NE(nullptr, pProg);
    ASSERT_NE(nullptr, pOwned);

    EXPECT_TRUE(pOwned->HasPerk(PerkId::QuickReflexes));
    EXPECT_TRUE(pOwned->HasPerk(PerkId::DeadlyPrecision));
    EXPECT_EQ(0, pProg->perkPoints); // 1 + 1
}

TEST(PerkUnlockSystemTests, DoesNotConsumePointsWhenPerkAlreadyOwned)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<RpgAttributes>(player, RpgAttributes{});

    RpgProgression prog{};
    prog.level = 3;
    prog.perkPoints = 5;
    prog.xpToNext = RpgProgression::ComputeXpToNext(3);
    registry.AddComponent<RpgProgression>(player, prog);

    OwnedPerks owned{};
    owned.AddPerk(PerkId::StrongBack);
    registry.AddComponent<OwnedPerks>(player, owned);

    PerkUnlockSystem system;
    system.RegisterPlayer(player);
    system.QueueUnlock(PerkId::StrongBack);

    system.Update(registry, 0.016f);

    auto* pProg = registry.GetComponent<RpgProgression>(player);
    auto* pOwned = registry.GetComponent<OwnedPerks>(player);
    ASSERT_NE(nullptr, pProg);
    ASSERT_NE(nullptr, pOwned);

    EXPECT_TRUE(pOwned->HasPerk(PerkId::StrongBack));
    EXPECT_EQ(5, pProg->perkPoints); // no extra cost
}