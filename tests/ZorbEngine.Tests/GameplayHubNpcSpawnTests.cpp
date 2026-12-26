#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/NpcPrefabs.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(GameplayHubNpcSpawnTests, CreateHubTraderNpcAddsExpectedComponentsAndStableIdentity)
{
    Registry registry;

    const NpcId npcId = 42;
    const auto roles = NpcRoleFlags::Trader | NpcRoleFlags::QuestGiver;

    EntityId npc = CreateHubTraderNpc(registry, npcId, "Mira", 10.0f, 12.0f, roles);

    EXPECT_TRUE(registry.HasComponent<NpcTag>(npc));
    EXPECT_TRUE(registry.HasComponent<NonHostileTag>(npc));
    EXPECT_TRUE(registry.HasComponent<NpcIdentity>(npc));
    EXPECT_TRUE(registry.HasComponent<Interactable>(npc));
    EXPECT_TRUE(registry.HasComponent<Position>(npc));

    const auto* id = registry.GetComponent<NpcIdentity>(npc);
    ASSERT_NE(nullptr, id);

    EXPECT_EQ(npcId, id->id);
    EXPECT_STREQ("Mira", GetNpcDisplayName(*id));
    EXPECT_EQ(NpcDomain::Hub, id->domain);
    EXPECT_EQ(ToNpcRoleFlagsValue(roles), id->roleFlags);

    EXPECT_TRUE(HasNpcRole(id->roleFlags, NpcRoleFlags::Trader));
    EXPECT_TRUE(HasNpcRole(id->roleFlags, NpcRoleFlags::QuestGiver));
    EXPECT_FALSE(HasNpcRole(id->roleFlags, NpcRoleFlags::QuestTurnIn));
}

TEST(GameplayHubNpcSpawnTests, TwoDifferentNpcsKeepDifferentNpcIds)
{
    Registry registry;

    EntityId a = CreateHubTraderNpc(registry, 1, "A", 0.0f, 0.0f, NpcRoleFlags::Trader);
    EntityId b = CreateHubTraderNpc(registry, 2, "B", 1.0f, 1.0f, NpcRoleFlags::QuestTurnIn);

    const auto* ida = registry.GetComponent<NpcIdentity>(a);
    const auto* idb = registry.GetComponent<NpcIdentity>(b);

    ASSERT_NE(nullptr, ida);
    ASSERT_NE(nullptr, idb);

    EXPECT_EQ(1, ida->id);
    EXPECT_EQ(2, idb->id);
    EXPECT_NE(ida->id, idb->id);
}