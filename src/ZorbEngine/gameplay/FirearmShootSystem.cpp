#include "pch.h"
#include "FirearmShootSystem.h"
#include "CombatTelemetryUtils.h"
#include "TargetingHelpers.h"
#include "SpriteAppearance.h"
#include "RpgDerivedStatsCalculator.h"
#include <algorithm>
#include <cmath>


namespace Zorb::Gameplay
{
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Input::InputState;
    using Zorb::Input::IInputSource;

    namespace
    {
        bool TryShoot(Registry& registry,
            EntityId shooter,
            const Zorb::World::FovGrid& fovGrid,
            Position& shooterPos,
            FirearmStats& firearm,
            AmmoContainer& ammo,
            Faction& shooterFaction,
            bool aimHeld,
            CombatRng& rng,
            EntityId& outTarget)
        {
            auto* livePos = registry.GetComponent<Position>(shooter);
            auto* liveFirearm = registry.GetComponent<FirearmStats>(shooter);
            auto* liveAmmo = registry.GetComponent<AmmoContainer>(shooter);
            auto* liveFaction = registry.GetComponent<Faction>(shooter);
            if (!livePos || !liveFirearm || !liveAmmo || !liveFaction)
                return false;

            if (!AcquireHostileTarget(registry, shooter, fovGrid, *livePos, *liveFirearm, *liveFaction, outTarget))
                return false;

            if (!CanShoot(*liveAmmo))
                return false;

            if (!TryConsumeAmmo(*liveAmmo, 1))
                return false;

            const int damage = GetAmmoDamage(liveAmmo->ammoKind);
            if (damage <= 0)
                return false;

            auto* targetPos = registry.GetComponent<Position>(outTarget);
            if (!targetPos)
                return false;

            float dx = targetPos->x - livePos->x;
            float dy = targetPos->y - livePos->y;
            const float len = std::sqrt(dx * dx + dy * dy);
            if (len < 0.001f)
                return false;

            dx /= len;
            dy /= len;

            const float spread = aimHeld ? liveFirearm->spreadAim : liveFirearm->spreadHip;
            const float jitter = (rng.NextFloat01() - 0.5f) * spread;
            float ndx = dx - dy * jitter;
            float ndy = dy + dx * jitter;
            const float nlen = std::sqrt(ndx * ndx + ndy * ndy);
            if (nlen > 0.001f)
            {
                ndx /= nlen;
                ndy /= nlen;
            }

            constexpr float kProjectileSpeed = 14.0f;
            int shotDamage = damage;
            if (auto* attrs = registry.GetComponent<RpgAttributes>(shooter))
            {
                auto* prog = registry.GetComponent<RpgProgression>(shooter);
                auto* perks = registry.GetComponent<OwnedPerks>(shooter);
                if (prog && perks)
                {
                    const RpgDerivedStats stats = ComputeDerivedStats(*attrs, *prog, *perks);
                    if (stats.critChance > 0.0f && rng.NextFloat01() < stats.critChance)
                    {
                        const float mult = stats.critMultiplier < 1.0f ? 1.0f : stats.critMultiplier;
                        shotDamage = static_cast<int>(static_cast<float>(shotDamage) * mult + 0.5f);
                        if (shotDamage < 1)
                            shotDamage = 1;
                        CritFlash* flash = registry.GetComponent<CritFlash>(shooter);
                        if (!flash)
                            flash = &registry.AddComponent<CritFlash>(shooter, CritFlash{});
                        flash->pulses += 1;
                    }
                }
            }
            const EntityId shot = registry.CreateEntity();
            registry.AddComponent<Position>(shot, *livePos);
            Projectile projectile{};
            projectile.vx = ndx * kProjectileSpeed;
            projectile.vy = ndy * kProjectileSpeed;
            projectile.damage = shotDamage;
            projectile.owner = shooter;
            projectile.rangeLeft = liveFirearm->maxRangeTiles;
            registry.AddComponent<Projectile>(shot, projectile);
            registry.AddComponent<SpriteAppearance>(shot,
                MakeSpriteTint(1.0f, 0.92f, 0.2f, 1.0f, RenderLayer::Effect, livePos->y));
            if (auto* look = registry.GetComponent<SpriteAppearance>(shot))
                look->scale = 0.28f;
            return true;
        }
    }

