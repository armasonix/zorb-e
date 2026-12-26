#include "pch.h"
#include "gtest/gtest.h"
#include "core/SaveLoadModel.h"
#include "core/SaveBinary.h"
#include "gameplay/SaveLoadMetaModel.h"

using namespace Zorb::Core;
using namespace Zorb::Gameplay;

TEST(MetaSaveLoadTests, FullSerializableMetaSnapshotRoundTrips)
{
    SaveFileHeader header{};
    SerializableRunMeta run{};
    SerializableExtractionMeta meta{};
    SerializableRpgStateBundle rpg{};

    run.runIndex = 2;
    run.baseSeed = 987654u;
    run.currentDepth = 4;

    meta.metaRunIndex = 1u;
    meta.totalItemsExtracted = 10u;
    meta.totalItemsLost = 2u;
    meta.lastOutcome = SerializableRaidOutcomeType::Extracted;

    rpg.attributes.strength = 6;
    rpg.attributes.dexterity = 5;
    rpg.attributes.intellect = 3;
    rpg.attributes.constitution = 7;
    rpg.attributes.luck = 4;

    rpg.progression.level = 2;
    rpg.progression.currentXp = 30;
    rpg.progression.xpToNext = 60;
    rpg.progression.attributePoints = 1;
    rpg.progression.perkPoints = 1;

    rpg.ownedPerkIds.push_back(1);
    rpg.ownedPerkIds.push_back(3);

    // Save

    std::vector<std::uint8_t> buffer;
    SaveBinaryWriter writer(buffer);

    writer.WriteBytes(&header, sizeof(header));
    Serialize(writer, run);
    Serialize(writer, meta);
    Serialize(writer, rpg);

    ASSERT_FALSE(buffer.empty());

    // Load

    SaveFileHeader header2{};
    SerializableRunMeta run2{};
    SerializableExtractionMeta meta2{};
    SerializableRpgStateBundle rpg2{};

    SaveBinaryReader reader(buffer);

    ASSERT_TRUE(reader.ReadBytes(&header2, sizeof(header2)));
    EXPECT_TRUE(HasValidMagic(header2));
    EXPECT_EQ(kCurrentSaveVersion, header2.saveVersion);
    EXPECT_EQ(kCurrentEngineSaveVersion, header2.engineVersion);

    ASSERT_TRUE(Deserialize(reader, run2));
    ASSERT_TRUE(Deserialize(reader, meta2));
    ASSERT_TRUE(Deserialize(reader, rpg2));

    // Checks

    EXPECT_EQ(run.runIndex, run2.runIndex);
    EXPECT_EQ(run.baseSeed, run2.baseSeed);
    EXPECT_EQ(run.currentDepth, run2.currentDepth);

    EXPECT_EQ(meta.metaRunIndex, meta2.metaRunIndex);
    EXPECT_EQ(meta.totalItemsExtracted, meta2.totalItemsExtracted);
    EXPECT_EQ(meta.totalItemsLost, meta2.totalItemsLost);
    EXPECT_EQ(meta.lastOutcome, meta2.lastOutcome);

    EXPECT_EQ(rpg.attributes.strength, rpg2.attributes.strength);
    EXPECT_EQ(rpg.attributes.dexterity, rpg2.attributes.dexterity);
    EXPECT_EQ(rpg.attributes.intellect, rpg2.attributes.intellect);
    EXPECT_EQ(rpg.attributes.constitution, rpg2.attributes.constitution);
    EXPECT_EQ(rpg.attributes.luck, rpg2.attributes.luck);

    EXPECT_EQ(rpg.progression.level, rpg2.progression.level);
    EXPECT_EQ(rpg.progression.currentXp, rpg2.progression.currentXp);
    EXPECT_EQ(rpg.progression.xpToNext, rpg2.progression.xpToNext);
    EXPECT_EQ(rpg.progression.attributePoints, rpg2.progression.attributePoints);
    EXPECT_EQ(rpg.progression.perkPoints, rpg2.progression.perkPoints);

    ASSERT_EQ(rpg.ownedPerkIds.size(), rpg2.ownedPerkIds.size());
    for (std::size_t i = 0; i < rpg.ownedPerkIds.size(); ++i)
    {
        EXPECT_EQ(rpg.ownedPerkIds[i], rpg2.ownedPerkIds[i]);
    }

    EXPECT_TRUE(reader.IsEOF());
}