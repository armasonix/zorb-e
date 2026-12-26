#pragma once
#include <cstdint>
#include <vector>
#include <string>
#include "ECS/Entity.h"
#include "SpatialComponents.h"

namespace Zorb::Gameplay
{
    enum class CardinalDirection : std::uint8_t
    {
        Up = 0,
        Down = 1,
        Left = 2,
        Right = 3
    };

    // Player aiming direction used by directional attacks
    struct PlayerAim
    {
        CardinalDirection dir{ CardinalDirection::Down };
    };


    // selected weapon slot mode
    enum class WeaponSlot : std::uint8_t
    {
        Melee = 0,
        Primary = 1,
        Secondary = 2
    };

    struct ActiveWeaponSlot
    {
        WeaponSlot value{ WeaponSlot::Melee };
    };

    struct WeaponStance
    {
        bool aiming{ false }; // true while ALT is held
    };


    // input snapshot exposed to debug overlay
    struct CombatInputTelemetry
    {
        bool aimHeld{ false };
        bool attackHeld{ false };
    };

    // targeting snapshot exposed to debug overlay
    struct TargetingTelemetry
    {
        Zorb::ECS::EntityId selectedTarget{ Zorb::ECS::kInvalidEntityId };
        bool hasTarget{ false };
    };

    struct AttackCooldown
    {
        float timeLeftSeconds = 0.0f;
        float cooldownSeconds = 0.30f; // default melee cooldown
    };

    struct PendingNonHostileAttack
    {
        Zorb::ECS::EntityId target{};
        float timeLeftSeconds = 0.0f;
        bool active = false;
    };

    // Tags / factions / flags
    // marker component for player entity
    struct PlayerTag
    {};

    // marker component for enemy entities
    struct EnemyTag
    {};

    struct BossTag
    {};

    struct CritFlash
    {
        int pulses = 0;
    };

    struct ExitTag
    {};

    enum class FactionType
    {
        Neutral,
        Player,
        Enemy
    };

    struct Faction
    {
        FactionType value = FactionType::Neutral;
    };


    using NpcId = int;
    using DialogueGraphId = int;

    enum class NpcDomain : std::uint8_t
    {
        Hub = 0,
        Raid = 1
    };

    enum class NpcRoleFlags : std::uint8_t
    {
        None = 0,
        Trader = 1 << 0,
        QuestGiver = 1 << 1,
        QuestTurnIn = 1 << 2
    };

    inline constexpr NpcRoleFlags operator|(NpcRoleFlags a, NpcRoleFlags b) noexcept
    {
        return static_cast<NpcRoleFlags>(
            static_cast<std::uint8_t>(a) | static_cast<std::uint8_t>(b));
    }

    inline constexpr NpcRoleFlags operator&(NpcRoleFlags a, NpcRoleFlags b) noexcept
    {
        return static_cast<NpcRoleFlags>(
            static_cast<std::uint8_t>(a) & static_cast<std::uint8_t>(b));
    }

    inline constexpr bool HasNpcRole(NpcRoleFlags flags, NpcRoleFlags role) noexcept
    {
        return (flags & role) != NpcRoleFlags::None;
    }

    // marker component entity is an NPC
    struct NpcTag
    {};

    // marker component entity must not be targeted by hostile AI/combat systems
    struct NonHostileTag
    {};

    inline constexpr std::uint8_t ToNpcRoleFlagsValue(NpcRoleFlags flags) noexcept
    {
        return static_cast<std::uint8_t>(flags);
    }

    inline constexpr NpcRoleFlags ToNpcRoleFlags(std::uint8_t flags) noexcept
    {
        return static_cast<NpcRoleFlags>(flags);
    }

    inline constexpr bool HasNpcRole(std::uint8_t flags, NpcRoleFlags role) noexcept
    {
        return HasNpcRole(ToNpcRoleFlags(flags), role);
    }

    struct NpcIdentity
    {
        NpcId id{ 0 };
        std::string displayName{};
        NpcDomain domain{ NpcDomain::Hub };
        std::uint8_t roleFlags{ ToNpcRoleFlagsValue(NpcRoleFlags::None) };
        DialogueGraphId dialogueGraphId{ 0 };
    };

    // basic interaction radius in tiles
    struct Interactable
    {
        float radiusTiles{ 1.0f };
    };

    inline void SetNpcDisplayName(NpcIdentity& npc, const char* name) noexcept
    {
        npc.displayName = name ? name : "";
    }

    inline const char* GetNpcDisplayName(const NpcIdentity& npc) noexcept
    {
        return npc.displayName.c_str();
    }

    // Combat / HP 

    struct Health
    {
        int current = 0;
        int max = 0;

        Health() = default;

