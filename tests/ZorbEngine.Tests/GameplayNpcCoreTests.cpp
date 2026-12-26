#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/TargetingHelpers.h"
#include "World/FovGrid.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using Zorb::World::VisibilityState;

TEST(GameplayNpcCoreTests, NpcComponents_DefaultsAndFlags)
{
    NpcIdentity identity{};

    EXPECT_EQ(NpcDomain::Hub, identity.domain);
    EXPECT_EQ(ToNpcRoleFlagsValue(NpcRoleFlags::None), identity.roleFlags);
    EXPECT_TRUE(identity.displayName.empty());

    const NpcRoleFlags roles = NpcRoleFlags::Trader | NpcRoleFlags::QuestGiver;
    EXPECT_TRUE(HasNpcRole(roles, NpcRoleFlags::Trader));
    EXPECT_TRUE(HasNpcRole(roles, NpcRoleFlags::QuestGiver));
    EXPECT_FALSE(HasNpcRole(roles, NpcRoleFlags::QuestTurnIn));

    Interactable interactable{};
    EXPECT_GT(interactable.radiusTiles, 0.0f);
}

TEST(GameplayNpcCoreTests, HostileTargeting_IgnoresNonHostileNpc)
{
    Registry registry;

    EntityId enemy = registry.CreateEntity();
    registry.AddComponent<Position>(enemy, Position{ 0.0f, 0.0f });
    registry.AddComponent<Faction>(enemy, Faction{ FactionType::Enemy });

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 0.0f });
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    registry.AddComponent<Health>(player, Health{ 10, 10 });

    EntityId npc = registry.CreateEntity();
    registry.AddComponent<Position>(npc, Position{ 1.0f, 0.0f });
    registry.AddComponent<Faction>(npc, Faction{ FactionType::Player });
    registry.AddComponent<Health>(npc, Health{ 10, 10 });
    registry.AddComponent<NpcTag>(npc, NpcTag{});
    registry.AddComponent<NonHostileTag>(npc, NonHostileTag{});
    registry.AddComponent<NpcIdentity>(npc, NpcIdentity{});

    Zorb::World::FovGrid fov(20, 20);
    fov.SetState(1, 0, VisibilityState::Visible);
    fov.SetState(5, 0, VisibilityState::Visible);

    FirearmStats firearm{};
    firearm.maxRangeTiles = 10.0f;

    EntityId target{};
    const bool hasTarget = AcquireHostileTarget(
        registry,
        enemy,
        fov,
        *registry.GetComponent<Position>(enemy),
        firearm,
        *registry.GetComponent<Faction>(enemy),
        target);

    EXPECT_TRUE(hasTarget);
    EXPECT_EQ(player, target);
    EXPECT_NE(npc, target);
}