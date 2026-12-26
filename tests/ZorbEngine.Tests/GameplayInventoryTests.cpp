#include "pch.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(InventoryTests, DefaultInventoryIsEmpty)
{
    Inventory inv;
    EXPECT_TRUE(inv.items.empty());
}

TEST(InventoryTests, CanStoreMultipleItemKinds)
{
    Inventory inv;

    inv.items.push_back(ItemKind::HealthPotion);
    inv.items.push_back(ItemKind::HealthPotion);

    ASSERT_EQ(2u, inv.items.size());
    EXPECT_EQ(ItemKind::HealthPotion, inv.items[0]);
    EXPECT_EQ(ItemKind::HealthPotion, inv.items[1]);
}