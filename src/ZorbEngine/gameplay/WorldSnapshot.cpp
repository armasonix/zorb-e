#include "pch.h"
#include "WorldSnapshot.h"
#include <cstring>
#include <type_traits>

namespace Zorb::Gameplay
{
    namespace
    {
        struct SnapshotHeader
        {
            std::uint32_t magic = 0x57524C44u; // 'WRLD'
            std::uint32_t version = 2;        // added AI + AmbushTrigger
        };

        template <typename T>
        void WriteScalar(std::vector<std::uint8_t>& buf, const T& value)
        {
            static_assert(std::is_trivially_copyable_v<T>, "WriteScalar requires trivially copyable type");
            const auto* p = reinterpret_cast<const std::uint8_t*>(&value);
            buf.insert(buf.end(), p, p + sizeof(T));
        }

        template <typename T>
        bool ReadScalar(const std::vector<std::uint8_t>& buf, std::size_t& offset, T& out)
        {
            static_assert(std::is_trivially_copyable_v<T>, "ReadScalar requires trivially copyable type");
            if (offset + sizeof(T) > buf.size())
                return false;

            std::memcpy(&out, buf.data() + offset, sizeof(T));
            offset += sizeof(T);
            return true;
        }

        template <typename EnumT>
        void WriteEnum(std::vector<std::uint8_t>& buf, EnumT e)
        {
            using U = std::underlying_type_t<EnumT>;
            U v = static_cast<U>(e);
            WriteScalar(buf, v);
        }

        template <typename EnumT>
        bool ReadEnum(const std::vector<std::uint8_t>& buf, std::size_t& offset, EnumT& out)
        {
            using U = std::underlying_type_t<EnumT>;
            U v{};
            if (!ReadScalar(buf, offset, v))
                return false;

            out = static_cast<EnumT>(v);
            return true;
        }

        // serialization for PlayerWorldStateSnapshot

        void SerializePlayerSnapshot(
            const PlayerWorldStateSnapshot& s,
            std::vector<std::uint8_t>& buf)
        {
            // position
            WriteScalar(buf, s.posX);
            WriteScalar(buf, s.posY);

            // health
            WriteScalar(buf, s.health.current);
            WriteScalar(buf, s.health.max);

            // survival
            WriteScalar(buf, s.survival.hunger);
            WriteScalar(buf, s.survival.thirst);
            WriteScalar(buf, s.survival.stamina);
            WriteScalar(buf, s.survival.fatigue);
            WriteScalar(buf, s.survival.temperature);

            // status effects
            std::uint32_t statusCount =
                static_cast<std::uint32_t>(s.statusEffects.active.size());
            WriteScalar(buf, statusCount);
            for (const StatusEffect& eff : s.statusEffects.active)
            {
                WriteEnum(buf, eff.kind);
                WriteScalar(buf, eff.timeLeftSeconds);
                WriteScalar(buf, eff.intensity);
            }

            // diseases
            std::uint32_t diseaseCount =
                static_cast<std::uint32_t>(s.diseases.active.size());
            WriteScalar(buf, diseaseCount);
            for (const Disease& d : s.diseases.active)
            {
                WriteEnum(buf, d.kind);
                WriteScalar(buf, d.timeSinceInfectionSeconds);
                WriteScalar(buf, d.severity);
            }

            // inventory
            std::uint32_t invCount =
                static_cast<std::uint32_t>(s.inventory.items.size());
            WriteScalar(buf, invCount);
            for (ItemKind k : s.inventory.items)
            {
                WriteEnum(buf, k);
            }

            // equipped weapon
            WriteEnum(buf, s.weapon.kind);
            WriteScalar(buf, s.weapon.bonusDamage);
            WriteScalar(buf, s.weapon.damageMultiplier);
        }