    void FirearmShootSystem::Update(Registry& registry, float deltaTime)
    {
        if (!m_inputSource || !m_hasShooter)
            return;

        InputState state = m_inputSource->GetState();
        const bool attackHeld = state.attackHeld;
        bool attackJustPressed = state.attackPressed;
        if (!attackJustPressed)
        {
            attackJustPressed = attackHeld && !m_prevAttackHeld;
        }
        m_prevAttackHeld = attackHeld;

        CombatInputTelemetry* inputTelemetry = registry.GetComponent<CombatInputTelemetry>(m_shooter);
        if (!inputTelemetry)
        {
            inputTelemetry = &registry.AddComponent<CombatInputTelemetry>(m_shooter, CombatInputTelemetry{});
        }
        inputTelemetry->aimHeld = state.aimHeld;
        inputTelemetry->attackHeld = attackHeld;

        auto* shooterPos = registry.GetComponent<Position>(m_shooter);
        auto* firearm = registry.GetComponent<FirearmStats>(m_shooter);
        auto* ammo = registry.GetComponent<AmmoContainer>(m_shooter);
        auto* shooterFaction = registry.GetComponent<Faction>(m_shooter);
        auto* fireControl = registry.GetComponent<FireControlState>(m_shooter);

        TargetingTelemetry* targeting = registry.GetComponent<TargetingTelemetry>(m_shooter);
        if (!targeting)
        {
            targeting = &registry.AddComponent<TargetingTelemetry>(m_shooter, TargetingTelemetry{});
        }

        if (!shooterPos || !firearm || !shooterFaction || !fireControl || !m_fovGrid)
        {
            SetTargeting(*targeting, Zorb::ECS::kInvalidEntityId, false);
            return;
        }

        EntityId selectedTarget{};
        const bool hasTarget = AcquireHostileTarget(registry, m_shooter, *m_fovGrid,
            *shooterPos, *firearm, *shooterFaction, selectedTarget);
        SetTargeting(*targeting, selectedTarget, hasTarget);

        if (!ammo)
            return;

        if (firearm->rateOfFire <= 0.0f)
            return;

        const float secondsPerShot = 1.0f / firearm->rateOfFire;
        fireControl->timeUntilNextShotSec -= deltaTime;

        FireMode mode = FireMode::Single;
        if (firearm->supportsAuto)
            mode = fireControl->mode;

        if (mode == FireMode::Single)
        {
            if (attackJustPressed && fireControl->timeUntilNextShotSec <= 0.0f)
            {
                EntityId shotTarget{};
                if (TryShoot(registry, m_shooter, *m_fovGrid, *shooterPos, *firearm, *ammo,
                    *shooterFaction, state.aimHeld, *m_rng, shotTarget))
                {
                    if (m_audio)
                        m_audio->PlaySound(m_shotSound, 0.45f);
                    fireControl->timeUntilNextShotSec = secondsPerShot;
                }
            }

            if (fireControl->timeUntilNextShotSec < 0.0f)
                fireControl->timeUntilNextShotSec = 0.0f;
            return;
        }

        // attack == held input
        if (!attackHeld)
        {
            if (fireControl->timeUntilNextShotSec < 0.0f)
                fireControl->timeUntilNextShotSec = 0.0f;
            return;
        }
        if (fireControl->timeUntilNextShotSec <= 0.0f)
        {
            do
            {
                EntityId shotTarget{};
                if (TryShoot(registry, m_shooter, *m_fovGrid, *shooterPos, *firearm, *ammo,
                    *shooterFaction, state.aimHeld, *m_rng, shotTarget))
                {
                    if (m_audio)
                        m_audio->PlaySound(m_shotSound, 0.45f);
                    fireControl->timeUntilNextShotSec += secondsPerShot;
                }
                else
                {
                    fireControl->timeUntilNextShotSec = 0.0f;
                    break;
                }
            } while (fireControl->timeUntilNextShotSec < 0.0f);
        }
    }
}