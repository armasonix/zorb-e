#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/PickupSystem.h"
#include "Gameplay/RaidLoadout.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(PickupSystemTests, PlayerPicksUpItemOnSameTile)
{
    Registry registry;

    // player with Inventory
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // ground item on same tile
    EntityId item = registry.CreateEntity();
    registry.AddComponent<Position>(item, Position{ 5.0f, 5.0f });
    registry.AddComponent<Item>(item, Item{ ItemKind::HealthPotion });
    registry.AddComponent<GroundItemTag>(item, GroundItemTag{});

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(item);

    EXPECT_TRUE(registry.GetEntityManager().IsAlive(item));
    EXPECT_TRUE(inventory.items.empty());

    scheduler.UpdateAll(registry, 0.016f);

    // item should be picked up and removed from world
    EXPECT_FALSE(registry.GetEntityManager().IsAlive(item));
    ASSERT_EQ(1u, inventory.items.size());
    EXPECT_EQ(ItemKind::HealthPotion, inventory.items[0]);
}

TEST(PickupSystemTests, DoesNotPickupItemIfNotOnSameTile)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    EntityId item = registry.CreateEntity();
    registry.AddComponent<Position>(item, Position{ 5.0f, 5.0f });
    registry.AddComponent<Item>(item, Item{ ItemKind::HealthPotion });
    registry.AddComponent<GroundItemTag>(item, GroundItemTag{});

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(item);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_TRUE(registry.GetEntityManager().IsAlive(item));
    EXPECT_TRUE(inventory.items.empty());
}

TEST(PickupSystemTests, IgnoresItemsWithoutRequiredComponents)
{
    Registry registry;

    // player with Inventory
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // item without Item
    EntityId noItemComp = registry.CreateEntity();
    registry.AddComponent<Position>(noItemComp, Position{ 1.0f, 1.0f });
    registry.AddComponent<GroundItemTag>(noItemComp, GroundItemTag{});

    // item without GroundItemTag
    EntityId noGroundTag = registry.CreateEntity();
    registry.AddComponent<Position>(noGroundTag, Position{ 1.0f, 1.0f });
    registry.AddComponent<Item>(noGroundTag, Item{ ItemKind::HealthPotion });

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(noItemComp);
    system.RegisterItem(noGroundTag);

    scheduler.UpdateAll(registry, 0.016f);

    // nothing picked up, all items still alive
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(noItemComp));
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(noGroundTag));
    EXPECT_TRUE(inventory.items.empty());
}

TEST(PickupSystemTests, UsesRaidContainersWhenLoadoutIsSet)
{
    Registry registry;

    // player with Inventory
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 5.0f, 5.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // three ground items on the same tile
    EntityId item1 = registry.CreateEntity();
    registry.AddComponent<Position>(item1, Position{ 5.0f, 5.0f });
    registry.AddComponent<Item>(item1, Item{ ItemKind::FoodRation });
    registry.AddComponent<GroundItemTag>(item1, GroundItemTag{});

    EntityId item2 = registry.CreateEntity();
    registry.AddComponent<Position>(item2, Position{ 5.0f, 5.0f });
    registry.AddComponent<Item>(item2, Item{ ItemKind::HealthPotion });
    registry.AddComponent<GroundItemTag>(item2, GroundItemTag{});

    EntityId item3 = registry.CreateEntity();
    registry.AddComponent<Position>(item3, Position{ 5.0f, 5.0f });
    registry.AddComponent<Item>(item3, Item{ ItemKind::FoodRation });
    registry.AddComponent<GroundItemTag>(item3, GroundItemTag{});

    // raid loadout with only pockets 2x 1x1 cells
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(loadout.pockets.grid.IsValid());
    EXPECT_EQ(2, loadout.pockets.grid.width);
    EXPECT_EQ(1, loadout.pockets.grid.height);

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(item1);
    system.RegisterItem(item2);
    system.RegisterItem(item3);
    system.SetRaidLoadout(&loadout);

    scheduler.UpdateAll(registry, 0.016f);

    // pockets: capacity 2 x 1x1 -> only two subjects must be taken
    EXPECT_EQ(2u, loadout.pockets.items.size());
    // there are also only two items in the inventory
    EXPECT_EQ(2u, inventory.items.size());

    // two items disappeared from the map, the third remains
    int aliveCount = 0;
    if (registry.GetEntityManager().IsAlive(item1)) ++aliveCount;
    if (registry.GetEntityManager().IsAlive(item2)) ++aliveCount;
    if (registry.GetEntityManager().IsAlive(item3)) ++aliveCount;
    EXPECT_EQ(1, aliveCount);
}