        bool DeserializePlayerSnapshot(
            const std::vector<std::uint8_t>& buf,
            std::size_t& offset,
            PlayerWorldStateSnapshot& out)
        {
            // position
            if (!ReadScalar(buf, offset, out.posX)) return false;
            if (!ReadScalar(buf, offset, out.posY)) return false;

            // health
            if (!ReadScalar(buf, offset, out.health.current)) return false;
            if (!ReadScalar(buf, offset, out.health.max))     return false;

            // survival
            if (!ReadScalar(buf, offset, out.survival.hunger))     return false;
            if (!ReadScalar(buf, offset, out.survival.thirst))     return false;
            if (!ReadScalar(buf, offset, out.survival.stamina))    return false;
            if (!ReadScalar(buf, offset, out.survival.fatigue))    return false;
            if (!ReadScalar(buf, offset, out.survival.temperature)) return false;

            ClampSurvival(out.survival);

            // status effects
            std::uint32_t statusCount = 0;
            if (!ReadScalar(buf, offset, statusCount)) return false;
            out.statusEffects.active.clear();
            out.statusEffects.active.reserve(statusCount);
            for (std::uint32_t i = 0; i < statusCount; ++i)
            {
                StatusEffect eff{};
                if (!ReadEnum(buf, offset, eff.kind))                return false;
                if (!ReadScalar(buf, offset, eff.timeLeftSeconds))   return false;
                if (!ReadScalar(buf, offset, eff.intensity))         return false;
                out.statusEffects.active.push_back(eff);
            }

            // diseases
            std::uint32_t diseaseCount = 0;
            if (!ReadScalar(buf, offset, diseaseCount)) return false;
            out.diseases.active.clear();
            out.diseases.active.reserve(diseaseCount);
            for (std::uint32_t i = 0; i < diseaseCount; ++i)
            {
                Disease d{};
                if (!ReadEnum(buf, offset, d.kind))                        return false;
                if (!ReadScalar(buf, offset, d.timeSinceInfectionSeconds)) return false;
                if (!ReadScalar(buf, offset, d.severity))                  return false;
                out.diseases.active.push_back(d);
            }

            // inventory
            std::uint32_t invCount = 0;
            if (!ReadScalar(buf, offset, invCount)) return false;
            out.inventory.items.clear();
            out.inventory.items.reserve(invCount);
            for (std::uint32_t i = 0; i < invCount; ++i)
            {
                ItemKind kind{};
                if (!ReadEnum(buf, offset, kind)) return false;
                out.inventory.items.push_back(kind);
            }

            // equipped weapon
            if (!ReadEnum(buf, offset, out.weapon.kind))            return false;
            if (!ReadScalar(buf, offset, out.weapon.bonusDamage))   return false;
            if (!ReadScalar(buf, offset, out.weapon.damageMultiplier)) return false;

            return true;
        }

        void SerializeWorldTimeSnapshot(
            const WorldTimeSnapshot& s,
            std::vector<std::uint8_t>& buf)
        {
            WriteScalar(buf, s.totalSeconds);
            WriteScalar(buf, s.timeScale);
            WriteScalar(buf, s.maxDeltaSeconds);
        }

        bool DeserializeWorldTimeSnapshot(
            const std::vector<std::uint8_t>& buf,
            std::size_t& offset,
            WorldTimeSnapshot& out)
        {
            if (!ReadScalar(buf, offset, out.totalSeconds))   return false;
            if (!ReadScalar(buf, offset, out.timeScale))      return false;
            if (!ReadScalar(buf, offset, out.maxDeltaSeconds)) return false;
            return true;
        }

        WorldTimeSnapshot MakeSnapshotFromWorldTime(const Zorb::Core::WorldTime& wt)
        {
            WorldTimeSnapshot s{};
            s.totalSeconds = wt.GetTotalSeconds();
            s.timeScale = wt.GetTimeScale();
            s.maxDeltaSeconds = wt.GetMaxDeltaSeconds();
            return s;
        }

        void ApplySnapshotToWorldTime(const WorldTimeSnapshot& s, Zorb::Core::WorldTime& wt)
        {
            wt.Reset();
            if (s.totalSeconds > 0.0f)
            {
                wt.AddSeconds(s.totalSeconds);
            }
            wt.SetMaxDeltaSeconds(s.maxDeltaSeconds);
            wt.SetTimeScale(s.timeScale);
        }