        Health(int currentValue, int maxValue)
        {
            if (maxValue < 0)
                maxValue = 0;

            max = maxValue;

            if (currentValue < 0)
                current = 0;
            else if (currentValue > max)
                current = max;
            else
                current = currentValue;
        }
    };

    struct Damage
    {
        int amount = 0;

        explicit Damage(int value = 0)
            : amount(value)
        {}
    };

    struct DamageRequest
    {
        int amount = 0;
        Zorb::ECS::EntityId source{};
        Zorb::ECS::EntityId target{};
    };

    struct Projectile
    {
        float vx = 0.0f;
        float vy = 0.0f;
        int damage = 0;
        Zorb::ECS::EntityId owner{};
        float rangeLeft = 0.0f;
        bool explosive = false;
    };

    inline void ApplyDamage(Health& h, int amount)
    {
        if (amount <= 0 || h.max <= 0)
            return;

        h.current -= amount;
        if (h.current < 0)
            h.current = 0;
    }

    struct DeadTag
    {};

    // Items / inventory

    enum class ItemKind
    {
        None,
        HealthPotion,
        Sword,      // sword: +2 damage
        Axe,        // axe: x2 damage multiplier
        AK47,       // firearm primary
        Colt1911,   // firearm secondary
        // survival
        FoodRation,
        WaterBottle,
        Bandage,
        Antidote,
        Ammo_9mm,
        DoorKey,
        Pockets_Default,   // pockets virtual kind
        ChestRig_Small,
        ChestRig_Medium,
        ChestRig_Large,
        Backpack_3x3,
        Backpack_5x5,
        Backpack_7x7,
        ExitKey,
        Artifact,
        ArmorHelmet,
        ArmorVest,
        ArmorGloves,
        ArmorPants,
        ArmorBoots
    };

    struct Item
    {
        ItemKind kind = ItemKind::None;
    };

    // marker component item lying on the ground
    struct GroundItemTag
    {};

    // inventory list of collected item
    struct Inventory
    {
        std::vector<ItemKind> items;
    };

    struct EquippedWeapon
    {
        ItemKind kind = ItemKind::HealthPotion; // value is not critical
        int      bonusDamage = 0;               // additional damage
        float    damageMultiplier = 1.0f;       // multiplier for damage
    };

    // Firearms / ammo

    // ammo kind encodes variant
    enum class AmmoKind : std::uint8_t
    {
        None = 0,

        // 9x19mm
        NineMm_Ball,
        NineMm_AP,

        FiveFiveSix_Ball,
        FiveFiveSix_AP
    };

    struct AmmoDefinition
    {
        int damage = 0;
    };

    inline AmmoDefinition GetAmmoDefinition(AmmoKind kind) noexcept
    {
        switch (kind)
        {
        case AmmoKind::NineMm_Ball:       return AmmoDefinition{ 3 };
        case AmmoKind::NineMm_AP:         return AmmoDefinition{ 5 };
        case AmmoKind::FiveFiveSix_Ball:  return AmmoDefinition{ 6 };
        case AmmoKind::FiveFiveSix_AP:    return AmmoDefinition{ 8 };
        case AmmoKind::None:
        default:
            return AmmoDefinition{ 0 };
        }
    }

    inline int GetAmmoDamage(AmmoKind kind) noexcept
    {
        return GetAmmoDefinition(kind).damage;
    }

    // minimal magazine / ammo container model
    // later: capacity, reload, partial stacks  TODO
    struct AmmoContainer
    {
        AmmoKind ammoKind{ AmmoKind::None };
        int      count{ 0 };
    };

    // helper shooting is blocked when ammoCount == 0
    inline bool CanShoot(const AmmoContainer& mag) noexcept
    {
        if (mag.ammoKind == AmmoKind::None)
            return false;

        return mag.count > 0;
    }

    // consumes ammo returns false if not enough ammo
    inline bool TryConsumeAmmo(AmmoContainer& mag, int amount = 1) noexcept
    {
        if (amount <= 0)
            return true;

        if (mag.ammoKind == AmmoKind::None)
            return false;

        if (mag.count < amount)
            return false;

        mag.count -= amount;
        return true;
    }

    // firearm stats weapon defines range/ROF/modes/accuracy
    struct FirearmStats
    {
        float maxRangeTiles = 0.0f;
        float rateOfFire = 0.0f;    // shots/sec
        bool  supportsAuto = false;

        float spreadHip = 0.0f;
        float spreadAim = 0.0f;
    };

    enum class FireMode
    {
        Single,
        Auto
    };

    struct FireControlState
    {
        float timeUntilNextShotSec = 0.0f;
        FireMode mode = FireMode::Single;
    };

    // Survival vital stats