TEST(PickupSystemTests, DoesNotPickupWhenContainersAreFull)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // ground item on same tile
    EntityId item = registry.CreateEntity();
    registry.AddComponent<Position>(item, Position{ 1.0f, 1.0f });
    registry.AddComponent<Item>(item, Item{ ItemKind::FoodRation });
    registry.AddComponent<GroundItemTag>(item, GroundItemTag{});

    // raid loadout with pockets already filled
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(loadout.pockets.grid.IsValid());

    JigsawItemInstance inst{};
    inst.kind = ItemKind::FoodRation;
    inst.shape = MakeRectShape(1, 1);

    // occupy both slots in our pockets
    loadout.pockets.items.push_back(inst);
    ASSERT_TRUE(Place(loadout.pockets.grid, loadout.pockets.items,
        0, 0, 0));

    loadout.pockets.items.push_back(inst);
    ASSERT_TRUE(Place(loadout.pockets.grid, loadout.pockets.items,
        1, 1, 0));

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(item);
    system.SetRaidLoadout(&loadout);

    scheduler.UpdateAll(registry, 0.016f);

    // inventory is empty, the container has not changed, the item remains on the ground
    EXPECT_TRUE(inventory.items.empty());
    EXPECT_EQ(2u, loadout.pockets.items.size());
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(item));
}

TEST(PickupSystemTests, EquipsMeleeWeaponIntoLoadoutSlotWhenEmpty)
{
    Registry registry;

    // player with Inventory
    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 2.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // ground Sword on same tile
    EntityId swordEntity = registry.CreateEntity();
    registry.AddComponent<Position>(swordEntity, Position{ 2.0f, 2.0f });
    registry.AddComponent<Item>(swordEntity, Item{ ItemKind::Sword });
    registry.AddComponent<GroundItemTag>(swordEntity, GroundItemTag{});

    // raid loadout with empty melee slot, no backpack/rig equipped
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    const EquipmentSlot* meleeBefore =
        FindSlot(loadout, EquipmentSlotType::MeleeWeapon);
    ASSERT_NE(nullptr, meleeBefore);
    EXPECT_FALSE(meleeBefore->occupied);

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<PickupSystem>();
    system.RegisterPlayer(player);
    system.RegisterItem(swordEntity);
    system.SetRaidLoadout(&loadout);

    scheduler.UpdateAll(registry, 0.016f);

    // dword should be equipped into MeleeWeapon slot
    const EquipmentSlot* meleeAfter =
        FindSlot(loadout, EquipmentSlotType::MeleeWeapon);
    ASSERT_NE(nullptr, meleeAfter);
    EXPECT_TRUE(meleeAfter->occupied);
    EXPECT_EQ(ItemKind::Sword, meleeAfter->itemKind);

    // dword is also present in Inventory for older weapon systems
    ASSERT_EQ(1u, inventory.items.size());
    EXPECT_EQ(ItemKind::Sword, inventory.items[0]);

    // ground entity removed
    EXPECT_FALSE(registry.GetEntityManager().IsAlive(swordEntity));

    // no items stored into pockets/backpack/rig as part of this pickup
    EXPECT_TRUE(loadout.pockets.items.empty());
    EXPECT_TRUE(loadout.chestRig.items.empty());
    EXPECT_TRUE(loadout.backpack.items.empty());
}