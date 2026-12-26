#include "pch.h"
#include "PlayerAttackSystem.h"
#include "CombatTelemetryUtils.h"
#include "RpgWeaponDamage.h"
#include "RpgDerivedStatsCalculator.h"

namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Input::InputState;
    using Zorb::Input::IInputSource;

    namespace
    {
        static bool IsTargetInAimDirection(float dx, float dy, CardinalDirection dir) noexcept
        {
            const float adx = std::fabs(dx);
            const float ady = std::fabs(dy);

            switch (dir)
            {
            case CardinalDirection::Up:
                return dy < -0.3f && ady > adx * 0.7f;
            case CardinalDirection::Down:
                return dy > +0.3f && ady > adx * 0.7f;
            case CardinalDirection::Left:
                return dx < -0.3f && adx > ady * 0.7f;
            case CardinalDirection::Right:
                return dx > +0.3f && adx > ady * 0.7f;
            default:
                return false;
            }
        }

    }

    static bool IsHostile(FactionType playerFaction, FactionType other) noexcept
    {
        if (other == FactionType::Enemy && playerFaction != FactionType::Enemy)
            return true;
        return false;
    }

    void PlayerAttackSystem::Update(Registry& registry, float deltaTime)
    {
        if (!m_inputSource || !m_hasPlayer)
            return;

        InputState state = m_inputSource->GetState();

        // cooldown ticking on player
        if (auto* cd = registry.GetComponent<AttackCooldown>(m_player))
        {
            if (deltaTime > 0.0f && cd->timeLeftSeconds > 0.0f)
            {
                cd->timeLeftSeconds -= deltaTime;
                if (cd->timeLeftSeconds < 0.0f)
                    cd->timeLeftSeconds = 0.0f;
            }
        }

        bool attackJustPressed = state.attackPressed;
        if (!attackJustPressed)
        {
            const bool attackHeld = state.attackHeld;
            attackJustPressed = attackHeld && !m_wasAttackPressed;
            m_wasAttackPressed = attackHeld;
        }
        else
        {
            m_wasAttackPressed = state.attackHeld;
        }

        if (!attackJustPressed)
            return;

        auto* playerPos = registry.GetComponent<Position>(m_player);
        auto* playerTag = registry.GetComponent<PlayerTag>(m_player);
        auto* playerFaction = registry.GetComponent<Faction>(m_player);

        TargetingTelemetry* targeting = registry.GetComponent<TargetingTelemetry>(m_player);
        if (!targeting)
        {
            targeting = &registry.AddComponent<TargetingTelemetry>(m_player, TargetingTelemetry{});
        }

        if (!playerPos || !playerTag || !playerFaction)
        {
            SetTargeting(*targeting, Zorb::ECS::kInvalidEntityId, false);
            return;
        }

        // publish melee attack noise for AI hearing
        // even a miss still generates sound around the player
        if (m_noise)
        {
            NoiseEvent evt = MakeAttackNoise(playerPos->x, playerPos->y);
            m_noise->Add(evt);
        }

        // final hit damage
        // RPG formula (RpgAttributes + RpgProgression + OwnedPerks + EquippedWeapon);
        int finalDamage = ComputeRpgWeaponDamageFromRegistry(registry, m_player, m_damagePerHit);
        if (finalDamage < 0)
            finalDamage = 0;

        // aim direction ALWAYS from PlayerAim even without aimHeld
        CardinalDirection aimDir = CardinalDirection::Down;
        if (auto* aim = registry.GetComponent<PlayerAim>(m_player))
        {
            aimDir = aim->dir;
        }

        // gather candidates adjacent + LOS + range
        std::vector<EntityId> candidates;
        candidates.reserve(m_targets.size());

        for (EntityId target : m_targets)
        {
            if (target == m_player)
                continue;

            auto* targetPos = registry.GetComponent<Position>(target);
            auto* targetHealth = registry.GetComponent<Health>(target);
            auto* targetFaction = registry.GetComponent<Faction>(target);

            if (!targetPos || !targetHealth || !targetFaction)
                continue;

            if (!IsInMeleeRange(*playerPos, *targetPos, m_meleeRange))
                continue;

            if (!IsAdjacentManhattan1(*playerPos, *targetPos))
                continue;

            if (!HasClearMeleeLine(*playerPos, *targetPos))
                continue;

            if (registry.HasComponent<Damage>(target))
                continue;

            candidates.push_back(target);
        }

        if (candidates.empty())
        {
            SetTargeting(*targeting, Zorb::ECS::kInvalidEntityId, false);
            return;
        }

        // pick target
        EntityId bestTarget{};
        bool hasBest = false;
        float bestDist = 0.0f;
        FactionType bestFaction = FactionType::Neutral;

        // If only one candidate attack it
        if (candidates.size() == 1)
        {
            bestTarget = candidates[0];
            hasBest = true;

            if (auto* tf = registry.GetComponent<Faction>(bestTarget))
                bestFaction = tf->value;
        }
        else
        {
            // Prefer candidates in aim direction
            bool foundInAim = false;

            for (EntityId target : candidates)
            {
                auto* targetPos = registry.GetComponent<Position>(target);
                auto* targetFaction = registry.GetComponent<Faction>(target);
                if (!targetPos || !targetFaction)
                    continue;

                const float dx = targetPos->x - playerPos->x;
                const float dy = targetPos->y - playerPos->y;
                const float dist = std::fabs(dx) + std::fabs(dy);
                const bool inAim = IsTargetInAimDirection(dx, dy, aimDir);

                if (inAim && !foundInAim)
                {
                    foundInAim = true;
                    hasBest = false;
                }

                if (foundInAim && !inAim)
                    continue;

                if (!hasBest || dist < bestDist)
                {
                    hasBest = true;
                    bestTarget = target;
                    bestDist = dist;
                    bestFaction = targetFaction->value;
                }
            }
        }

        if (!hasBest)
        {
            SetTargeting(*targeting, Zorb::ECS::kInvalidEntityId, false);
            return;
        }

        SetTargeting(*targeting, bestTarget, true);

        // if cooldown still active consume input
        if (auto* cd = registry.GetComponent<AttackCooldown>(m_player))
        {
            if (cd->timeLeftSeconds > 0.0f)
            {
                return;
            }
        }

        // neutral friendly warning gate
        bool hostile = IsHostile(playerFaction->value, bestFaction);
        auto* pending = registry.GetComponent<PendingNonHostileAttack>(m_player);

        if (!hostile)
        {
            if (!pending)
            {
                pending = &registry.AddComponent<PendingNonHostileAttack>(m_player, PendingNonHostileAttack{});
            }

            // tick pending timer
            if (deltaTime > 0.0f && pending->active && pending->timeLeftSeconds > 0.0f)
            {
                pending->timeLeftSeconds -= deltaTime;
                if (pending->timeLeftSeconds < 0.0f)
                    pending->timeLeftSeconds = 0.0f;
            }

            const bool sameTarget = pending->active && pending->target == bestTarget && pending->timeLeftSeconds > 0.0f;
            if (!sameTarget)
            {
                // first press arm warning window, no damage
                pending->target = bestTarget;
                pending->timeLeftSeconds = 1.0f;
                pending->active = true;
                return;
            }

            // second press allow damage and clear pending
            pending->active = false;
            pending->timeLeftSeconds = 0.0f;
        }
        else
        {
            // hostile target clear any stale pending warning
            if (pending)
            {
                pending->active = false;
                pending->timeLeftSeconds = 0.0f;
            }
        }

        // apply damage to selected target
        if (finalDamage > 0)
        {
            if (auto* attrs = registry.GetComponent<RpgAttributes>(m_player))
            {
                auto* prog = registry.GetComponent<RpgProgression>(m_player);
                auto* perks = registry.GetComponent<OwnedPerks>(m_player);
                if (prog && perks)
                {
                    const RpgDerivedStats stats = ComputeDerivedStats(*attrs, *prog, *perks);
                    if (stats.critChance > 0.0f && m_rng.NextFloat01() < stats.critChance)
                    {
                        const float mult = stats.critMultiplier < 1.0f ? 1.0f : stats.critMultiplier;
                        finalDamage = static_cast<int>(static_cast<float>(finalDamage) * mult + 0.5f);
                        if (finalDamage < 1)
                            finalDamage = 1;
                        CritFlash* flash = registry.GetComponent<CritFlash>(m_player);
                        if (!flash)
                            flash = &registry.AddComponent<CritFlash>(m_player, CritFlash{});
                        flash->pulses += 1;
                    }
                }
            }
            registry.AddComponent<Damage>(bestTarget, Damage{ finalDamage });

            if (m_audio)
            {
                m_audio->PlaySound(m_hitSound, 1.0f);
            }
        }

        // start cooldown after successful attack
        if (auto* cd = registry.GetComponent<AttackCooldown>(m_player))
        {
            cd->timeLeftSeconds = cd->cooldownSeconds;
        }
    }
}