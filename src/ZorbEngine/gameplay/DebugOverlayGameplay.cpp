#include "pch.h"
#include "DebugOverlayGameplay.h"
#include "RpgDerivedStatsCalculator.h"
#include <algorithm>
#include <sstream>
#include <cstdint>
#include <cmath>
#include <iomanip>
#include <vector>

namespace Zorb::Gameplay
{
    using Zorb::Core::DebugOverlayState;
    using Zorb::Core::RunMetadata;
    using Zorb::Core::WorldTime;
    using Zorb::World::FovGrid;
    using Zorb::World::VisibilityState;
    using Zorb::ECS::Registry;
    using Zorb::ECS::EntityId;
    using Zorb::Core::RaidDiceRoll;
    using Zorb::Core::RaidModifiers;
    using Zorb::Core::RaidScenarioTier;
    using Zorb::Gameplay::RaidDiceModifierBreakdown;

    namespace
    {
        inline int ToTileCoord(float v) noexcept
        {
            // same logic as in Collision / Visibility
            return static_cast<int>(std::floor(v + 0.5f));
        }

        inline const char* ScenarioTierToString(RaidScenarioTier tier) noexcept
        {
            switch (tier)
            {
            case RaidScenarioTier::Catastrophic: return "Catastrophic";
            case RaidScenarioTier::Hard:         return "Hard";
            case RaidScenarioTier::Normal:       return "Normal";
            case RaidScenarioTier::Favorable:    return "Favorable";
            case RaidScenarioTier::Jackpot:      return "Jackpot";
            default:                             return "Unknown";
            }
        }

        inline const char* AiStateKindToString(AiStateKind state) noexcept
        {
            switch (state)
            {
            case AiStateKind::Idle:      return "Idle";
            case AiStateKind::Patrol:    return "Patrol";
            case AiStateKind::Alerted:   return "Alerted";
            case AiStateKind::Chase:     return "Chase";
            case AiStateKind::Search:    return "Search";
            case AiStateKind::Flee:      return "Flee";
            case AiStateKind::Sleeping:  return "Sleeping";
            default:                     return "Unknown";
            }
        }

        inline const char* WeaponSlotToString(WeaponSlot slot) noexcept
        {
            switch (slot)
            {
            case WeaponSlot::Melee:     return "Melee";
            case WeaponSlot::Primary:   return "Primary";
            case WeaponSlot::Secondary: return "Secondary";
            default:                    return "None";
            }
        }

        inline const char* AmmoKindToString(AmmoKind kind) noexcept
        {
            switch (kind)
            {
            case AmmoKind::NineMm_Ball:      return "NineMm_Ball";
            case AmmoKind::NineMm_AP:        return "NineMm_AP";
            case AmmoKind::FiveFiveSix_Ball: return "FiveFiveSix_Ball";
            case AmmoKind::FiveFiveSix_AP:   return "FiveFiveSix_AP";
            case AmmoKind::None:
            default:
                return "None";
            }
        }

        inline const char* FireModeToString(FireMode mode) noexcept
        {
            switch (mode)
            {
            case FireMode::Single: return "Single";
            case FireMode::Auto:   return "Auto";
            default:               return "Unknown";
            }
        }

        inline std::string FormatFloatFixed(float value, int precision = 2)
        {
            std::ostringstream oss;
            oss << std::fixed << std::setprecision(precision) << value;
            return oss.str();
        }

        inline std::string FormatEntityId(EntityId id)
        {
            std::ostringstream oss;
            oss << id.index << ":" << id.generation;
            return oss.str();
        }
    }

