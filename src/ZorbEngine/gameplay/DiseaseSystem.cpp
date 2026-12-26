#include "pch.h"
#include "DiseaseSystem.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void DiseaseSystem::Update(Registry& registry, float deltaTime)
    {
        if (deltaTime <= 0.0f)
            return;

        for (EntityId id : m_entities)
        {
            auto* diseases = registry.GetComponent<Diseases>(id);
            if (!diseases)
                continue;

            auto* survival = registry.GetComponent<SurvivalStats>(id);
            auto* health = registry.GetComponent<Health>(id);

            for (Disease& disease : diseases->active)
            {
                const float before = disease.timeSinceInfectionSeconds;
                disease.timeSinceInfectionSeconds += deltaTime;
                disease.severity += deltaTime * 0.05f;
                if (disease.severity > 1.0f)
                    disease.severity = 1.0f;

                if (disease.kind == DiseaseKind::Fever)
                {
                    if (survival)
                    {
                        survival->thirst += deltaTime * disease.severity * 2.0f;
                        if (survival->thirst > 100.0f)
                            survival->thirst = 100.0f;
                    }
                    continue;
                }

                if (disease.kind == DiseaseKind::Parasite)
                {
                    if (survival)
                    {
                        survival->fatigue += deltaTime * disease.severity * 2.0f;
                        if (survival->fatigue > 100.0f)
                            survival->fatigue = 100.0f;
                    }
                    continue;
                }

                if (disease.kind != DiseaseKind::Infection)
                    continue;

                if (survival)
                {
                    survival->hunger += deltaTime * disease.severity * 2.0f;
                    if (survival->hunger > 100.0f)
                        survival->hunger = 100.0f;
                }

                const int beforeStep = static_cast<int>(before / 3.0f);
                const int afterStep = static_cast<int>(disease.timeSinceInfectionSeconds / 3.0f);
                if (health && afterStep > beforeStep && health->current > 0)
                {
                    health->current -= 1;
                    if (health->current < 0)
                        health->current = 0;
                }
            }
        }
    }
}