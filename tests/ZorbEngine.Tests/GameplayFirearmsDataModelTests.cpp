#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/WeaponEquipSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(FirearmsDataModelTests, AmmoDamageComesFromAmmoDefinition)
{
    // stronger ammo kind => higher damage
    EXPECT_GT(GetAmmoDamage(AmmoKind::NineMm_AP), GetAmmoDamage(AmmoKind::NineMm_Ball));
    EXPECT_GT(GetAmmoDamage(AmmoKind::FiveFiveSix_AP), GetAmmoDamage(AmmoKind::FiveFiveSix_Ball));

    EXPECT_EQ(3, GetAmmoDamage(AmmoKind::NineMm_Ball));
    EXPECT_EQ(5, GetAmmoDamage(AmmoKind::NineMm_AP));
    EXPECT_EQ(6, GetAmmoDamage(AmmoKind::FiveFiveSix_Ball));
    EXPECT_EQ(8, GetAmmoDamage(AmmoKind::FiveFiveSix_AP));
}

TEST(FirearmsDataModelTests, TryConsumeAmmoBlockedWhenEmpty)
{
    AmmoContainer mag;
    mag.ammoKind = AmmoKind::FiveFiveSix_Ball;
    mag.count = 0;

    EXPECT_FALSE(CanShoot(mag));
    EXPECT_FALSE(TryConsumeAmmo(mag));
    EXPECT_EQ(0, mag.count);
}

TEST(FirearmsDataModelTests, TryConsumeAmmoConsumesAndStopsAtZero)
{
    AmmoContainer mag;
    mag.ammoKind = AmmoKind::FiveFiveSix_Ball;

    // as requested start with a full 30-round magazine for tests
    mag.count = 30;

    EXPECT_TRUE(CanShoot(mag));

    EXPECT_TRUE(TryConsumeAmmo(mag)); // 30 -> 29
    EXPECT_EQ(29, mag.count);

    // consume remaining 29
    for (int i = 0; i < 29; ++i)
        EXPECT_TRUE(TryConsumeAmmo(mag));

    EXPECT_EQ(0, mag.count);
    EXPECT_FALSE(CanShoot(mag));
    EXPECT_FALSE(TryConsumeAmmo(mag)); // blocked at 0
    EXPECT_EQ(0, mag.count);
}

TEST(WeaponEquipSystemTests, FirearmsDoNotEncodeDamageInEquippedWeapon)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    inv.items.push_back(ItemKind::AK47);

    WeaponEquipSystem equip;
    equip.RegisterPlayer(player);

    // no loadout wired => legacy inventory-based equip path
    equip.Update(registry, 0.016f);

    auto* w = registry.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(nullptr, w);
    EXPECT_EQ(ItemKind::AK47, w->kind);

    // key check firearm item should not define damage
    EXPECT_EQ(0, w->bonusDamage);
    EXPECT_FLOAT_EQ(1.0f, w->damageMultiplier);

    // and ammo damage is non-zero damage source is ammo definition
    EXPECT_GT(GetAmmoDamage(AmmoKind::FiveFiveSix_Ball), 0);
}

TEST(WeaponEquipSystemTests, MeleeWeaponsStillEncodeDamageInEquippedWeapon)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    inv.items.push_back(ItemKind::Sword);

    WeaponEquipSystem equip;
    equip.RegisterPlayer(player);
    equip.Update(registry, 0.016f);

    auto* w = registry.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(nullptr, w);
    EXPECT_EQ(ItemKind::Sword, w->kind);
    EXPECT_EQ(2, w->bonusDamage);
    EXPECT_FLOAT_EQ(1.0f, w->damageMultiplier);
}