#include "pch.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/Components.h"
#include "Gameplay/ConsumableSystem.h"
#include "Input/Input.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::Input;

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

TEST(ConsumableSystemTests, UsesHealingPotionOnConfirmPress)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<Position>(player, Position{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& health = registry.AddComponent<Health>(player, Health{ 5, 10 });
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    inventory.items.push_back(ItemKind::HealthPotion);

    FakeInputSource input;
    input.state.confirm = true; // new press on the first iteration

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<ConsumableSystem>(3 /* healAmount */);

    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(8, health.current);                // 5 + 3
    ASSERT_TRUE(inventory.items.empty());        // potion is spent
}

TEST(ConsumableSystemTests, DoesNotOverhealBeyondMax)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& health = registry.AddComponent<Health>(player, Health{ 9, 10 });
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    inventory.items.push_back(ItemKind::HealthPotion);

    FakeInputSource input;
    input.state.confirm = true;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<ConsumableSystem>(5 /* healAmount */);

    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(10, health.current);               // not higher than max
    ASSERT_TRUE(inventory.items.empty());        // potion is still spent
}

TEST(ConsumableSystemTests, ConsumesOnlyOnePotionPerKeyPress)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& health = registry.AddComponent<Health>(player, Health{ 4, 10 });
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    inventory.items.push_back(ItemKind::HealthPotion);
    inventory.items.push_back(ItemKind::HealthPotion);

    FakeInputSource input;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<ConsumableSystem>(3 /* healAmount */);

    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    // first frame: button pressed for the first time -> one use
    input.state.confirm = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current);                // 4 + 3
    ASSERT_EQ(1u, inventory.items.size());

    // second and third frames the button is still pressed, but there is no new press
    scheduler.UpdateAll(registry, 0.016f);
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current);
    ASSERT_EQ(1u, inventory.items.size());

    // release button
    input.state.confirm = false;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(7, health.current);
    ASSERT_EQ(1u, inventory.items.size());

    // pressed again -> another use
    input.state.confirm = true;
    scheduler.UpdateAll(registry, 0.016f);
    EXPECT_EQ(10, health.current); // 7 + 3, but max 10
    ASSERT_TRUE(inventory.items.empty());
}

TEST(ConsumableSystemTests, DoesNothingWithoutPotionOrWhenHealthFull)
{
    Registry registry;

    EntityId player = registry.CreateEntity();
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    auto& health = registry.AddComponent<Health>(player, Health{ 10, 10 });
    auto& inventory = registry.AddComponent<Inventory>(player, Inventory{});

    // no potions

    FakeInputSource input;
    input.state.confirm = true;

    SystemScheduler scheduler;
    auto& system = scheduler.AddSystem<ConsumableSystem>(5 /* healAmount */);

    system.SetInputSource(&input);
    system.RegisterPlayer(player);

    scheduler.UpdateAll(registry, 0.016f);

    EXPECT_EQ(10, health.current); // no changes
    EXPECT_TRUE(inventory.items.empty());
}