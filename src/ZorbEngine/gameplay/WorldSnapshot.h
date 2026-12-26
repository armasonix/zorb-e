#pragma once
#include <cstdint>
#include <vector>
#include "ECS/Entity.h"
#include "ECS/Registry.h"
#include "core/WorldTime.h"
#include "Components.h"

namespace Zorb::Gameplay
{
    // snapshot of player runtime state inside a raid
    struct PlayerWorldStateSnapshot
    {
        float posX = 0.0f;
        float posY = 0.0f;

        Health         health{};
        SurvivalStats  survival{};
        StatusEffects  statusEffects{};
        Diseases       diseases{};
        Inventory      inventory{};
        EquippedWeapon weapon{};
    };

    // snapshot of world time accumulator and parameters
    struct WorldTimeSnapshot
    {
        float totalSeconds = 0.0f;
        float timeScale = 1.0f;
        float maxDeltaSeconds = 3600.0f;
    };

    // snapshot of per-enemy AI state and minimal encounter data
    struct EnemyWorldAiSnapshot
    {
        float       posX = 0.0f;
        float       posY = 0.0f;

        AiStateKind state = AiStateKind::Idle;
        float       timeInState = 0.0f;
        float       lastKnownPlayerX = 0.0f;
        float       lastKnownPlayerY = 0.0f;

        float visionRadius = 0.0f;
        float hearingRadius = 0.0f;
        bool  seesPlayer = false;
        bool  heardNoiseRecently = false;
        float timeSinceLastSighting = 0.0f;

        int   patrolCurrentIndex = -1;
    };

    struct AmbushTriggerSnapshot
    {
        int  x = 0;
        int  y = 0;
        int  width = 1;
        int  height = 1;
        bool fired = false;
    };

    // aggregate raid world snapshot
    struct WorldSnapshot
    {
        PlayerWorldStateSnapshot          player{};
        WorldTimeSnapshot                 time{};
        std::vector<EnemyWorldAiSnapshot> enemies{};
        std::vector<AmbushTriggerSnapshot> ambushTriggers{};
    };

    // serialize current raid world state of single player entity into binary buffer
    // returns false if required components Position, Health are missing
    bool SaveWorldToBuffer(
        const Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId        playerEntity,
        const Zorb::Core::WorldTime& worldTime,
        std::vector<std::uint8_t>& outBuffer);

    // restore raid world state for single player entity from binary buffer
    // required components are created if missing returns false on corrupt buffer
    bool LoadWorldFromBuffer(
        Zorb::ECS::Registry& registry,
        Zorb::ECS::EntityId       playerEntity,
        Zorb::Core::WorldTime& worldTime,
        const std::vector<std::uint8_t>& buffer);
}