    void BuildGameplayDebugOverlay(DebugOverlayState& state,
        Registry& registry,
        EntityId playerId,
        const RunMetadata* runMetadata,
        const FovGrid* fov,
        const WorldTime* worldTime,
        const RaidDiceRoll* raidRoll,
        const RaidModifiers* raidMods,
        const RaidDiceModifierBreakdown* raidDiceMods,
        const RaidScenarioTier* raidScenario,
        int effectiveRaidTotal)
    {
        auto* pos = registry.GetComponent<Position>(playerId);
        auto* health = registry.GetComponent<Health>(playerId);
        auto* inventory = registry.GetComponent<Inventory>(playerId);
        auto* survival = registry.GetComponent<SurvivalStats>(playerId);

        auto* attrs = registry.GetComponent<RpgAttributes>(playerId);
        auto* prog = registry.GetComponent<RpgProgression>(playerId);
        auto* perks = registry.GetComponent<OwnedPerks>(playerId);
        auto* equippedWeapon = registry.GetComponent<EquippedWeapon>(playerId);
        auto* activeWeaponSlot = registry.GetComponent<ActiveWeaponSlot>(playerId);
        auto* combatInput = registry.GetComponent<CombatInputTelemetry>(playerId);
        auto* targeting = registry.GetComponent<TargetingTelemetry>(playerId);
        auto* ammo = registry.GetComponent<AmmoContainer>(playerId);
        auto* fireControl = registry.GetComponent<FireControlState>(playerId);
        auto* firearmStats = registry.GetComponent<FirearmStats>(playerId);

        // player
        auto& playerSection = state.AddSection("Player");

        if (health)
        {
            std::ostringstream oss;
            oss << "HP: " << health->current << "/" << health->max;
            playerSection.lines.push_back(oss.str());
        }

        if (pos)
        {
            const int tileX = ToTileCoord(pos->x);
            const int tileY = ToTileCoord(pos->y);

            std::ostringstream oss;
            oss << "Pos: (" << tileX << "," << tileY << ")";
            playerSection.lines.push_back(oss.str());
        }

        if (inventory)
        {
            std::ostringstream invLine;
            invLine << "Inventory: "
                << static_cast<int>(inventory->items.size())
                << " items";
            playerSection.lines.push_back(invLine.str());

            // carry info
            if (attrs && prog && perks)
            {
                RpgDerivedStats derived = ComputeDerivedStats(*attrs, *prog, *perks);

                const int load = static_cast<int>(inventory->items.size());
                const int cap = derived.carryCapacity;

                std::ostringstream carry;
                carry << "Carry: " << load << "/" << cap;
                if (load > cap)
                {
                    carry << " (OVER)";
                }

                playerSection.lines.push_back(carry.str());
            }
        }

        // equipped melee weapon
        if (equippedWeapon)
        {
            const char* kindStr = "Unknown";
            switch (equippedWeapon->kind)
            {
            case ItemKind::Sword: kindStr = "Sword"; break;
            case ItemKind::Axe:   kindStr = "Axe";   break;
            default: break;
            }

            std::ostringstream oss;
            oss << "Melee: " << kindStr
                << " (+" << equippedWeapon->bonusDamage
                << ", x" << equippedWeapon->damageMultiplier << ")";
            playerSection.lines.push_back(oss.str());
        }

        if (survival)
        {
            const int h = static_cast<int>(survival->hunger);
            const int t = static_cast<int>(survival->thirst);

            std::ostringstream oss;
            oss << "Survival: H=" << h
                << " T=" << t;
            playerSection.lines.push_back(oss.str());
        }

        // combat
        std::vector<std::string> combatLines;

        if (activeWeaponSlot)
        {
            std::ostringstream oss;
            oss << "Weapon: " << WeaponSlotToString(activeWeaponSlot->value);
            combatLines.push_back(oss.str());
        }

        if (combatInput)
        {
            std::ostringstream oss;
            oss << "AimHeld: " << (combatInput->aimHeld ? 1 : 0);
            combatLines.push_back(oss.str());
        }

        if (targeting)
        {
            std::ostringstream oss;
            oss << "Target: ";
            if (targeting->hasTarget && Zorb::ECS::IsValidEntityId(targeting->selectedTarget))
                oss << FormatEntityId(targeting->selectedTarget);
            else
                oss << "None";
            combatLines.push_back(oss.str());
        }

        if (fireControl)
        {
            std::ostringstream oss;
            oss << "FireMode: " << FireModeToString(fireControl->mode);
            combatLines.push_back(oss.str());
        }

        if (firearmStats)
        {
            std::ostringstream oss;
            oss << "ROF: " << FormatFloatFixed(firearmStats->rateOfFire);
            combatLines.push_back(oss.str());
        }

        if (fireControl)
        {
            const float cooldown = std::max(0.0f, fireControl->timeUntilNextShotSec);
            std::ostringstream oss;
            oss << "Cooldown: " << FormatFloatFixed(cooldown);
            combatLines.push_back(oss.str());
        }

        if (ammo)
        {
            std::ostringstream oss;
            oss << "Ammo: " << AmmoKindToString(ammo->ammoKind)
                << " " << ammo->count;
            combatLines.push_back(oss.str());
        }

        if (!combatLines.empty())
        {
            auto& combatSection = state.AddSection("Combat");
            for (const auto& line : combatLines)
            {
                combatSection.lines.push_back(line);
            }
        }


        // RPG
        if (attrs && prog && perks)
        {
            auto& rpgSection = state.AddSection("RPG");

            {
                std::ostringstream oss;
                oss << "Level: " << prog->level
                    << " XP " << prog->currentXp << "/" << prog->xpToNext
                    << " AttrPts " << prog->attributePoints
                    << " PerkPts " << prog->perkPoints;
                rpgSection.lines.push_back(oss.str());
            }

            {
                std::ostringstream oss;
                oss << "ATTR: "
                    << "STR=" << attrs->strength
                    << " DEX=" << attrs->dexterity
                    << " INT=" << attrs->intellect
                    << " CON=" << attrs->constitution
                    << " LCK=" << attrs->luck;
                rpgSection.lines.push_back(oss.str());
            }

            {
                RpgDerivedStats derived = ComputeDerivedStats(*attrs, *prog, *perks);

                const int critPct = static_cast<int>(derived.critChance * 100.0f + 0.5f);
                const int evasionPct = static_cast<int>(derived.evasionChance * 100.0f + 0.5f);

                std::ostringstream oss;
                oss << "Derived: "
                    << "Atk=" << derived.attackPower
                    << " Crit=" << critPct << "%"
                    << " Evade=" << evasionPct << "%"
                    << " Carry=" << derived.carryCapacity;
                rpgSection.lines.push_back(oss.str());
            }
        }

        // AI
        // AI state and perception flags
        EntityId aiEntity = playerId;

        auto* aiState = registry.GetComponent<AiState>(aiEntity);
        auto* aiPerception = registry.GetComponent<AiPerception>(aiEntity);
        auto* aiGroup = registry.GetComponent<AiGroupId>(aiEntity);
        auto* aiDead = registry.GetComponent<DeadTag>(aiEntity);

        if (!aiState || !aiPerception || aiDead)
        {
            // find a enemy with AI components
            aiState = nullptr;
            aiPerception = nullptr;
            aiGroup = nullptr;
            aiDead = nullptr;

            registry.ForEach<EnemyTag, AiState, AiPerception>(
                [&](EntityId id, const EnemyTag&, AiState& st, AiPerception& per)
                {
                    // already found someone in this frame
                    if (aiState)
                        return;

                    // let the dead pass
                    if (registry.GetComponent<DeadTag>(id))
                        return;

                    aiEntity = id;
                    aiState = &st;
                    aiPerception = &per;
                    aiGroup = registry.GetComponent<AiGroupId>(id);
                });
        }

        // if not find a living AI dont draw section
        if (aiState && aiPerception)
        {
            auto& aiSection = state.AddSection("AI");

            // state + time in state
            {
                std::ostringstream oss;
                oss << "State: " << AiStateKindToString(aiState->state)
                    << " (t=" << aiState->timeInState << "s)";
                aiSection.lines.push_back(oss.str());
            }

            // vision radius and seesPlayer flag
            {
                std::ostringstream oss;
                oss << "Vision: r=" << aiPerception->visionRadius
                    << " sees=" << (aiPerception->seesPlayer ? "true" : "false");
                aiSection.lines.push_back(oss.str());
            }

            // hearing radius and heardNoiseRecently flag
            {
                std::ostringstream oss;
                oss << "Hearing: r=" << aiPerception->hearingRadius
                    << " heard=" << (aiPerception->heardNoiseRecently ? "true" : "false");
                aiSection.lines.push_back(oss.str());
            }

            // last known player position
            {
                const int lastX = ToTileCoord(aiState->lastKnownPlayerX);
                const int lastY = ToTileCoord(aiState->lastKnownPlayerY);

                std::ostringstream oss;
                oss << "LastSeen: (" << lastX << "," << lastY << ")";
                aiSection.lines.push_back(oss.str());
            }

            // group identifier
            {
                std::ostringstream oss;
                oss << "Group: ";
                if (aiGroup)
                {
                    oss << aiGroup->groupId;
                }
                else
                {
                    oss << "none";
                }
                aiSection.lines.push_back(oss.str());
            }
        }

        // run section
        if (runMetadata)
        {
            auto& runSection = state.AddSection("Run");

            {
                std::ostringstream oss;
                oss << "Run: #" << runMetadata->runIndex;
                runSection.lines.push_back(oss.str());
            }
            {
                std::ostringstream oss;
                oss << "Depth: " << runMetadata->currentDepth;
                runSection.lines.push_back(oss.str());
            }
            {
                std::ostringstream oss;
                oss << "Level seed: " << runMetadata->GetCurrentLevelSeed();
                runSection.lines.push_back(oss.str());
            }
        }

        // raid dice scenario
        if (raidRoll && raidScenario)
        {
            auto& raidSection = state.AddSection("Raid");

            const int d1 = raidRoll->d1;
            const int d2 = raidRoll->d2;
            const int rawTotal = raidRoll->rawTotal;

            int charMod = 0;
            int itemMod = 0;
            int totalMods = 0;

            if (raidDiceMods)
            {
                charMod = raidDiceMods->fromCharacterPerks;
                itemMod = raidDiceMods->fromItemPerks;
                totalMods = raidDiceMods->Total();
            }
            else if (effectiveRaidTotal != 0)
            {
                totalMods = effectiveRaidTotal - rawTotal;
            }

            const int effTotal =
                (effectiveRaidTotal != 0)
                ? effectiveRaidTotal
                : (rawTotal + totalMods);

            // row 0 roll + mods + effective total
            {
                std::ostringstream oss;
                oss << "Roll: d1=" << d1
                    << " d2=" << d2
                    << " raw=" << rawTotal
                    << " mods=" << totalMods
                    << " => eff=" << effTotal;
                raidSection.lines.push_back(oss.str());
            }

            // row 1 scenario tier
            {
                std::ostringstream oss;
                oss << "Scenario: " << ScenarioTierToString(*raidScenario);
                raidSection.lines.push_back(oss.str());
            }

            // row 2 perk modifiers
            if (raidDiceMods)
            {
                std::ostringstream oss;
                oss << "Perk mods: char=" << charMod
                    << " items=" << itemMod;
                raidSection.lines.push_back(oss.str());
            }

            // rows 3 raid modifiers
            if (raidMods)
            {
                {
                    std::ostringstream oss;
                    oss << "Danger: count=" << raidMods->enemyCountMul
                        << " hp=" << raidMods->enemyHpMul
                        << " dmg=" << raidMods->enemyDamageMul;
                    raidSection.lines.push_back(oss.str());
                }
                {
                    std::ostringstream oss;
                    oss << "Loot: qty=" << raidMods->lootQuantityMul
                        << " qualityBias=" << raidMods->lootQualityBias;
                    raidSection.lines.push_back(oss.str());
                }
                {
                    std::ostringstream oss;
                    oss << "Survival: decay=" << raidMods->survivalDecayMul;
                    raidSection.lines.push_back(oss.str());
                }
            }
        }

        // FOV
        if (fov)
        {
            const int w = fov->GetWidth();
            const int h = fov->GetHeight();

            int visibleCount = 0;
            int exploredCount = 0;

            for (int y = 0; y < h; ++y)
            {
                for (int x = 0; x < w; ++x)
                {
                    auto st = fov->GetState(x, y);
                    if (st == VisibilityState::Visible)
                    {
                        ++visibleCount;
                        ++exploredCount;
                    }
                    else if (st == VisibilityState::Explored)
                    {
                        ++exploredCount;
                    }
                }
            }

            auto& fovSection = state.AddSection("FOV");
            std::ostringstream oss;
            oss << "Tiles: visible=" << visibleCount
                << " explored=" << exploredCount;
            fovSection.lines.push_back(oss.str());
        }

        // time
        if (worldTime)
        {
            auto& timeSection = state.AddSection("Time");

            const float seconds = worldTime->GetTotalSeconds();
            const int   minutes = worldTime->GetTotalMinutes();
            const int   hours = worldTime->GetTotalHours();

            {
                std::ostringstream oss;
                oss << "Seconds: " << seconds;
                timeSection.lines.push_back(oss.str());
            }
            {
                std::ostringstream oss;
                oss << "Minutes: " << minutes
                    << " Hours: " << hours;
                timeSection.lines.push_back(oss.str());
            }
        }
    }

    void FillExtractionOverlay(
        DebugOverlayState& state,
        const ExtractionMetaState& meta,
        const RaidConfig* currentRaidConfig)
    {
        // collect text strings using the helper from DebugOverlayExtraction.h
        ExtractionOverlaySummary summary;
        BuildExtractionOverlaySummary(meta, currentRaidConfig, summary);

        // meta
        if (!summary.metaLines.empty())
        {
            auto& metaSection = state.AddSection("Meta");
            for (const auto& line : summary.metaLines)
            {
                metaSection.lines.push_back(line);
            }
        }

        // loadout
        if (!summary.loadoutLines.empty())
        {
            auto& loadoutSection = state.AddSection("Loadout");
            for (const auto& line : summary.loadoutLines)
            {
                loadoutSection.lines.push_back(line);
            }
        }
    }
}