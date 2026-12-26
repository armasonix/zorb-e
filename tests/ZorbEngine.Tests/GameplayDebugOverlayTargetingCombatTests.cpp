#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "core/DebugOverlay.h"
#include "gtest/gtest.h"
#include <algorithm>
#include <sstream>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using Zorb::Core::DebugOverlayState;

namespace
{
    const Zorb::Core::DebugOverlaySection* FindSection(
        const DebugOverlayState& state,
        const std::string& title)
    {
        const auto& sections = state.GetSections();
        for (const auto& section : sections)
        {
            if (section.title == title)
                return &section;
        }
        return nullptr;
    }
}

TEST(GameplayDebugOverlayTargetingCombatTests, CombatSectionAppearsWithActiveWeaponSlot)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<ActiveWeaponSlot>(player, ActiveWeaponSlot{ WeaponSlot::Primary });

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto* combat = FindSection(state, "Combat");
    ASSERT_NE(combat, nullptr);
    ASSERT_FALSE(combat->lines.empty());

    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "Weapon: Primary"), combat->lines.end());
}

TEST(GameplayDebugOverlayTargetingCombatTests, CombatSectionShowsAimHeld)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    registry.AddComponent<CombatInputTelemetry>(player, CombatInputTelemetry{ true, false });

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto* combat = FindSection(state, "Combat");
    ASSERT_NE(combat, nullptr);
    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "AimHeld: 1"), combat->lines.end());
}

TEST(GameplayDebugOverlayTargetingCombatTests, CombatSectionShowsAmmoAndFireState)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 7 });
    FireControlState control{};
    control.mode = FireMode::Auto;
    control.timeUntilNextShotSec = 0.25f;
    registry.AddComponent<FireControlState>(player, control);

    FirearmStats firearm{};
    firearm.rateOfFire = 600.0f;
    registry.AddComponent<FirearmStats>(player, firearm);

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto* combat = FindSection(state, "Combat");
    ASSERT_NE(combat, nullptr);

    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "Ammo: NineMm_Ball 7"), combat->lines.end());
    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "FireMode: Auto"), combat->lines.end());
    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "ROF: 600.00"), combat->lines.end());
    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "Cooldown: 0.25"), combat->lines.end());
}

TEST(GameplayDebugOverlayTargetingCombatTests, CombatSectionShowsSelectedTargetIdOrNone)
{
    Registry registry;
    EntityId player = registry.CreateEntity();
    EntityId target = registry.CreateEntity();

    TargetingTelemetry targeting{};
    targeting.hasTarget = false;
    targeting.selectedTarget = Zorb::ECS::kInvalidEntityId;
    registry.AddComponent<TargetingTelemetry>(player, targeting);

    DebugOverlayState state;
    state.SetVisible(true);

    BuildGameplayDebugOverlay(
        state,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto* combat = FindSection(state, "Combat");
    ASSERT_NE(combat, nullptr);
    EXPECT_NE(std::find(combat->lines.begin(), combat->lines.end(),
        "Target: None"), combat->lines.end());

    targeting.hasTarget = true;
    targeting.selectedTarget = target;
    *registry.GetComponent<TargetingTelemetry>(player) = targeting;

    DebugOverlayState stateWithTarget;
    stateWithTarget.SetVisible(true);

    BuildGameplayDebugOverlay(
        stateWithTarget,
        registry,
        player,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr,
        nullptr);

    const auto* combatWithTarget = FindSection(stateWithTarget, "Combat");
    ASSERT_NE(combatWithTarget, nullptr);

    std::ostringstream oss;
    oss << "Target: " << target.index << ":" << target.generation;

    EXPECT_NE(std::find(combatWithTarget->lines.begin(), combatWithTarget->lines.end(),
        oss.str()), combatWithTarget->lines.end());
}