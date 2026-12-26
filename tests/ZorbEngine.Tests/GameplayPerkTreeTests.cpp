#include "pch.h"
#include "Gameplay/Components.h"
#include "Gameplay/PerkTree.h"
#include "gtest/gtest.h"

using namespace Zorb::Gameplay;

TEST(PerkTreeTests, ContainsCorePerks)
{
    const auto& defs = GetAllPerkDefinitions();

    // must contain at least the 4 core perks
    EXPECT_GE(defs.size(), 4u);

    bool hasStrongBack = false;
    bool hasBrutalStrikes = false;
    bool hasQuickReflexes = false;
    bool hasDeadlyPrecision = false;

    for (const auto& def : defs)
    {
        if (def.id == PerkId::StrongBack)      hasStrongBack = true;
        if (def.id == PerkId::BrutalStrikes)   hasBrutalStrikes = true;
        if (def.id == PerkId::QuickReflexes)   hasQuickReflexes = true;
        if (def.id == PerkId::DeadlyPrecision) hasDeadlyPrecision = true;
    }

    EXPECT_TRUE(hasStrongBack);
    EXPECT_TRUE(hasBrutalStrikes);
    EXPECT_TRUE(hasQuickReflexes);
    EXPECT_TRUE(hasDeadlyPrecision);
}

TEST(PerkTreeTests, FindPerkDefinitionReturnsNonNullForKnownPerks)
{
    EXPECT_NE(nullptr, FindPerkDefinition(PerkId::StrongBack));
    EXPECT_NE(nullptr, FindPerkDefinition(PerkId::BrutalStrikes));
    EXPECT_NE(nullptr, FindPerkDefinition(PerkId::QuickReflexes));
    EXPECT_NE(nullptr, FindPerkDefinition(PerkId::DeadlyPrecision));
}

TEST(PerkTreeTests, PerkMetadataMatchesSpec)
{
    const PerkDefinition* strongBack = FindPerkDefinition(PerkId::StrongBack);
    ASSERT_NE(nullptr, strongBack);
    EXPECT_EQ(1, strongBack->requiredLevel);
    EXPECT_EQ(1, strongBack->perkPointCost);
    EXPECT_TRUE(strongBack->prerequisites.empty());

    const PerkDefinition* brutal = FindPerkDefinition(PerkId::BrutalStrikes);
    ASSERT_NE(nullptr, brutal);
    EXPECT_EQ(2, brutal->requiredLevel);
    EXPECT_EQ(1, brutal->perkPointCost);

    const PerkDefinition* quick = FindPerkDefinition(PerkId::QuickReflexes);
    ASSERT_NE(nullptr, quick);
    EXPECT_EQ(2, quick->requiredLevel);
    EXPECT_EQ(1, quick->perkPointCost);

    const PerkDefinition* deadly = FindPerkDefinition(PerkId::DeadlyPrecision);
    ASSERT_NE(nullptr, deadly);
    EXPECT_EQ(3, deadly->requiredLevel);
    EXPECT_EQ(1, deadly->perkPointCost);
    ASSERT_EQ(1u, deadly->prerequisites.size());
    EXPECT_EQ(PerkId::QuickReflexes, deadly->prerequisites[0]);
}

TEST(OwnedPerksTests, StartsEmptyAndHasPerkReturnsFalse)
{
    OwnedPerks owned;
    EXPECT_TRUE(owned.unlocked.empty());
    EXPECT_FALSE(owned.HasPerk(PerkId::StrongBack));
}

TEST(OwnedPerksTests, AddPerkIsIdempotentAndStored)
{
    OwnedPerks owned;

    bool addedFirst = owned.AddPerk(PerkId::StrongBack);
    bool addedSecond = owned.AddPerk(PerkId::StrongBack);

    EXPECT_TRUE(addedFirst);
    EXPECT_FALSE(addedSecond);        // no duplicates
    EXPECT_TRUE(owned.HasPerk(PerkId::StrongBack));
    EXPECT_EQ(1u, owned.unlocked.size());
}

TEST(PerkTreeTests, PrerequisitesCheckDependsOnLevelAndOwnedPerks)
{
    // base progression and empty owned perks
    RpgProgression prog{};
    prog.level = 1;
    prog.currentXp = 0;
    prog.xpToNext = RpgProgression::ComputeXpToNext(1);

    OwnedPerks owned;

    const PerkDefinition* strongBack = FindPerkDefinition(PerkId::StrongBack);
    const PerkDefinition* brutal = FindPerkDefinition(PerkId::BrutalStrikes);
    const PerkDefinition* quick = FindPerkDefinition(PerkId::QuickReflexes);
    const PerkDefinition* deadly = FindPerkDefinition(PerkId::DeadlyPrecision);

    ASSERT_NE(nullptr, strongBack);
    ASSERT_NE(nullptr, brutal);
    ASSERT_NE(nullptr, quick);
    ASSERT_NE(nullptr, deadly);

    // level 1 only StrongBack should be allowed
    EXPECT_TRUE(ArePrerequisitesMet(owned, *strongBack, prog));
    EXPECT_FALSE(ArePrerequisitesMet(owned, *brutal, prog));
    EXPECT_FALSE(ArePrerequisitesMet(owned, *quick, prog));
    EXPECT_FALSE(ArePrerequisitesMet(owned, *deadly, prog));

    // level 2 BrutalStrikes and QuickReflexes become available no prereqs
    prog.level = 2;
    EXPECT_TRUE(ArePrerequisitesMet(owned, *brutal, prog));
    EXPECT_TRUE(ArePrerequisitesMet(owned, *quick, prog));
    EXPECT_FALSE(ArePrerequisitesMet(owned, *deadly, prog)); // still missing QuickReflexes

    // level 3 + QuickReflexes owned => DeadlyPrecision is allowed
    prog.level = 3;
    owned.AddPerk(PerkId::QuickReflexes);

    EXPECT_TRUE(ArePrerequisitesMet(owned, *deadly, prog));
}