    struct SurvivalStats
    {
        // 0 = no hunger, 100 = starving
        float hunger = 0.0f;
        // 0 = fully hydrated, 100 = dehydrated
        float thirst = 0.0f;
        // 0 = fully exhausted, 100 = full stamina
        float stamina = 0.0f;
        float fatigue = 0.0f;
        float temperature = 0.0f;
    };

    inline void ClampSurvival(SurvivalStats& s) noexcept
    {
        auto clamp = [](float v) noexcept -> float
            {
                if (v < 0.0f)   return 0.0f;
                if (v > 100.0f) return 100.0f;
                return v;
            };

        s.hunger = clamp(s.hunger);
        s.thirst = clamp(s.thirst);
        s.stamina = clamp(s.stamina);
        s.fatigue = clamp(s.fatigue);
        s.temperature = clamp(s.temperature);
    }

    inline bool IsStarving(const SurvivalStats& s,
        float threshold = 80.0f) noexcept
    {
        return s.hunger >= threshold;
    }

    inline bool IsDehydrated(const SurvivalStats& s,
        float threshold = 80.0f) noexcept
    {
        return s.thirst >= threshold;
    }

    inline bool IsExhausted(const SurvivalStats& s,
        float threshold = 20.0f) noexcept
    {
        return s.stamina <= threshold;
    }


    enum class StatusEffectKind
    {
        Poison,
        Bleeding
    };

    struct StatusEffect
    {
        // default to Poison
        StatusEffectKind kind = StatusEffectKind::Poison;

        // remaining effect duration in seconds
        float timeLeftSeconds = 0.0f;

        // scalar for effect strength; 1.0f = base intensity
        float intensity = 1.0f;
    };

    struct StatusEffects
    {
        // active status effects on an entity
        std::vector<StatusEffect> active;
    };


    enum class DiseaseKind
    {
        Infection = 0,
        Fever = 1,
        Parasite = 2
    };

    struct Disease
    {
        DiseaseKind kind = DiseaseKind::Infection;

        float timeSinceInfectionSeconds = 0.0f;

        // generic severity scalar [0..1]
        float severity = 0.0f;
    };

    struct Diseases
    {
        // active diseases on an entity
        std::vector<Disease> active;
    };

    inline bool AddDiseaseIfMissing(Diseases& diseases, DiseaseKind kind, float severity) noexcept
    {
        for (const Disease& disease : diseases.active)
        {
            if (disease.kind == kind)
                return false;
        }
        Disease added{};
        added.kind = kind;
        added.severity = severity;
        diseases.active.push_back(added);
        return true;
    }

    // RPG components

    struct RpgAttributes
    {
        int strength = 5; // STR physical damage, carry
        int dexterity = 5; // DEX accuracy, evasion, crit
        int intellect = 5; // INT XP bonus
        int constitution = 5; // CON stamina / carry
        int luck = 5; // LUCK crits/evasion, RNG flavour

        // clamp all attributes to [1, 20].
        void Clamp() noexcept
        {
            auto clampAttr = [](int v) noexcept -> int
                {
                    if (v < 1)  return 1;
                    if (v > 20) return 20;
                    return v;
                };

            strength = clampAttr(strength);
            dexterity = clampAttr(dexterity);
            intellect = clampAttr(intellect);
            constitution = clampAttr(constitution);
            luck = clampAttr(luck);
        }
    };

    struct RpgProgression
    {
        int level = 1;  // >= 1
        int currentXp = 0;  // >= 0
        int xpToNext = 40; // > 0, see ComputeXpToNext
        int attributePoints = 0;  // >= 0
        int perkPoints = 0;  // >= 0

        // XP to next level: xpToNext(level) = 40 + (level - 1) * 10.
        static int ComputeXpToNext(int level) noexcept
        {
            if (level < 1)
                level = 1;

            const int base = 40;
            const int step = 10;
            return base + (level - 1) * step;
        }

        // normalize progression state
        // clamps level >= 1
        // clamps XP and points to >= 0
        // ensures xpToNext > 0, recomputing if needed
        void Normalize() noexcept
        {
            if (level < 1)
                level = 1;

            if (currentXp < 0)
                currentXp = 0;

            if (attributePoints < 0)
                attributePoints = 0;

            if (perkPoints < 0)
                perkPoints = 0;

            if (xpToNext <= 0)
            {
                xpToNext = ComputeXpToNext(level);
            }
        }
    };

    struct RpgDerivedStats
    {
        int   attackPower = 0;    // base attack value
        float critChance = 0.0f; // 0..1
        float critMultiplier = 1.5f; // >= 1.0
        float evasionChance = 0.0f; // 0..1
        int   carryCapacity = 0;    // max items / slots
    };

