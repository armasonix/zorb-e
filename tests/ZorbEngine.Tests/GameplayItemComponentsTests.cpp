#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/GroundItemPrefab.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

TEST(ItemComponentTests, DefaultConstructedHasNoneKind)
{
    Item item;
    EXPECT_EQ(ItemKind::None, item.kind);
}

TEST(ItemComponentTests, CanSetItemKind)
{
    Item item;
    item.kind = ItemKind::HealthPotion;

    EXPECT_EQ(ItemKind::HealthPotion, item.kind);
}

TEST(GroundItemPrefabTests, CreatesGroundItemWithPositionItemAndTag)
{
    Registry registry;

    const float x = 3.0f;
    const float y = 4.0f;
    const ItemKind kind = ItemKind::HealthPotion;

    EntityId e = CreateGroundItem(registry, x, y, kind);

    // entity is alive
    EXPECT_TRUE(registry.GetEntityManager().IsAlive(e));

    // Position
    auto* pos = registry.GetComponent<Position>(e);
    ASSERT_NE(nullptr, pos);
    EXPECT_FLOAT_EQ(x, pos->x);
    EXPECT_FLOAT_EQ(y, pos->y);

    // Item with correct kind
    auto* item = registry.GetComponent<Item>(e);
    ASSERT_NE(nullptr, item);
    EXPECT_EQ(kind, item->kind);

    // GroundItemTag present
    auto* groundTag = registry.GetComponent<GroundItemTag>(e);
    ASSERT_NE(nullptr, groundTag);

    // sanity: no Health/Velocity by default
    EXPECT_FALSE(registry.HasComponent<Health>(e));
    EXPECT_FALSE(registry.HasComponent<Velocity>(e));
}