        PlayerWorldStateSnapshot MakeSnapshotFromRegistry(
            const Zorb::ECS::Registry& registry,
            Zorb::ECS::EntityId        playerEntity,
            bool& outHasRequiredComponents)
        {
            PlayerWorldStateSnapshot snap{};

            const auto* pos = registry.GetComponent<Position>(playerEntity);
            const auto* hp = registry.GetComponent<Health>(playerEntity);

            outHasRequiredComponents = (pos != nullptr) && (hp != nullptr);
            if (!outHasRequiredComponents)
            {
                return snap;
            }

            snap.posX = pos->x;
            snap.posY = pos->y;
            snap.health = *hp;

            if (const auto* surv = registry.GetComponent<SurvivalStats>(playerEntity))
            {
                snap.survival = *surv;
            }

            if (const auto* sts = registry.GetComponent<StatusEffects>(playerEntity))
            {
                snap.statusEffects = *sts;
            }

            if (const auto* dis = registry.GetComponent<Diseases>(playerEntity))
            {
                snap.diseases = *dis;
            }

            if (const auto* inv = registry.GetComponent<Inventory>(playerEntity))
            {
                snap.inventory = *inv;
            }

            if (const auto* weap = registry.GetComponent<EquippedWeapon>(playerEntity))
            {
                snap.weapon = *weap;
            }

            ClampSurvival(snap.survival);
            return snap;
        }

        void ApplySnapshotToRegistry(
            const PlayerWorldStateSnapshot& snap,
            Zorb::ECS::Registry& registry,
            Zorb::ECS::EntityId             playerEntity)
        {
            // position required
            auto* pos = registry.GetComponent<Position>(playerEntity);
            if (!pos)
            {
                pos = &registry.AddComponent<Position>(playerEntity);
            }
            pos->x = snap.posX;
            pos->y = snap.posY;

            // health required
            auto* hp = registry.GetComponent<Health>(playerEntity);
            if (!hp)
            {
                hp = &registry.AddComponent<Health>(playerEntity);
            }
            *hp = snap.health;

            // survival optional
            auto* surv = registry.GetComponent<SurvivalStats>(playerEntity);
            if (!surv)
            {
                surv = &registry.AddComponent<SurvivalStats>(playerEntity);
            }
            *surv = snap.survival;
            ClampSurvival(*surv);

            // status effects
            auto* sts = registry.GetComponent<StatusEffects>(playerEntity);
            if (!sts)
            {
                sts = &registry.AddComponent<StatusEffects>(playerEntity);
            }
            sts->active = snap.statusEffects.active;

            // diseases
            auto* dis = registry.GetComponent<Diseases>(playerEntity);
            if (!dis)
            {
                dis = &registry.AddComponent<Diseases>(playerEntity);
            }
            dis->active = snap.diseases.active;

            // inventory
            auto* inv = registry.GetComponent<Inventory>(playerEntity);
            if (!inv)
            {
                inv = &registry.AddComponent<Inventory>(playerEntity);
            }
            inv->items = snap.inventory.items;

            // equipped weapon
            auto* weap = registry.GetComponent<EquippedWeapon>(playerEntity);
            if (!weap)
            {
                weap = &registry.AddComponent<EquippedWeapon>(playerEntity);
            }
            *weap = snap.weapon;
        }

        // AI + encounter serialization
        // assumed Registry provides some kind of ForEach on components

