#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/SurvivalMedItemPrefabs.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(SurvivalMedItemPrefabsTests, BandagePrefabCreatesCorrectComponents)
{
    Registry registry;

    const int x = 3;
    const int y = 5;

    EntityId e = CreateBandageItem(registry, x, y);

    auto* pos = registry.GetComponent<Position>(e);
    ASSERT_NE(nullptr, pos);

    // be robust to Position.x/y being int or float
    EXPECT_EQ(static_cast<decltype(pos->x)>(x), pos->x);
    EXPECT_EQ(static_cast<decltype(pos->y)>(y), pos->y);

    auto* ground = registry.GetComponent<GroundItemTag>(e);
    ASSERT_NE(nullptr, ground);

    auto* item = registry.GetComponent<Item>(e);
    ASSERT_NE(nullptr, item);
    EXPECT_EQ(ItemKind::Bandage, item->kind);
}

TEST(SurvivalMedItemPrefabsTests, AntidotePrefabCreatesCorrectComponents)
{
    Registry registry;

    const int x = 7;
    const int y = 2;

    EntityId e = CreateAntidoteItem(registry, x, y);

    auto* pos = registry.GetComponent<Position>(e);
    ASSERT_NE(nullptr, pos);

    EXPECT_EQ(static_cast<decltype(pos->x)>(x), pos->x);
    EXPECT_EQ(static_cast<decltype(pos->y)>(y), pos->y);

    auto* ground = registry.GetComponent<GroundItemTag>(e);
    ASSERT_NE(nullptr, ground);

    auto* item = registry.GetComponent<Item>(e);
    ASSERT_NE(nullptr, item);
    EXPECT_EQ(ItemKind::Antidote, item->kind);
}