#include "pch.h"
#include <gtest/gtest.h>
#include "ECS/Registry.h"
#include "Gameplay/WeaponEquipSystem.h"
#include "Gameplay/RaidLoadout.h"

using namespace Zorb::Gameplay;
using Zorb::ECS::Registry;

TEST(WeaponEquipSystem_WeaponMode_FirearmsTests, EquipsWeapon_FromActiveLoadoutSlot)
{
    Registry reg;

    const auto player = reg.CreateEntity();
    reg.AddComponent<PlayerTag>(player, PlayerTag{});
    reg.AddComponent<Inventory>(player, Inventory{}); // legacy still present, but should be ignored when loadout is set

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon, ItemKind::AK47));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::SecondaryWeapon, ItemKind::Colt1911));

    WeaponEquipSystem sys;
    sys.RegisterPlayer(player);
    sys.SetRaidLoadout(&loadout);

    loadout.activeWeaponSlot = EquipmentSlotType::PrimaryWeapon;
    sys.Update(reg, 0.0f);

    auto* w1 = reg.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(w1, nullptr);
    EXPECT_EQ(w1->kind, ItemKind::AK47);

    loadout.activeWeaponSlot = EquipmentSlotType::SecondaryWeapon;
    sys.Update(reg, 0.0f);

    auto* w2 = reg.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(w2, nullptr);
    EXPECT_EQ(w2->kind, ItemKind::Colt1911);
}