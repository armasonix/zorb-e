#include "pch.h"
#include <gtest/gtest.h>
#include "Gameplay/JigsawInventory.h"

using namespace Zorb::Gameplay;

TEST(JigsawInventory_FirearmsShapesTests, Shapes_AreMapped)
{
    const auto ak = GetShapeForItemKind(ItemKind::AK47);
    EXPECT_TRUE(ak.IsValid());
    EXPECT_EQ(ak.width, 2);
    EXPECT_EQ(ak.height, 5);

    const auto colt = GetShapeForItemKind(ItemKind::Colt1911);
    EXPECT_TRUE(colt.IsValid());
    EXPECT_EQ(colt.width, 1);
    EXPECT_EQ(colt.height, 2);
}