    enum class PerkId
    {
        StrongBack,       // increases carry capacity
        BrutalStrikes,    // increases damage
        QuickReflexes,    // increases evasion
        DeadlyPrecision   // increases crit chance & crit damage
    };

    // component storing which perks the entity has unlocked
    struct OwnedPerks
    {
        std::vector<PerkId> unlocked;

        bool HasPerk(PerkId id) const noexcept
        {
            for (PerkId p : unlocked)
            {
                if (p == id)
                    return true;
            }
            return false;
        }

        // adds perk if not present returns true if newly added
        bool AddPerk(PerkId id)
        {
            if (HasPerk(id))
                return false;

            unlocked.push_back(id);
            return true;
        }
    };

    // Spawn points categories
    // category of spawn point used during level setup
    enum class SpawnCategory
    {
        Player,  // entry point for current run
        Enemy,   // enemy spawn tiered by min/max tier
        Loot,    // items / chests / pickups
        Exit     // extraction / next-level exit
    };

    // rough tier for enemy spawns for balancing
    enum class EnemySpawnTier
    {
        Easy = 0,
        Normal = 1,
        Hard = 2,
        Elite = 3,
        Boss = 4
    };

    // spawn point description during level generation
    struct SpawnPoint
    {
        // absolute tile coordinates in the dungeon TileMap
        int x = 0;
        int y = 0;

        // optional linkage to dungeon room id -1 = not associated with a room
        int roomId = -1;

        SpawnCategory category = SpawnCategory::Player;

        // tier range for enemies
        EnemySpawnTier minTier = EnemySpawnTier::Easy;
        EnemySpawnTier maxTier = EnemySpawnTier::Easy;

        bool operator==(const SpawnPoint& other) const = default;
    };

    // Lights / FOV FX
    // point light component used for light emitters
    // kept no color, render layer can decide how to color lights
    struct PointLight
    {
        int   radius = 0;        // radius in tiles
        float intensity = 1.0f;  // relative intensity 0-1
        bool  enabled = true;
    };

    // AI Components
    // high-level AI state for an enemy.
    enum class AiStateKind
    {
        Idle,      // standing
        Patrol,    // following a predefined patrol route
        Alerted,   // heard or sensed player
        Chase,     // directly chasing the player
        Search,    // searching around the last known player position
        Flee,      // trying to increase distance from the player
        Sleeping   // inactive until ambush trigger fires
    };

    // per-entity AI state data stores current state, time spent and last known player position
    struct AiState
    {
        AiStateKind state{ AiStateKind::Idle };

        // seconds spent in the current state
        float timeInState{ 0.0f };

        // last known player position in tile coordinates
        float lastKnownPlayerX{ 0.0f };
        float lastKnownPlayerY{ 0.0f };
    };

    // ai perception parameters and runtime flags
    // vision hearing are implemented in AiPerceptionSystem
    struct AiPerception
    {
        // vision radius in tiles or world units
        float visionRadius{ 6.0f };

        // hearing radius for noise events
        float hearingRadius{ 6.0f };

        // runtime flags updated by perception systems
        bool  seesPlayer{ false };
        bool  heardNoiseRecently{ false };

        // seconds since player was last seen used for Search Alert decay
        float timeSinceLastSighting{ 0.0f };
    };

    struct RangedAttack
    {
        float rangeTiles = 8.0f;
        float cooldownSeconds = 1.2f;
        float timeUntilShot = 0.0f;
        int damage = 2;
        int burstSize = 1;
        int burstLeft = 0;
        float burstGapSeconds = 0.18f;
        float ultTimeLeft = 8.0f;
    };

    // simple group identifier for group aggression
    // enemies with the same groupId can wake each other up or escalate together
    struct AiGroupId
    {
        int groupId{ 0 };
    };

    // single patrol waypoint in tile or world coordinates.
    struct PatrolWaypoint
    {
        int x{ 0 };
        int y{ 0 };
    };

    // holds a list of waypoints and the index of the current target waypoint
    struct PatrolRoute
    {
        std::vector<PatrolWaypoint> waypoints;

        // index into waypoints must be kept in range by systems
        int  currentIndex{ 0 };

        // if true, wrap around when reaching the last waypoint
        bool loop{ true };
    };


    // rectangular trigger volume for ambush encounters
    // defined in tile coordinates, anchored at x, y coords
    // when player enters this area or strong noise inside
    // AmbushEncounterSystem wakes associated Sleeping enemies
    struct AmbushTrigger
    {
        int  x{ 0 };       // left tile coords
        int  y{ 0 };       // top tile coords
        int  width{ 1 };   // width in tiles (>= 1)
        int  height{ 1 };  // height in tiles (>= 1)
        bool fired{ false }; // true after the ambush has been activated once
    };
}