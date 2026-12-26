#include "pch.h"
#include "Gameplay/JigsawInventory.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(JigsawInventoryTests, RectangleShapeIsValidAndNonEmpty)
{
    JigsawItemShape shape = MakeRectShape(2, 3);

    EXPECT_TRUE(shape.IsValid());
    EXPECT_EQ(2, shape.width);
    EXPECT_EQ(3, shape.height);
    EXPECT_FALSE(shape.IsEmpty());

    // all cells are occupied for a rectangle
    for (int y = 0; y < shape.height; ++y)
    {
        for (int x = 0; x < shape.width; ++x)
        {
            EXPECT_TRUE(shape.HasCell(x, y));
        }
    }
}

TEST(JigsawInventoryTests, GetShapeForItemKindMapsKnownItems)
{
    // FoodRation & HealthPotion -> 1x1
    {
        JigsawItemShape foodShape = GetShapeForItemKind(ItemKind::FoodRation);
        EXPECT_TRUE(foodShape.IsValid());
        EXPECT_EQ(1, foodShape.width);
        EXPECT_EQ(1, foodShape.height);
        EXPECT_TRUE(foodShape.HasCell(0, 0));

        JigsawItemShape potionShape = GetShapeForItemKind(ItemKind::HealthPotion);
        EXPECT_TRUE(potionShape.IsValid());
        EXPECT_EQ(1, potionShape.width);
        EXPECT_EQ(1, potionShape.height);
        EXPECT_TRUE(potionShape.HasCell(0, 0));
    }

    // WaterBottle -> 1x2 vertical item
    {
        JigsawItemShape bottleShape = GetShapeForItemKind(ItemKind::WaterBottle);
        EXPECT_TRUE(bottleShape.IsValid());
        EXPECT_EQ(1, bottleShape.width);
        EXPECT_EQ(2, bottleShape.height);
        EXPECT_TRUE(bottleShape.HasCell(0, 0));
        EXPECT_TRUE(bottleShape.HasCell(0, 1));
    }

    // Sword -> 1x3
    {
        JigsawItemShape swordShape = GetShapeForItemKind(ItemKind::Sword);
        EXPECT_TRUE(swordShape.IsValid());
        EXPECT_EQ(1, swordShape.width);
        EXPECT_EQ(3, swordShape.height);
        EXPECT_TRUE(swordShape.HasCell(0, 0));
        EXPECT_TRUE(swordShape.HasCell(0, 1));
        EXPECT_TRUE(swordShape.HasCell(0, 2));
    }
}

TEST(JigsawInventoryTests, RotateClockwiseRotatesShapeCorrectly)
{
    // 2x3 custom pattern
    // [X .]
    // [. X]
    // [. .]
    JigsawItemShape shape;
    shape.width = 2;
    shape.height = 3;
    shape.cells.resize(6, false);

    // (x=0,y=0) and (x=1,y=1) are occupied
    shape.cells[0] = true;  // (0,0)
    shape.cells[3] = true;  // (1,1) => index = 1 + 1*2 = 3

    ASSERT_TRUE(shape.IsValid());
    ASSERT_FALSE(shape.IsEmpty());

    JigsawItemShape rotated = RotateClockwise(shape);

    EXPECT_EQ(3, rotated.width);
    EXPECT_EQ(2, rotated.height);
    EXPECT_TRUE(rotated.IsValid());

    // expected rotated pattern width=3, height=2
    // row 0: [. . X]
    // row 1: [. X .]
    EXPECT_FALSE(rotated.HasCell(0, 0));
    EXPECT_FALSE(rotated.HasCell(1, 0));
    EXPECT_TRUE(rotated.HasCell(2, 0));

    EXPECT_FALSE(rotated.HasCell(0, 1));
    EXPECT_TRUE(rotated.HasCell(1, 1));
    EXPECT_FALSE(rotated.HasCell(2, 1));
}

TEST(JigsawInventoryTests, BackpackAndChestRigHelpersAreFalseForNonContainerItems)
{
    // no dedicated backpack chest-rig item kinds
    // existing loot types must not be classified as containers
    EXPECT_FALSE(IsBackpackItem(ItemKind::FoodRation));
    EXPECT_FALSE(IsBackpackItem(ItemKind::WaterBottle));
    EXPECT_FALSE(IsBackpackItem(ItemKind::Sword));

    EXPECT_FALSE(IsChestRigItem(ItemKind::FoodRation));
    EXPECT_FALSE(IsChestRigItem(ItemKind::HealthPotion));
    EXPECT_FALSE(IsChestRigItem(ItemKind::Sword));
}