#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/PickupSystem.h"
#include "Gameplay/RaidLoadout.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(CompactPickupTests, WaterFitsPocketsAndFirearmEquipsEmptySecondary)
{
    Registry registry;
    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::Backpack, ItemKind::Backpack_5x5));

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 1.0f, 1.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Inventory>(player, Inventory{});

    EntityId water = registry.CreateEntity();
    registry.AddComponent<Position>(water, Position{ 1.0f, 1.0f });
    registry.AddComponent<Item>(water, Item{ ItemKind::WaterBottle });
    registry.AddComponent<GroundItemTag>(water, GroundItemTag{});

    PickupSystem pickup;
    pickup.RegisterPlayer(player);
    pickup.RegisterItem(water);
    pickup.SetRaidLoadout(&loadout);
    pickup.Update(registry, 0.016f);

    ASSERT_EQ(1u, loadout.backpack.items.size());
    EXPECT_EQ(ItemKind::WaterBottle, loadout.backpack.items[0].kind);
    EXPECT_EQ(1, loadout.backpack.items[0].shape.width);
    EXPECT_EQ(2, loadout.backpack.items[0].shape.height);

    EntityId pistol = registry.CreateEntity();
    registry.AddComponent<Position>(pistol, Position{ 1.0f, 1.0f });
    registry.AddComponent<Item>(pistol, Item{ ItemKind::Colt1911 });
    registry.AddComponent<GroundItemTag>(pistol, GroundItemTag{});
    pickup.RegisterItem(pistol);
    pickup.Update(registry, 0.016f);

    ItemKind secondary{};
    ASSERT_TRUE(GetEquippedItemKind(loadout, EquipmentSlotType::SecondaryWeapon, secondary));
    EXPECT_EQ(ItemKind::Colt1911, secondary);
}

TEST(CompactPickupTests, BackpackEquipsEmptySlot)
{
    Registry registry;
    RaidLoadout loadout = MakeEmptyRaidLoadout();

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 2.0f, 2.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Inventory>(player, Inventory{});

    EntityId pack = registry.CreateEntity();
    registry.AddComponent<Position>(pack, Position{ 2.0f, 2.0f });
    registry.AddComponent<Item>(pack, Item{ ItemKind::Backpack_5x5 });
    registry.AddComponent<GroundItemTag>(pack, GroundItemTag{});

    PickupSystem pickup;
    pickup.RegisterPlayer(player);
    pickup.RegisterItem(pack);
    pickup.SetRaidLoadout(&loadout);
    pickup.Update(registry, 0.016f);

    ItemKind equipped{};
    ASSERT_TRUE(GetEquippedItemKind(loadout, EquipmentSlotType::Backpack, equipped));
    EXPECT_EQ(ItemKind::Backpack_5x5, equipped);
    EXPECT_TRUE(loadout.backpack.grid.IsValid());
}