#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/ConsumableSystem.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

#include <algorithm>

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;

namespace
{
    // simple test input source always returns given InputState
    class TestInputSourceForSurvival : public IInputSource
    {
    public:
        InputState state{};

        InputState GetState() const override
        {
            return state;
        }
    };

    bool HasItem(const Inventory& inv, ItemKind kind)
    {
        return std::find(inv.items.begin(), inv.items.end(), kind) != inv.items.end();
    }

    bool HasStatusEffect(const StatusEffects& se, StatusEffectKind kind)
    {
        for (const auto& e : se.active)
        {
            if (e.kind == kind)
                return true;
        }
        return false;
    }
} // namespace

TEST(SurvivalConsumableIntegrationTests, FoodRationReducesHungerAndConsumesItem)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    auto& stats = registry.AddComponent<SurvivalStats>(player, SurvivalStats{});
    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    registry.AddComponent<PlayerTag>(player, PlayerTag{});  // important

    // a bit hungry
    stats.hunger = 80.0f;
    inv.items.push_back(ItemKind::FoodRation);

    TestInputSourceForSurvival input;
    input.state.useConsumable = true; // simulate pressing the use button F

    ConsumableSystem system;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);
    system.SetSurvivalRestore(40.0f, 0.0f); // food restores hunger

    system.Update(registry, 0.016f);

    EXPECT_LT(stats.hunger, 80.0f); // hunger should decrease
    EXPECT_GE(stats.hunger, 0.0f);  // but not go below 0
    EXPECT_TRUE(inv.items.empty()); // the item must be consumed
}

TEST(SurvivalConsumableIntegrationTests, WaterBottleReducesThirstAndConsumesItem)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    auto& stats = registry.AddComponent<SurvivalStats>(player, SurvivalStats{});
    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // a little thirsty
    stats.thirst = 70.0f;
    inv.items.push_back(ItemKind::WaterBottle);

    TestInputSourceForSurvival input;
    input.state.useConsumable = true;

    ConsumableSystem system;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);
    system.SetSurvivalRestore(0.0f, 40.0f); // water restores thirst

    system.Update(registry, 0.016f);

    EXPECT_LT(stats.thirst, 70.0f);
    EXPECT_GE(stats.thirst, 0.0f);
    EXPECT_TRUE(inv.items.empty());
}

TEST(SurvivalConsumableIntegrationTests, AntidoteRemovesPoisonBeforeFoodOrWater)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    auto& stats = registry.AddComponent<SurvivalStats>(player, SurvivalStats{});
    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    auto& se = registry.AddComponent<StatusEffects>(player, StatusEffects{});
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    // some hunger just to verify it doesn't change when curing poison
    stats.hunger = 80.0f;

    // inventory has both food and antidote
    inv.items.push_back(ItemKind::FoodRation);
    inv.items.push_back(ItemKind::Antidote);

    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 10.0f;
    poison.intensity = 1.0f;
    se.active.push_back(poison);

    TestInputSourceForSurvival input;
    input.state.useConsumable = true;

    ConsumableSystem system;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);
    system.SetSurvivalRestore(40.0f, 40.0f);

    system.Update(registry, 0.016f);

    // poison should be gone
    EXPECT_FALSE(HasStatusEffect(se, StatusEffectKind::Poison));

    // antidote must be consumed, food should remain
    ASSERT_EQ(1u, inv.items.size());
    EXPECT_EQ(ItemKind::FoodRation, inv.items[0]);

    // hunger must not change (we did not eat yet)
    EXPECT_FLOAT_EQ(80.0f, stats.hunger);
}

TEST(SurvivalConsumableIntegrationTests, BandageRemovesBleedingWhenNoPoison)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    auto& stats = registry.AddComponent<SurvivalStats>(player, SurvivalStats{});
    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    auto& se = registry.AddComponent<StatusEffects>(player, StatusEffects{});
    registry.AddComponent<PlayerTag>(player, PlayerTag{});

    stats.hunger = 50.0f;

    inv.items.push_back(ItemKind::Bandage);

    StatusEffect bleeding{};
    bleeding.kind = StatusEffectKind::Bleeding;
    bleeding.timeLeftSeconds = 10.0f;
    bleeding.intensity = 1.0f;
    se.active.push_back(bleeding);

    TestInputSourceForSurvival input;
    input.state.useConsumable = true;

    ConsumableSystem system;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);
    system.SetSurvivalRestore(40.0f, 40.0f);

    system.Update(registry, 0.016f);

    // bleeding must be removed
    EXPECT_FALSE(HasStatusEffect(se, StatusEffectKind::Bleeding));

    // bandage consumed
    EXPECT_TRUE(inv.items.empty());
}

TEST(SurvivalConsumableIntegrationTests, AntidoteHasHigherPriorityThanBandageWhenBothEffectsPresent)
{
    Registry registry;
    EntityId player = registry.CreateEntity();

    auto& inv = registry.AddComponent<Inventory>(player, Inventory{});
    auto& se = registry.AddComponent<StatusEffects>(player, StatusEffects{});
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<SurvivalStats>(player, SurvivalStats{}); // not used here, but safe

    // both items present
    inv.items.push_back(ItemKind::Bandage);
    inv.items.push_back(ItemKind::Antidote);

    // both effects present
    StatusEffect poison{};
    poison.kind = StatusEffectKind::Poison;
    poison.timeLeftSeconds = 10.0f;
    poison.intensity = 1.0f;
    se.active.push_back(poison);

    StatusEffect bleeding{};
    bleeding.kind = StatusEffectKind::Bleeding;
    bleeding.timeLeftSeconds = 10.0f;
    bleeding.intensity = 1.0f;
    se.active.push_back(bleeding);

    TestInputSourceForSurvival input;
    ConsumableSystem system;
    system.SetInputSource(&input);
    system.RegisterPlayer(player);
    system.SetSurvivalRestore(40.0f, 40.0f);

    // first use (press)
    input.state.useConsumable = true;
    system.Update(registry, 0.016f);

    // after first use: poison cured, bleeding still present, antidote consumed
    EXPECT_FALSE(HasStatusEffect(se, StatusEffectKind::Poison));
    EXPECT_TRUE(HasStatusEffect(se, StatusEffectKind::Bleeding));
    ASSERT_EQ(1u, inv.items.size());
    EXPECT_EQ(ItemKind::Bandage, inv.items[0]);

    // release button
    input.state.useConsumable = false;
    system.Update(registry, 0.016f);

    // second use (press again)
    input.state.useConsumable = true;
    system.Update(registry, 0.016f);

    // now bleeding should be gone and no bandage left
    EXPECT_FALSE(HasStatusEffect(se, StatusEffectKind::Bleeding));
    EXPECT_TRUE(inv.items.empty());
}