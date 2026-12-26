#include "pch.h"
#include "ECS/Registry.h"
#include "Gameplay/Components.h"
#include "Gameplay/DiseaseSystem.h"
#include "gtest/gtest.h"

using namespace Zorb::ECS;
using namespace Zorb::Gameplay;

namespace
{
    bool HasDisease(const Diseases& diseases, DiseaseKind kind)
    {
        for (const auto& d : diseases.active)
        {
            if (d.kind == kind)
                return true;
        }
        return false;
    }
}

TEST(DiseasePlaceholderTests, DefaultDiseasesComponentHasNoActiveDiseases)
{
    Diseases diseases{};
    EXPECT_TRUE(diseases.active.empty());
}

TEST(DiseasePlaceholderTests, DiseaseStructStoresKindSeverityAndTime)
{
    Disease d{};
    d.kind = DiseaseKind::Infection;
    d.severity = 0.75f;
    d.timeSinceInfectionSeconds = 10.0f;

    EXPECT_EQ(DiseaseKind::Infection, d.kind);
    EXPECT_FLOAT_EQ(0.75f, d.severity);
    EXPECT_FLOAT_EQ(10.0f, d.timeSinceInfectionSeconds);
}

TEST(DiseasePlaceholderTests, DiseaseSystemDoesNothingYetButDoesNotModifyData)
{
    Registry registry;

    EntityId e = registry.CreateEntity();

    Diseases diseases{};
    Disease d{};
    d.kind = DiseaseKind::Infection;
    d.severity = 0.5f;
    d.timeSinceInfectionSeconds = 5.0f;
    diseases.active.push_back(d);

    registry.AddComponent<Diseases>(e, diseases);

    DiseaseSystem system;
    system.RegisterEntity(e);

    system.Update(registry, 1.0f);

    auto* stored = registry.GetComponent<Diseases>(e);
    ASSERT_NE(nullptr, stored);
    ASSERT_EQ(1u, stored->active.size());

    const Disease& after = stored->active[0];
    EXPECT_EQ(d.kind, after.kind);
    EXPECT_GT(after.severity, d.severity);
    EXPECT_GT(after.timeSinceInfectionSeconds, d.timeSinceInfectionSeconds);
}

TEST(DiseasePlaceholderTests, FeverRaisesThirstAndParasiteRaisesFatigue)
{
    Registry registry;
    EntityId e = registry.CreateEntity();
    registry.AddComponent<SurvivalStats>(e, SurvivalStats{});
    Diseases diseases{};
    Disease fever{};
    fever.kind = DiseaseKind::Fever;
    fever.severity = 1.0f;
    diseases.active.push_back(fever);
    Disease parasite{};
    parasite.kind = DiseaseKind::Parasite;
    parasite.severity = 1.0f;
    diseases.active.push_back(parasite);
    registry.AddComponent<Diseases>(e, diseases);

    DiseaseSystem system;
    system.RegisterEntity(e);
    system.Update(registry, 1.0f);

    auto* survival = registry.GetComponent<SurvivalStats>(e);
    ASSERT_NE(nullptr, survival);
    EXPECT_GT(survival->thirst, 0.0f);
    EXPECT_GT(survival->fatigue, 0.0f);
}

TEST(DiseasePlaceholderTests, DiseaseSystemIgnoresEntitiesWithoutDiseasesComponent)
{
    Registry registry;

    EntityId e = registry.CreateEntity();
    // no Diseases component

    DiseaseSystem system;
    system.RegisterEntity(e);

    system.Update(registry, 1.0f);

    SUCCEED();
}