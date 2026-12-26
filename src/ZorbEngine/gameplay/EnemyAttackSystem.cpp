#include "pch.h"
#include "EnemyAttackSystem.h"
#include "RpgWeaponDamage.h"
#include "RaidLoadout.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;

    void EnemyAttackSystem::Update(Registry& registry, float /*deltaTime*/)
    {
        if (!m_hasPlayer)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerHealth = registry.GetComponent<Health>(m_player);
        auto* playerFaction = registry.GetComponent<Faction>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        auto* playerDead = registry.GetComponent<DeadTag>(m_player);

        if (!playerPos || !playerHealth || !playerFaction || !playerTag || playerDead)
            return;

        int totalDamage = 0;
        bool bossHit = false;
        bool gruntHit = false;

        for (EntityId enemyId : m_enemies)
        {
            auto* enemyPos = registry.GetComponent<Position>(enemyId);
            auto* enemyFaction = registry.GetComponent<Faction>(enemyId);
            auto* enemyTag = registry.GetComponent<EnemyTag>(enemyId);
            auto* enemyDead = registry.GetComponent<DeadTag>(enemyId);

            if (!enemyPos || !enemyFaction || !enemyTag)
                continue;

            if (enemyDead)
                continue;

            if (enemyFaction->value == playerFaction->value)
                continue;

            const bool boss = registry.HasComponent<BossTag>(enemyId);
            const float reach = boss ? m_meleeRange * 1.35f : m_meleeRange;
            if (!IsInMeleeRange(*enemyPos, *playerPos, reach))
                continue;

            int enemyDamage = ComputeRpgWeaponDamageFromRegistry(registry, enemyId, m_damagePerHit);
            if (enemyDamage < 0)
                enemyDamage = 0;
            if (boss)
                enemyDamage *= 3;
            if (m_loadout)
                enemyDamage = AbsorbArmorHit(*m_loadout, enemyDamage);

            totalDamage += enemyDamage;
            if (registry.HasComponent<BossTag>(enemyId))
                bossHit = true;
            else
                gruntHit = true;

            if (m_audio)
            {
                m_audio->PlaySound(m_hitSound, 1.0f);
            }
        }

        if (totalDamage > 0)
        {
            Diseases* diseases = registry.GetComponent<Diseases>(m_player);
            if ((bossHit || gruntHit) && !diseases)
                diseases = &registry.AddComponent<Diseases>(m_player, Diseases{});
            if (diseases && gruntHit)
                AddDiseaseIfMissing(*diseases, DiseaseKind::Infection, 0.15f);
            if (diseases && bossHit)
                AddDiseaseIfMissing(*diseases, DiseaseKind::Parasite, 0.2f);
            if (gruntHit)
            {
                StatusEffects* effects = registry.GetComponent<StatusEffects>(m_player);
                if (!effects)
                    effects = &registry.AddComponent<StatusEffects>(m_player, StatusEffects{});
                bool alreadyBleeding = false;
                for (const StatusEffect& effect : effects->active)
                {
                    if (effect.kind == StatusEffectKind::Bleeding)
                        alreadyBleeding = true;
                }
                if (!alreadyBleeding)
                {
                    StatusEffect bleeding{};
                    bleeding.kind = StatusEffectKind::Bleeding;
                    bleeding.timeLeftSeconds = 12.0f;
                    bleeding.intensity = 1.0f;
                    effects->active.push_back(bleeding);
                }
            }
            if (auto* dmg = registry.GetComponent<Damage>(m_player))
            {
                dmg->amount += totalDamage;
            }
            else
            {
                registry.AddComponent<Damage>(m_player, Damage{ totalDamage });
            }
        }
    }
}