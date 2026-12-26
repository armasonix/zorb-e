#include "pch.h"
#include <gtest/gtest.h>
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/RaidLoadout.h"
#include "Gameplay/WeaponEquipSystem.h"
#include "Input/Input.h"

using namespace Zorb::Gameplay;
using namespace Zorb::Input;
using Zorb::ECS::Registry;

namespace
{
    class FakeInputSource : public IInputSource
    {
    public:
        InputState state{};

        InputState GetState() const override
        {
            return state;
        }
    };
}

TEST(WeaponEquipSystem_ActiveWeaponSlotComponentTests, SwitchingSlotChangesComponentState)
{
    Registry reg;

    const auto player = reg.CreateEntity();
    reg.AddComponent<PlayerTag>(player, PlayerTag{});
    reg.AddComponent<Inventory>(player, Inventory{});

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon, ItemKind::AK47));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::SecondaryWeapon, ItemKind::Colt1911));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword));

    FakeInputSource input;

    WeaponEquipSystem sys;
    sys.RegisterPlayer(player);
    sys.SetRaidLoadout(&loadout);
    sys.SetInputSource(&input);

    // initial update should ensure component exists and defaults to Melee
    sys.Update(reg, 0.0f);

    auto* slot0 = reg.GetComponent<ActiveWeaponSlot>(player);
    ASSERT_NE(slot0, nullptr);
    EXPECT_EQ(slot0->value, WeaponSlot::Melee);

    // press 1 primary
    input.state.selectPrimaryWeapon = true;
    sys.Update(reg, 0.0f);

    auto* slot1 = reg.GetComponent<ActiveWeaponSlot>(player);
    ASSERT_NE(slot1, nullptr);
    EXPECT_EQ(slot1->value, WeaponSlot::Primary);

    // release
    input.state.selectPrimaryWeapon = false;
    sys.Update(reg, 0.0f);

    // press 2 secondary
    input.state.selectSecondaryWeapon = true;
    sys.Update(reg, 0.0f);

    auto* slot2 = reg.GetComponent<ActiveWeaponSlot>(player);
    ASSERT_NE(slot2, nullptr);
    EXPECT_EQ(slot2->value, WeaponSlot::Secondary);
}

TEST(WeaponEquipSystem_WeaponStanceAimTests, AimHeldSetsStanceButDoesNotChangeSelectedSlot)
{
    Registry reg;

    const auto player = reg.CreateEntity();
    reg.AddComponent<PlayerTag>(player, PlayerTag{});
    reg.AddComponent<Inventory>(player, Inventory{});

    RaidLoadout loadout = MakeEmptyRaidLoadout();
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::PrimaryWeapon, ItemKind::AK47));
    ASSERT_TRUE(TryEquipItem(loadout, EquipmentSlotType::MeleeWeapon, ItemKind::Sword));

    FakeInputSource input;

    WeaponEquipSystem sys;
    sys.RegisterPlayer(player);
    sys.SetRaidLoadout(&loadout);
    sys.SetInputSource(&input);

    // switch to Primary first
    input.state.selectPrimaryWeapon = true;
    sys.Update(reg, 0.0f);

    input.state.selectPrimaryWeapon = false;
    sys.Update(reg, 0.0f);

    auto* slotBefore = reg.GetComponent<ActiveWeaponSlot>(player);
    ASSERT_NE(slotBefore, nullptr);
    ASSERT_EQ(slotBefore->value, WeaponSlot::Primary);

    // now aim ALT hold
    input.state.aimHeld = true;
    sys.Update(reg, 0.0f);

    auto* stance = reg.GetComponent<WeaponStance>(player);
    ASSERT_NE(stance, nullptr);
    EXPECT_TRUE(stance->aiming);

    auto* slotAfter = reg.GetComponent<ActiveWeaponSlot>(player);
    ASSERT_NE(slotAfter, nullptr);
    EXPECT_EQ(slotAfter->value, WeaponSlot::Primary); // must NOT change due to aim
}

TEST(WeaponEquipSystem_WeaponStanceAimTests, AimWorksWithoutLoadoutAndDoesNotAffectLegacyEquip)
{
    Registry reg;

    const auto player = reg.CreateEntity();
    reg.AddComponent<PlayerTag>(player, PlayerTag{});

    auto& inv = reg.AddComponent<Inventory>(player, Inventory{});
    inv.items.push_back(ItemKind::Sword);

    FakeInputSource input;
    input.state.aimHeld = true;

    WeaponEquipSystem sys;
    sys.RegisterPlayer(player);
    sys.SetInputSource(&input);
    // no loadout

    sys.Update(reg, 0.0f);

    // legacy equip still works
    auto* w = reg.GetComponent<EquippedWeapon>(player);
    ASSERT_NE(w, nullptr);
    EXPECT_EQ(w->kind, ItemKind::Sword);

    // stance component exists and is set
    auto* stance = reg.GetComponent<WeaponStance>(player);
    ASSERT_NE(stance, nullptr);
    EXPECT_TRUE(stance->aiming);
}