        void SerializeAiAndEncounterState(
            const Zorb::ECS::Registry& registry,
            std::vector<std::uint8_t>& buf)
        {
            using Zorb::ECS::EntityId;
            using Zorb::ECS::Registry;

            std::vector<const AiState*>       enemyStates;
            std::vector<const AiPerception*>  enemyPerceptions;
            std::vector<const PatrolRoute*>   enemyRoutes;

            registry.ForEach<EnemyTag, AiState, AiPerception>(
                [&](EntityId id, const EnemyTag&, const AiState& state, const AiPerception& per)
                {
                    enemyStates.push_back(&state);
                    enemyPerceptions.push_back(&per);
                    const auto* route = registry.GetComponent<PatrolRoute>(id);
                    enemyRoutes.push_back(route);
                });

            const std::uint32_t enemyCount =
                static_cast<std::uint32_t>(enemyStates.size());
            WriteScalar(buf, enemyCount);

            for (std::size_t i = 0; i < enemyStates.size(); ++i)
            {
                const AiState& s = *enemyStates[i];
                const AiPerception& p = *enemyPerceptions[i];
                const PatrolRoute* route = enemyRoutes[i];

                // AiState
                WriteEnum(buf, s.state);
                WriteScalar(buf, s.timeInState);
                WriteScalar(buf, s.lastKnownPlayerX);
                WriteScalar(buf, s.lastKnownPlayerY);

                // AiPerception
                WriteScalar(buf, p.visionRadius);
                WriteScalar(buf, p.hearingRadius);
                WriteScalar(buf, p.seesPlayer);
                WriteScalar(buf, p.heardNoiseRecently);
                WriteScalar(buf, p.timeSinceLastSighting);

                // PatrolRoute.currentIndex -1 if not applicable
                std::int32_t patrolIndex = -1;
                if (route && !route->waypoints.empty())
                {
                    patrolIndex = route->currentIndex;
                }
                WriteScalar(buf, patrolIndex);
            }

            std::vector<const AmbushTrigger*> triggers;
            registry.ForEach<AmbushTrigger>(
                [&](EntityId /*id*/, const AmbushTrigger& t)
                {
                    triggers.push_back(&t);
                });

            const std::uint32_t triggerCount =
                static_cast<std::uint32_t>(triggers.size());
            WriteScalar(buf, triggerCount);

            for (const AmbushTrigger* t : triggers)
            {
                WriteScalar(buf, t->x);
                WriteScalar(buf, t->y);
                WriteScalar(buf, t->width);
                WriteScalar(buf, t->height);
                WriteScalar(buf, t->fired);
            }
        }

        bool DeserializeAiAndEncounterState(
            const std::vector<std::uint8_t>& buf,
            std::size_t& offset,
            Zorb::ECS::Registry& registry)
        {
            using Zorb::ECS::EntityId;
            using Zorb::ECS::Registry;

            std::uint32_t enemyCount = 0;
            if (!ReadScalar(buf, offset, enemyCount))
                return false;

            std::vector<AiState*>      enemyStates;
            std::vector<AiPerception*> enemyPerceptions;
            std::vector<PatrolRoute*>  enemyRoutes;

            registry.ForEach<EnemyTag, AiState, AiPerception>(
                [&](EntityId id, EnemyTag&, AiState& state, AiPerception& per)
                {
                    enemyStates.push_back(&state);
                    enemyPerceptions.push_back(&per);
                    auto* route = registry.GetComponent<PatrolRoute>(id);
                    enemyRoutes.push_back(route);
                });

            const std::size_t availableEnemies = enemyStates.size();
            const std::size_t toApply =
                static_cast<std::size_t>(std::min<std::uint32_t>(enemyCount,
                    static_cast<std::uint32_t>(availableEnemies)));

            for (std::size_t i = 0; i < static_cast<std::size_t>(enemyCount); ++i)
            {
                AiStateKind stateKind{};
                float       timeInState = 0.0f;
                float       lastX = 0.0f;
                float       lastY = 0.0f;

                float       visionRadius = 0.0f;
                float       hearingRadius = 0.0f;
                bool        sees = false;
                bool        heard = false;
                float       timeSince = 0.0f;

                std::int32_t patrolIndex = -1;

                if (!ReadEnum(buf, offset, stateKind))        return false;
                if (!ReadScalar(buf, offset, timeInState))    return false;
                if (!ReadScalar(buf, offset, lastX))          return false;
                if (!ReadScalar(buf, offset, lastY))          return false;

                if (!ReadScalar(buf, offset, visionRadius))   return false;
                if (!ReadScalar(buf, offset, hearingRadius))  return false;
                if (!ReadScalar(buf, offset, sees))           return false;
                if (!ReadScalar(buf, offset, heard))          return false;
                if (!ReadScalar(buf, offset, timeSince))      return false;

                if (!ReadScalar(buf, offset, patrolIndex))    return false;

                if (i < toApply)
                {
                    AiState* s = enemyStates[i];
                    AiPerception* p = enemyPerceptions[i];
                    PatrolRoute* route = enemyRoutes[i];

                    s->state = stateKind;
                    s->timeInState = timeInState;
                    s->lastKnownPlayerX = lastX;
                    s->lastKnownPlayerY = lastY;

                    p->visionRadius = visionRadius;
                    p->hearingRadius = hearingRadius;
                    p->seesPlayer = sees;
                    p->heardNoiseRecently = heard;
                    p->timeSinceLastSighting = timeSince;

                    if (route && !route->waypoints.empty() && patrolIndex >= 0)
                    {
                        const int count = static_cast<int>(route->waypoints.size());
                        if (patrolIndex < 0) patrolIndex = 0;
                        if (patrolIndex >= count) patrolIndex = count - 1;
                        route->currentIndex = patrolIndex;
                    }
                }
            }

            std::uint32_t triggerCount = 0;
            if (!ReadScalar(buf, offset, triggerCount))
                return false;

            std::vector<AmbushTrigger*> triggers;
            registry.ForEach<AmbushTrigger>(
                [&](EntityId /*id*/, AmbushTrigger& t)
                {
                    triggers.push_back(&t);
                });

            const std::size_t availableTriggers = triggers.size();
            const std::size_t toApplyTriggers =
                static_cast<std::size_t>(std::min<std::uint32_t>(triggerCount,
                    static_cast<std::uint32_t>(availableTriggers)));

            for (std::size_t i = 0; i < static_cast<std::size_t>(triggerCount); ++i)
            {
                int  x = 0, y = 0, w = 0, h = 0;
                bool fired = false;

                if (!ReadScalar(buf, offset, x))     return false;
                if (!ReadScalar(buf, offset, y))     return false;
                if (!ReadScalar(buf, offset, w))     return false;
                if (!ReadScalar(buf, offset, h))     return false;
                if (!ReadScalar(buf, offset, fired)) return false;

                if (i < toApplyTriggers)
                {
                    AmbushTrigger* t = triggers[i];

                    // trigger geometry to be part of layout room/corridor
                    // do not rewrite it, only restore the dynamic state
                    t->fired = fired;
                }
            }

            return true;
        }
    }

