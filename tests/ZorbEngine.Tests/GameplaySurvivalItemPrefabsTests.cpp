#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/GroundItemPrefab.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(SurvivalItemPrefabsTests, CreateFoodRationGroundItemAddsCorrectComponents)
{
    Registry registry;

    const float x = 10.0f;
    const float y = 5.0f;

    EntityId e = CreateFoodRation(registry, x, y);

    auto* pos = registry.GetComponent<Position>(e);
    auto* item = registry.GetComponent<Item>(e);
    auto* gTag = registry.GetComponent<GroundItemTag>(e);

    ASSERT_NE(nullptr, pos);
    ASSERT_NE(nullptr, item);
    ASSERT_NE(nullptr, gTag);

    EXPECT_FLOAT_EQ(x, pos->x);
    EXPECT_FLOAT_EQ(y, pos->y);
    EXPECT_EQ(ItemKind::FoodRation, item->kind);
}

TEST(SurvivalItemPrefabsTests, CreateWaterBottleGroundItemAddsCorrectComponents)
{
    Registry registry;

    const float x = 3.0f;
    const float y = 7.0f;

    EntityId e = CreateWaterBottle(registry, x, y);

    auto* pos = registry.GetComponent<Position>(e);
    auto* item = registry.GetComponent<Item>(e);
    auto* gTag = registry.GetComponent<GroundItemTag>(e);

    ASSERT_NE(nullptr, pos);
    ASSERT_NE(nullptr, item);
    ASSERT_NE(nullptr, gTag);

    EXPECT_FLOAT_EQ(x, pos->x);
    EXPECT_FLOAT_EQ(y, pos->y);
    EXPECT_EQ(ItemKind::WaterBottle, item->kind);
}