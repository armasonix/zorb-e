#include "pch.h"
#include "gtest/gtest.h"
#include "core/SaveLoadModel.h"
#include "core/SaveBinary.h"
#include "gameplay/SaveLoadMetaModel.h"

using namespace Zorb::Core;
using namespace Zorb::Gameplay;

TEST(SaveFileHeaderTests, DefaultsAreInitialized)
{
    SaveFileHeader h{};

    EXPECT_TRUE(HasValidMagic(h));
    EXPECT_EQ(kCurrentSaveVersion, h.saveVersion);
    EXPECT_EQ(kCurrentEngineSaveVersion, h.engineVersion);
    EXPECT_EQ(0u, h.contentHash);
}

TEST(SaveLoadMetaModelTests, SerializableRunMetaRoundTrips)
{
    SerializableRunMeta src{};
    src.runIndex = 5;
    src.baseSeed = 123456u;
    src.currentDepth = 3;

    std::vector<std::uint8_t> buffer;
    SaveBinaryWriter writer(buffer);
    Serialize(writer, src);

    SerializableRunMeta dst{};
    SaveBinaryReader reader(buffer);
    ASSERT_TRUE(Deserialize(reader, dst));

    EXPECT_EQ(src.runIndex, dst.runIndex);
    EXPECT_EQ(src.baseSeed, dst.baseSeed);
    EXPECT_EQ(src.currentDepth, dst.currentDepth);
}

TEST(SaveLoadMetaModelTests, SerializableExtractionMetaRoundTrips)
{
    SerializableExtractionMeta src{};
    src.metaRunIndex = 42u;
    src.totalItemsExtracted = 7u;
    src.totalItemsLost = 3u;
    src.lastOutcome = SerializableRaidOutcomeType::Killed;

    std::vector<std::uint8_t> buffer;
    SaveBinaryWriter writer(buffer);
    Serialize(writer, src);

    SerializableExtractionMeta dst{};
    SaveBinaryReader reader(buffer);
    ASSERT_TRUE(Deserialize(reader, dst));

    EXPECT_EQ(src.metaRunIndex, dst.metaRunIndex);
    EXPECT_EQ(src.totalItemsExtracted, dst.totalItemsExtracted);
    EXPECT_EQ(src.totalItemsLost, dst.totalItemsLost);
    EXPECT_EQ(src.lastOutcome, dst.lastOutcome);
}

TEST(SaveLoadMetaModelTests, SerializableRpgStateBundleRoundTrips)
{
    SerializableRpgStateBundle src{};

    src.attributes.strength = 10;
    src.attributes.dexterity = 7;
    src.attributes.intellect = 4;
    src.attributes.constitution = 12;
    src.attributes.luck = 9;

    src.progression.level = 3;
    src.progression.currentXp = 55;
    src.progression.xpToNext = 100;
    src.progression.attributePoints = 2;
    src.progression.perkPoints = 1;

    src.ownedPerkIds.push_back(1);  // example, StrongBack
    src.ownedPerkIds.push_back(2);  // exampple, DeadlyPrecision

    std::vector<std::uint8_t> buffer;
    SaveBinaryWriter writer(buffer);
    Serialize(writer, src);

    SerializableRpgStateBundle dst{};
    SaveBinaryReader reader(buffer);
    ASSERT_TRUE(Deserialize(reader, dst));

    EXPECT_EQ(src.attributes.strength, dst.attributes.strength);
    EXPECT_EQ(src.attributes.dexterity, dst.attributes.dexterity);
    EXPECT_EQ(src.attributes.intellect, dst.attributes.intellect);
    EXPECT_EQ(src.attributes.constitution, dst.attributes.constitution);
    EXPECT_EQ(src.attributes.luck, dst.attributes.luck);

    EXPECT_EQ(src.progression.level, dst.progression.level);
    EXPECT_EQ(src.progression.currentXp, dst.progression.currentXp);
    EXPECT_EQ(src.progression.xpToNext, dst.progression.xpToNext);
    EXPECT_EQ(src.progression.attributePoints, dst.progression.attributePoints);
    EXPECT_EQ(src.progression.perkPoints, dst.progression.perkPoints);

    ASSERT_EQ(src.ownedPerkIds.size(), dst.ownedPerkIds.size());
    for (std::size_t i = 0; i < src.ownedPerkIds.size(); ++i)
    {
        EXPECT_EQ(src.ownedPerkIds[i], dst.ownedPerkIds[i]);
    }
}