    bool SaveWorldToBuffer(
        const Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId        playerEntity,
        const Zorb::Core::WorldTime& worldTime,
        std::vector<std::uint8_t>& outBuffer)
    {
        outBuffer.clear();

        bool hasRequired = false;
        PlayerWorldStateSnapshot playerSnap =
            MakeSnapshotFromRegistry(registry, playerEntity, hasRequired);
        if (!hasRequired)
        {
            // cannot construct a valid snapshot without at least Position and Health
            return false;
        }

        WorldTimeSnapshot timeSnap = MakeSnapshotFromWorldTime(worldTime);

        SnapshotHeader header{};
        WriteScalar(outBuffer, header);

        SerializePlayerSnapshot(playerSnap, outBuffer);
        SerializeWorldTimeSnapshot(timeSnap, outBuffer);

        // AI + encounter state optional, safe no-op if no enemies / ambushes
        SerializeAiAndEncounterState(registry, outBuffer);

        return true;
    }

    bool LoadWorldFromBuffer(
        Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId       playerEntity,
        Zorb::Core::WorldTime& worldTime,
        const std::vector<std::uint8_t>& buffer)
    {
        if (buffer.size() < sizeof(SnapshotHeader))
            return false;

        std::size_t    offset = 0;
        SnapshotHeader header{};
        if (!ReadScalar(buffer, offset, header))
            return false;

        if (header.magic != 0x57524C44u)
            return false;

        if (header.version != 1u && header.version != 2u)
            return false;

        PlayerWorldStateSnapshot playerSnap{};
        if (!DeserializePlayerSnapshot(buffer, offset, playerSnap))
            return false;

        WorldTimeSnapshot timeSnap{};
        if (!DeserializeWorldTimeSnapshot(buffer, offset, timeSnap))
            return false;

        ApplySnapshotToRegistry(playerSnap, registry, playerEntity);
        ApplySnapshotToWorldTime(timeSnap, worldTime);

        if (header.version == 1u)
        {
            return true;
        }

        // try to restore AI + ambush state
        if (!DeserializeAiAndEncounterState(buffer, offset, registry))
            return false;

        return true;
    }
}