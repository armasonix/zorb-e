#include "pch.h"
#include "Gameplay/Components.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(HealthTests, DefaultConstructedIsZeroed)
{
    Health h;

    EXPECT_EQ(0, h.current);
    EXPECT_EQ(0, h.max);
}

TEST(HealthTests, ConstructorClampsNegativeValuesToZero)
{
    Health h(-10, -5);

    EXPECT_EQ(0, h.max);
    EXPECT_EQ(0, h.current);
}

TEST(HealthTests, ConstructorClampsCurrentToRange)
{
    // current < 0 -> 0
    {
        Health h(-5, 10);
        EXPECT_EQ(10, h.max);
        EXPECT_EQ(0, h.current);
    }

    // current > max -> max
    {
        Health h(50, 20);
        EXPECT_EQ(20, h.max);
        EXPECT_EQ(20, h.current);
    }

    // current in range -> unchanged
    {
        Health h(5, 20);
        EXPECT_EQ(20, h.max);
        EXPECT_EQ(5, h.current);
    }
}

TEST(HealthTests, ApplyDamageReducesHealthAndClampsAtZero)
{
    Health h(10, 10);

    ApplyDamage(h, 3);
    EXPECT_EQ(7, h.current);

    ApplyDamage(h, 10); // overkill
    EXPECT_EQ(0, h.current);

    // non-positive damage should not change health
    ApplyDamage(h, 0);
    EXPECT_EQ(0, h.current);
    ApplyDamage(h, -5);
    EXPECT_EQ(0, h.current);
}

TEST(DamageTests, DefaultAndExplicitConstruction)
{
    Damage d1;
    EXPECT_EQ(0, d1.amount);

    Damage d2(15);
    EXPECT_EQ(15, d2.amount);
}

TEST(FactionTests, DefaultIsNeutralAndCanBeSet)
{
    Faction f;
    EXPECT_EQ(FactionType::Neutral, f.value);

    f.value = FactionType::Player;
    EXPECT_EQ(FactionType::Player, f.value);

    f.value = FactionType::Enemy;
    EXPECT_EQ(FactionType::Enemy, f.value);
}