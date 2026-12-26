#include "pch.h"
#include "RpgExperienceSystem.h"
#include "ECS/Registry.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Core::RunMetadata;

    int RpgExperienceSystem::ComputeBaseXpPerEnemy(const RunMetadata* meta) noexcept
    {
        int depth = 1;
        if (meta)
        {
            depth = meta->currentDepth;
            if (depth < 1)
                depth = 1;
        }

        // xpPerEnemy(depth) = 15 + (depth - 1) * 5
        return 15 + (depth - 1) * 5;
    }

    int RpgExperienceSystem::ApplyIntellectMultiplier(int baseXp, const RpgAttributes& attrs) noexcept
    {
        if (baseXp <= 0)
            return 0;

        const float base = static_cast<float>(baseXp);

        // xpGainMultiplier = 1.0f + (INT - 5) * 0.01f, clamped to [0.5, 2.0]
        float mult = 1.0f + (static_cast<float>(attrs.intellect) - 5.0f) * 0.01f;

        if (mult < 0.5f) mult = 0.5f;
        if (mult > 2.0f) mult = 2.0f;

        float xp = base * mult;
        int result = static_cast<int>(xp + 0.5f); // round to nearest

        if (result < 0)
            result = 0;

        return result;
    }

    void RpgExperienceSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* prog = registry.GetComponent<RpgProgression>(m_player);
        auto* attrs = registry.GetComponent<RpgAttributes>(m_player);
        auto* player = registry.GetComponent<PlayerTag>(m_player);

        if (!prog || !attrs || !player)
            return;

        prog->Normalize();

        const int baseXpPerEnemy = ComputeBaseXpPerEnemy(m_runMetadata);

        int totalXpGain = 0;

        for (auto& entry : m_enemies)
        {
            if (entry.xpGranted)
                continue;

            auto* faction = registry.GetComponent<Faction>(entry.id);
            auto* dead = registry.GetComponent<DeadTag>(entry.id);

            // only enemies that are dead
            if (!faction || faction->value != FactionType::Enemy)
                continue;
            if (!dead)
                continue;

            const int xp = ApplyIntellectMultiplier(baseXpPerEnemy, *attrs);
            totalXpGain += xp;
            entry.xpGranted = true;
        }

        if (totalXpGain <= 0)
            return;

        prog->currentXp += totalXpGain;
        if (prog->currentXp < 0)
            prog->currentXp = 0;

        // level-up loop: XP overflow can cause multiple level ups
        while (prog->currentXp >= prog->xpToNext)
        {
            prog->currentXp -= prog->xpToNext;

            prog->level += 1;
            if (prog->level < 1)
                prog->level = 1;

            prog->attributePoints += 2;
            prog->perkPoints += 1;

            prog->xpToNext = RpgProgression::ComputeXpToNext(prog->level);
        }

        prog->Normalize();
    }
}