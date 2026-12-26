#include "pch.h"
#include <SDL.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <memory>
#include <queue>
#include <string>
#include "DemoRaidLogging.h"
#include "RaidSession.h"
#include "core/Logger.h"
#include "ECS/Registry.h"
#include "ECS/System.h"
#include "Gameplay/PlayerControlSystem.h"
#include "Gameplay/CollisionSystem.h"
#include "Gameplay/ChasePlayerSystem.h"
#include "Gameplay/PlayerAttackSystem.h"
#include "Gameplay/EnemyAttackSystem.h"
#include "Gameplay/EnemyRangedAttackSystem.h"
#include "Gameplay/PlayerHudSystem.h"
#include "Gameplay/DamageSystem.h"
#include "Gameplay/DeathSystem.h"
#include "Gameplay/DiseaseSystem.h"
#include "Gameplay/EnemyPrefab.h"
#include "Gameplay/GameFlowSystem.h"
#include "Gameplay/PickupSystem.h"
#include "Gameplay/LocomotionSystem.h"
#include "Gameplay/WeaponEquipSystem.h"
#include "Gameplay/ConsumableSystem.h"
#include "Gameplay/FirearmShootSystem.h"
#include "Gameplay/ProjectileSystem.h"
#include "Gameplay/HubCommerce.h"
#include "Gameplay/GroundItemPrefab.h"
#include "Gameplay/SurvivalDecaySystem.h"
#include "Gameplay/VisibilitySystem.h"
#include "Gameplay/DebugOverlayGameplay.h"
#include "Gameplay/RpgExperienceSystem.h"
#include "Gameplay/EncounterSpawner.h"
#include "Gameplay/AiPerceptionSystem.h"
#include "Gameplay/AiStateMachineSystem.h"
#include "Gameplay/AiPatrolSystem.h"
#include "Gameplay/AiGroupCoordinationSystem.h"
#include "Gameplay/AmbushEncounterSystem.h"
#include "Gameplay/LevelExitSystem.h"
#include "Gameplay/LevelProgression.h"
#include "Gameplay/StatusEffectSystem.h"
#include "Gameplay/NoiseModel.h"
#include "Gameplay/HubRest.h"
#include "Core/FpsCounter.h"
#include "World/TileMap.h"
#include "World/FovGrid.h"
#include "World/LightLevelGrid.h"
#include "World/DungeonGenerator.h"
#include "Render/TileMapRenderer.h"
#include "Render/Camera2D.h"
#include "Render/EntitySpriteRenderer.h"
#include "Gameplay/SpriteAppearanceSetup.h"

using namespace Zorb;
using namespace Zorb::ECS;
using namespace Zorb::Gameplay;
using namespace Zorb::World;
using namespace Zorb::Render;
using namespace Zorb::Input;
using namespace Zorb::Audio;
using Zorb::Core::FpsCounter;
using Zorb::Core::RunMetadata;
using Zorb::Core::WorldTime;
using Zorb::Core::DebugOverlayState;
using Zorb::Gameplay::NoiseEvent;
using Zorb::Gameplay::NoiseBuffer;
using Zorb::Gameplay::MakeFootstepNoise;
using Zorb::Core::DebugOverlaySection;

namespace
{
    struct SealedDoor
    {
        std::vector<std::pair<int, int>> tiles;
        bool finalDoor = false;
    };

    float ComputeDeltaSecondsLocal(std::uint64_t& lastTicks)
    {
        std::uint64_t now = SDL_GetTicks64();
        float dt = (now - lastTicks) / 1000.0f;
        lastTicks = now;
        if (dt > 0.1f) dt = 0.1f;
        return dt;
    }

    bool ContainerHasKind(const ContainerInstance& container, ItemKind kind)
    {
        for (const auto& item : container.items)
        {
            if (item.kind == kind)
                return true;
        }
        return false;
    }

    bool TakeOneOfKind(ContainerInstance& container, ItemKind kind)
    {
        for (std::size_t i = 0; i < container.items.size(); ++i)
        {
            if (container.items[i].kind != kind)
                continue;
            container.items.erase(container.items.begin() + static_cast<std::ptrdiff_t>(i));
            const int width = container.grid.width;
            const int height = container.grid.height;
            const std::vector<JigsawItemInstance> kept = container.items;
            if (width > 0 && height > 0)
                container.grid = MakeJigsawGrid(width, height);
            container.items.clear();
            for (JigsawItemInstance inst : kept)
            {
                int x = 0;
                int y = 0;
                if (!FindFreeSpot(container.grid, inst, x, y))
                    continue;
                container.items.push_back(inst);
                const int index = static_cast<int>(container.items.size()) - 1;
                if (!Place(container.grid, container.items, index, x, y))
                    container.items.pop_back();
            }
            return true;
        }
        return false;
    }

    bool ApplyCarriedItem(Registry& registry, EntityId player, ItemKind kind)
    {
        auto* health = registry.GetComponent<Health>(player);
        auto* survival = registry.GetComponent<SurvivalStats>(player);
        auto* effects = registry.GetComponent<StatusEffects>(player);
        auto* diseases = registry.GetComponent<Diseases>(player);

        if (kind == ItemKind::FoodRation && survival)
        {
            survival->hunger = std::max(0.0f, survival->hunger - 40.0f);
            return true;
        }
        if (kind == ItemKind::WaterBottle && survival)
        {
            const float thirstBefore = survival->thirst;
            survival->thirst = std::max(0.0f, survival->thirst - 40.0f);
            if (diseases && thirstBefore >= 60.0f)
                AddDiseaseIfMissing(*diseases, DiseaseKind::Fever, 0.2f);
            return true;
        }
        if (kind == ItemKind::HealthPotion && health && health->current < health->max)
        {
            health->current = std::min(health->max, health->current + 25);
            return true;
        }
        if (kind == ItemKind::Bandage && effects)
        {
            auto& active = effects->active;
            active.erase(std::remove_if(active.begin(), active.end(),
                [](const StatusEffect& effect) { return effect.kind == StatusEffectKind::Bleeding; }),
                active.end());
            return true;
        }
        if (kind == ItemKind::Antidote)
        {
            if (effects)
            {
                auto& active = effects->active;
                active.erase(std::remove_if(active.begin(), active.end(),
                    [](const StatusEffect& effect) { return effect.kind == StatusEffectKind::Poison; }),
                    active.end());
            }
            if (diseases)
                diseases->active.clear();
            return true;
        }
        return false;
    }

    const char* DiseaseBannerText(DiseaseKind kind) noexcept
    {
        switch (kind)
        {
        case DiseaseKind::Infection: return "INFECTION";
        case DiseaseKind::Fever: return "FEVER";
        case DiseaseKind::Parasite: return "PARASITE";
        }
        return "DISEASE";
    }
}

Zorb::Gameplay::RaidOutcome Zorb::Demo::RunRaidSession(
    Zorb::Platform::IWindow& window,
    int                                      windowWidth,
    int                                      windowHeight,
    SDL2RenderBackend& renderBackend,
    SDLAudioBackend& audioBackend,
    IInputSource& inputSource,
    DebugOverlayState& debugOverlayState,
    DebugOverlayRenderer& debugOverlayRenderer,
    bool& quitApplication,
    ExtractionMetaState& extractionMeta,
    RaidConfig& raidConfig,
    RunMetadata& runMetadata,
    WorldTime& worldTime,
    const Zorb::Core::RaidDiceRoll& raidRoll,
    const RaidDiceModifierBreakdown& diceMods,
    int                                      effectiveTotal,
    Zorb::Core::RaidScenarioTier             scenarioTier,
    Zorb::Core::RaidModifiers                raidMods,
    RpgAttributes& rpgStateAttrs,
    RpgProgression& rpgStateProg,
    OwnedPerks& rpgStatePerks,
    Health& hubHealth,
    StatusEffects& hubStatus,
    bool& hubHealthInitialized,
    StashTransferResult& outTransfer)

{
    const SoundId kPlayerHitSound{ 1 };
    const SoundId kEnemyHitSound{ 2 };
    const SoundId kPlayerDeathSound{ 3 };

    const int   baseEnemyHp = 5;
    const int   baseEnemyCount = 8;
    const int   maxEnemyCount = 24;
    const int   baseEnemyDamage = 1;
    const float baseHungerPerSec = 0.5f;
    const float baseThirstPerSec = 0.7f;
    const float baseStaminaDecayPerSec = 0.1f;

    auto RoundPositive = [](float v) -> int
        {
            if (v <= 0.0f) return 0;
            return static_cast<int>(v + 0.5f);
        };

    int enemyCountTarget = RoundPositive(baseEnemyCount * raidMods.enemyCountMul);
    if (enemyCountTarget < 1) enemyCountTarget = 1;
    if (enemyCountTarget > maxEnemyCount) enemyCountTarget = maxEnemyCount;

    int enemyHp = RoundPositive(static_cast<float>(baseEnemyHp) * raidMods.enemyHpMul);
    if (enemyHp < 1) enemyHp = 1;

    int enemyDamage = RoundPositive(static_cast<float>(baseEnemyDamage) * raidMods.enemyDamageMul);
    if (enemyDamage < 1) enemyDamage = 1;

    const float hungerPerSec = baseHungerPerSec * raidMods.survivalDecayMul;
    const float thirstPerSec = baseThirstPerSec * raidMods.survivalDecayMul;
    const float staminaDecayPerSec = baseStaminaDecayPerSec * raidMods.survivalDecayMul;

    DungeonRoutingParams routingParams{};

    if (raidConfig.mission.name != nullptr)
    {
        routingParams = GetDungeonRoutingParams(raidConfig.mission);
    }
    else
    {
        routingParams.mapWidth = 40;
        routingParams.mapHeight = 24;
    }

    const int mapWidth = routingParams.mapWidth;
    const int mapHeight = routingParams.mapHeight;

    DungeonGeneratorConfig dungeonCfg{};
    dungeonCfg.minRooms = routingParams.minRooms;
    dungeonCfg.maxRooms = routingParams.maxRooms;
    dungeonCfg.minRoomSize = routingParams.minRoomSize;
    dungeonCfg.maxRoomSize = routingParams.maxRoomSize;
    DungeonGenerator       dungeonGen(dungeonCfg);

    const std::uint32_t levelSeed = MixMissionLevelSeed(
        runMetadata.GetCurrentLevelSeed(),
        raidConfig.mission.id);

    std::unique_ptr<DungeonLayout> layoutHolder;
    try
    {
        layoutHolder = std::make_unique<DungeonLayout>(
            dungeonGen.Generate(mapWidth, mapHeight, levelSeed));
    }
    catch (const std::exception& ex)
    {
        Zorb::Core::ReportCritical(
            std::string("Dungeon generation failed: ") + ex.what()
            + "; aborting raid to hub");
        RaidOutcome aborted{};
        aborted.type = RaidOutcomeType::Aborted;
        return aborted;
    }
    DungeonLayout& layout = *layoutHolder;

    TileMap tileMap = BuildTileMapFromLayout(layout);
    FovGrid      fovGrid(mapWidth, mapHeight);
    LightLevelGrid lightGrid(mapWidth, mapHeight);

    using Zorb::World::LightLevel;
    using Zorb::World::Room;
    using Zorb::World::RoomType;
    using Zorb::World::TileType;

    const auto& rooms = layout.GetRooms();
    std::vector<SealedDoor> doorGroups;
    auto sealRoom = [&](const Room& room, bool finalDoor) -> bool
        {
            std::vector<std::pair<int, int>> group;
            auto sealMouth = [&](int x, int y)
                {
                    if (!tileMap.IsInBounds(x, y) || !tileMap.IsWalkable(x, y))
                        return;
                    const bool inside =
                        x >= room.x && x < room.x + room.width
                        && y >= room.y && y < room.y + room.height;
                    if (inside)
                        return;
                    tileMap.SetTile(x, y, TileType::Door, false);
                    group.push_back({ x, y });
                };
            for (int x = room.x - 1; x <= room.x + room.width; ++x)
            {
                sealMouth(x, room.y - 1);
                sealMouth(x, room.y + room.height);
            }
            for (int y = room.y; y < room.y + room.height; ++y)
            {
                sealMouth(room.x - 1, y);
                sealMouth(room.x + room.width, y);
            }
            if (group.empty())
                return false;
            SealedDoor door;
            door.tiles = std::move(group);
            door.finalDoor = finalDoor;
            doorGroups.push_back(std::move(door));
            return true;
        };
    for (std::size_t roomIndex = 0; roomIndex < rooms.size(); ++roomIndex)
    {
        if (rooms[roomIndex].type != RoomType::Exit)
            continue;
        sealRoom(rooms[roomIndex], true);
    }
    int extraDoors = 0;
    for (std::size_t roomIndex = 0; roomIndex < rooms.size(); ++roomIndex)
    {
        if (rooms[roomIndex].type == RoomType::Start || rooms[roomIndex].type == RoomType::Exit)
            continue;
        if (extraDoors >= 3)
            break;
        if (sealRoom(rooms[roomIndex], false))
            ++extraDoors;
    }

    for (int y = 0; y < mapHeight; ++y)
    {
        for (int x = 0; x < mapWidth; ++x)
        {
            if (!tileMap.IsInBounds(x, y))
                continue;

            const auto& tile = tileMap.GetTile(x, y);
            if (tile.type != TileType::Wall)
            {
                lightGrid.SetLevel(x, y, LightLevel::Bright);
            }
        }
    }

    for (const Room& room : rooms)
    {
        LightLevel levelForRoom = LightLevel::Bright;

        if (room.type == RoomType::Start)
        {
            levelForRoom = LightLevel::Dark;   // start - dark
        }
        else if (room.type == RoomType::Special)
        {
            levelForRoom = LightLevel::Dim;    // dimmed
        }

        const int roomMinX = room.x;
        const int roomMaxX = room.x + room.width;
        const int roomMinY = room.y;
        const int roomMaxY = room.y + room.height;

        for (int y = roomMinY; y < roomMaxY; ++y)
        {
            for (int x = roomMinX; x < roomMaxX; ++x)
            {
                if (!tileMap.IsInBounds(x, y))
                    continue;

                const auto& tile = tileMap.GetTile(x, y);
                if (tile.type != TileType::Wall)
                {
                    lightGrid.SetLevel(x, y, levelForRoom);
                }
            }
        }
    }

    const Room* startRoom = nullptr;
    const Room* exitRoom = nullptr;

    for (const Room& room : rooms)
    {
        if (room.type == RoomType::Start && !startRoom)
            startRoom = &room;
        if (room.type == RoomType::Exit && !exitRoom)
            exitRoom = &room;
    }

    if (!startRoom && !rooms.empty())
        startRoom = &rooms.front();
    if (!exitRoom && rooms.size() >= 2)
        exitRoom = &rooms.back();
    else if (!exitRoom && !rooms.empty())
        exitRoom = &rooms.front();

    float playerStartX = static_cast<float>(mapWidth) / 2.0f;
    float playerStartY = static_cast<float>(mapHeight) / 2.0f;
    if (startRoom)
    {
        playerStartX = static_cast<float>(startRoom->x + startRoom->width / 2);
        playerStartY = static_cast<float>(startRoom->y + startRoom->height / 2);
    }

    float exitTileX = 0.0f;
    float exitTileY = 0.0f;
    if (exitRoom)
    {
        exitTileX = static_cast<float>(exitRoom->x + exitRoom->width / 2);
        exitTileY = static_cast<float>(exitRoom->y + exitRoom->height / 2);
    }

    LevelProgressionState progressionState{};
    progressionState.currentDepth = runMetadata.currentDepth;

    Registry        registry;
    SystemScheduler scheduler;

    scheduler.ReserveSystems(15);

    EntityId player = registry.CreateEntity();

    registry.AddComponent<Position>(player, Position{ playerStartX, playerStartY });
    registry.AddComponent<SpriteAppearance>(player, AppearanceForPlayer(playerStartY));
    registry.AddComponent<Velocity>(player, Velocity{ 0.0f, 0.0f });
    registry.AddComponent<PlayerTag>(player, PlayerTag{});
    registry.AddComponent<Faction>(player, Faction{ FactionType::Player });
    Health initialHealth{ 100, 100 };
    if (hubHealthInitialized)
    {
        initialHealth = hubHealth;
    }
    registry.AddComponent<Health>(player, initialHealth);
    registry.AddComponent<Diseases>(player, Diseases{});
    registry.AddComponent<Inventory>(player, Inventory{});
    registry.AddComponent<SurvivalStats>(player, SurvivalStats{});
    registry.AddComponent<StatusEffects>(player, hubStatus);
    registry.AddComponent<ActiveWeaponSlot>(player, ActiveWeaponSlot{ WeaponSlot::Primary });
    registry.AddComponent<CombatInputTelemetry>(player, CombatInputTelemetry{});
    registry.AddComponent<TargetingTelemetry>(player, TargetingTelemetry{});

    if (!registry.GetComponent<Health>(player) || !registry.GetComponent<Position>(player))
    {
        Zorb::Core::ReportCritical(
            "player entity missing Health/Position after spawn; aborting raid to hub");
        RaidOutcome aborted{};
        aborted.type = RaidOutcomeType::Aborted;
        return aborted;
    }

    FireControlState fireControl{};
    fireControl.timeUntilNextShotSec = 0.0f;
    fireControl.mode = FireMode::Single;
    registry.AddComponent<FireControlState>(player, fireControl);

    FirearmStats firearmStats{};
    firearmStats.maxRangeTiles = 8.0f;
    firearmStats.rateOfFire = 6.0f;
    firearmStats.supportsAuto = true;
    firearmStats.spreadHip = 0.25f;
    firearmStats.spreadAim = 0.05f;
    registry.AddComponent<FirearmStats>(player, firearmStats);

    registry.AddComponent<AmmoContainer>(player, AmmoContainer{ AmmoKind::NineMm_Ball, 30 });

    registry.AddComponent<RpgAttributes>(player, rpgStateAttrs);
    registry.AddComponent<RpgProgression>(player, rpgStateProg);
    registry.AddComponent<OwnedPerks>(player, rpgStatePerks);
    registry.AddComponent<RpgDerivedStats>(player, RpgDerivedStats{});

    EntityId exitEntity = kInvalidEntityId;
    if (exitRoom)
    {
        exitEntity = registry.CreateEntity();
        registry.AddComponent<Position>(exitEntity, Position{ exitTileX, exitTileY });
        registry.AddComponent<ExitTag>(exitEntity, ExitTag{});
        SpriteAppearance exitAppearance =
            MakeSpriteTint(0.95f, 0.9f, 0.15f, 1.0f, RenderLayer::Effect, exitTileY);
        exitAppearance.visible = false;
        registry.AddComponent<SpriteAppearance>(exitEntity, exitAppearance);
    }

    NoiseBuffer noiseBuffer;

    {
        int combatRooms = 0;
        for (const Room& room : rooms)
        {
            if (room.type != RoomType::Start)
                ++combatRooms;
        }
        const int scaled = RoundPositive(static_cast<float>(std::max(baseEnemyCount, combatRooms))
            * raidMods.enemyCountMul);
        enemyCountTarget = scaled;
        if (enemyCountTarget < 8)
            enemyCountTarget = 8;
        if (enemyCountTarget > maxEnemyCount)
            enemyCountTarget = maxEnemyCount;
    }

    std::vector<EntityId> enemies;
    enemies.reserve(static_cast<std::size_t>(enemyCountTarget));

    std::vector<EntityId> ambushTriggers;

    EncounterDefinition patrolDef = EncounterDefinition::MakeDefaultPatrolGroup();
    std::vector<EncounterPlacement> placements =
        EncounterSpawner::GeneratePlacements(layout, levelSeed, patrolDef);

    int enemyCreated = 0;

    auto SpawnEnemyWithAi = [&](float ex, float ey, int groupId) -> EntityId
        {
            EntityId e = CreateEnemy(registry, ex, ey, enemyHp);
            enemies.push_back(e);

            auto& aiState = registry.AddComponent<AiState>(e, AiState{});
            auto& aiPer = registry.AddComponent<AiPerception>(e, AiPerception{});
            registry.AddComponent<AiGroupId>(e, AiGroupId{ groupId });

            auto& route = registry.AddComponent<PatrolRoute>(e, PatrolRoute{});
            route.waypoints.push_back(PatrolWaypoint{ static_cast<int>(ex), static_cast<int>(ey) });
            route.waypoints.push_back(PatrolWaypoint{ static_cast<int>(ex) + 2, static_cast<int>(ey) });
            route.currentIndex = 0;
            route.loop = true;

            aiPer.visionRadius = 6.0f;
            aiPer.hearingRadius = 6.0f;

            aiState.state = AiStateKind::Patrol;
            aiState.timeInState = 0.0f;

            if ((enemies.size() % 2u) == 0u)
            {
                registry.AddComponent<RangedAttack>(e, RangedAttack{});
            }

            return e;
        };

    for (const EncounterPlacement& enc : placements)
    {
        if (enemyCreated >= enemyCountTarget)
            break;

        int groupId = static_cast<int>(enc.roomId); // simple stable group-per-room

        for (const auto& sp : enc.enemySpawns)
        {
            if (enemyCreated >= enemyCountTarget)
                break;

            float ex = static_cast<float>(sp.x);
            float ey = static_cast<float>(sp.y);

            SpawnEnemyWithAi(ex, ey, groupId);
            ++enemyCreated;
        }
    }

    int roomCursor = 0;
    const int roomGuard = enemyCountTarget * 4;
    while (enemyCreated < enemyCountTarget && !rooms.empty() && roomCursor < roomGuard)
    {
        const Room& room = rooms[static_cast<std::size_t>(roomCursor % static_cast<int>(rooms.size()))];
        ++roomCursor;
        if (room.type == RoomType::Start)
            continue;
        const float ex = static_cast<float>(room.x + room.width / 2);
        const float ey = static_cast<float>(room.y + std::min(room.height - 1, 1 + (roomCursor % std::max(room.height, 1))));
        SpawnEnemyWithAi(ex, ey, enemyCreated % 4);
        ++enemyCreated;
    }

    std::vector<char> finalDoorMask(static_cast<std::size_t>(mapWidth * mapHeight), 0);
    for (const SealedDoor& door : doorGroups)
    {
        if (!door.finalDoor)
            continue;
        for (const auto& tile : door.tiles)
        {
            if (!tileMap.IsInBounds(tile.first, tile.second))
                continue;
            finalDoorMask[static_cast<std::size_t>(tile.second * mapWidth + tile.first)] = 1;
        }
    }

    const int startTileX = static_cast<int>(std::floor(playerStartX + 0.5f));
    const int startTileY = static_cast<int>(std::floor(playerStartY + 0.5f));
    auto floodFromStart = [&](bool allowRegularDoors)
        {
            std::vector<char> seen(static_cast<std::size_t>(mapWidth * mapHeight), 0);
            auto indexOf = [&](int x, int y)
                {
                    return y * mapWidth + x;
                };
            auto passable = [&](int x, int y)
                {
                    if (!tileMap.IsInBounds(x, y))
                        return false;
                    if (tileMap.IsWalkable(x, y))
                        return true;
                    if (!allowRegularDoors)
                        return false;
                    const Tile& tile = tileMap.GetTile(x, y);
                    return tile.type == TileType::Door
                        && finalDoorMask[static_cast<std::size_t>(indexOf(x, y))] == 0;
                };

            std::queue<std::pair<int, int>> pending;
            if (passable(startTileX, startTileY))
            {
                pending.push({ startTileX, startTileY });
                seen[static_cast<std::size_t>(indexOf(startTileX, startTileY))] = 1;
            }
            const int stepX[4] = { 1, -1, 0, 0 };
            const int stepY[4] = { 0, 0, 1, -1 };
            while (!pending.empty())
            {
                const std::pair<int, int> current = pending.front();
                pending.pop();
                for (int dir = 0; dir < 4; ++dir)
                {
                    const int nextX = current.first + stepX[dir];
                    const int nextY = current.second + stepY[dir];
                    if (!passable(nextX, nextY))
                        continue;
                    const std::size_t nextIndex = static_cast<std::size_t>(indexOf(nextX, nextY));
                    if (seen[nextIndex])
                        continue;
                    seen[nextIndex] = 1;
                    pending.push({ nextX, nextY });
                }
            }
            return seen;
        };

    std::vector<char> bossReach = floodFromStart(true);
    std::vector<char> keyReach = floodFromStart(false);
    auto tileReached = [&](const std::vector<char>& reach, int x, int y)
        {
            return tileMap.IsInBounds(x, y)
                && reach[static_cast<std::size_t>(y * mapWidth + x)] != 0;
        };
    auto roomReached = [&](const Room& room, const std::vector<char>& reach)
        {
            for (int y = room.y; y < room.y + room.height; ++y)
            {
                for (int x = room.x; x < room.x + room.width; ++x)
                {
                    if (tileReached(reach, x, y))
                        return true;
                }
            }
            return false;
        };

    auto outsideStartReachable = [&](const std::vector<char>& reach)
        {
            for (int y = 0; y < mapHeight; ++y)
            {
                for (int x = 0; x < mapWidth; ++x)
                {
                    if (!tileReached(reach, x, y) || !tileMap.IsWalkable(x, y))
                        continue;
                    const bool inStart = startRoom
                        && x >= startRoom->x && x < startRoom->x + startRoom->width
                        && y >= startRoom->y && y < startRoom->y + startRoom->height;
                    if (!inStart)
                        return true;
                }
            }
            return false;
        };
    while (!outsideStartReachable(keyReach))
    {
        int nearestGroup = -1;
        int nearestDistance = 1000000;
        for (int groupIndex = 0; groupIndex < static_cast<int>(doorGroups.size()); ++groupIndex)
        {
            if (doorGroups[static_cast<std::size_t>(groupIndex)].finalDoor)
                continue;
            for (const auto& tile : doorGroups[static_cast<std::size_t>(groupIndex)].tiles)
            {
                const int distance = std::abs(tile.first - startTileX) + std::abs(tile.second - startTileY);
                if (distance < nearestDistance)
                {
                    nearestDistance = distance;
                    nearestGroup = groupIndex;
                }
            }
        }
        if (nearestGroup < 0)
            break;
        for (const auto& tile : doorGroups[static_cast<std::size_t>(nearestGroup)].tiles)
            tileMap.SetTile(tile.first, tile.second, TileType::Empty, true);
        doorGroups.erase(doorGroups.begin() + static_cast<std::ptrdiff_t>(nearestGroup));
        keyReach = floodFromStart(false);
        bossReach = floodFromStart(true);
    }

    auto tileInStart = [&](int x, int y)
        {
            return startRoom
                && x >= startRoom->x && x < startRoom->x + startRoom->width
                && y >= startRoom->y && y < startRoom->y + startRoom->height;
        };
    std::vector<std::pair<int, int>> occupiedTiles;
    occupiedTiles.push_back({ startTileX, startTileY });
    int openEnemies = 0;
    for (EntityId enemyId : enemies)
    {
        auto* enemyPos = registry.GetComponent<Position>(enemyId);
        if (!enemyPos)
            continue;
        const int ex = static_cast<int>(std::floor(enemyPos->x + 0.5f));
        const int ey = static_cast<int>(std::floor(enemyPos->y + 0.5f));
        occupiedTiles.push_back({ ex, ey });
        if (tileReached(keyReach, ex, ey) && !tileInStart(ex, ey))
            ++openEnemies;
    }
    const int openGoal = enemyCountTarget < 6 ? enemyCountTarget : 6;
    while (openEnemies < openGoal)
    {
        int bestX = -1;
        int bestY = -1;
        int bestDistance = -1;
        for (int y = 0; y < mapHeight; ++y)
        {
            for (int x = 0; x < mapWidth; ++x)
            {
                if (!tileReached(keyReach, x, y) || !tileMap.IsWalkable(x, y) || tileInStart(x, y))
                    continue;
                const int fromPlayer = std::abs(x - startTileX) + std::abs(y - startTileY);
                if (fromPlayer < 4)
                    continue;
                int nearest = 1000000;
                for (const auto& taken : occupiedTiles)
                {
                    const int gap = std::abs(x - taken.first) + std::abs(y - taken.second);
                    if (gap < nearest)
                        nearest = gap;
                }
                if (nearest < 4 || nearest <= bestDistance)
                    continue;
                bestDistance = nearest;
                bestX = x;
                bestY = y;
            }
        }
        if (bestX < 0)
            break;
        SpawnEnemyWithAi(static_cast<float>(bestX), static_cast<float>(bestY), openEnemies);
        occupiedTiles.push_back({ bestX, bestY });
        ++openEnemies;
    }

    bool bossRevealed = false;
    EntityId bossEntity = kInvalidEntityId;
    float bossRevealTimer = 0.0f;
    float statusPulseTime = 0.0f;
    const Room* bossRoom = nullptr;
    int bestBossArea = -1;
    for (const Room& room : rooms)
    {
        if (room.type == RoomType::Start || room.type == RoomType::Exit)
            continue;
        if (!roomReached(room, bossReach))
            continue;
        const int area = room.width * room.height;
        if (area > bestBossArea)
        {
            bestBossArea = area;
            bossRoom = &room;
        }
    }
    if (!bossRoom)
        bossRoom = startRoom;
    if (bossRoom)
    {
        const float bossX = static_cast<float>(bossRoom->x + bossRoom->width / 2);
        const float bossY = static_cast<float>(bossRoom->y + bossRoom->height / 2);
        const EntityId boss = SpawnEnemyWithAi(bossX, bossY, 99);
        bossEntity = boss;
        const int bossHp = std::max(48, enemyHp * 8);
        if (auto* health = registry.GetComponent<Health>(boss))
        {
            health->max = bossHp;
            health->current = bossHp;
        }
        registry.AddComponent<BossTag>(boss, BossTag{});
        if (auto* look = registry.GetComponent<SpriteAppearance>(boss))
        {
            look->tintR = 0.55f;
            look->tintG = 0.1f;
            look->tintB = 0.75f;
            look->scale = 1.6f;
        }
        RangedAttack bossShot{};
        bossShot.rangeTiles = 11.0f;
        bossShot.cooldownSeconds = 0.65f;
        bossShot.damage = 6;
        if (auto* shot = registry.GetComponent<RangedAttack>(boss))
            *shot = bossShot;
        else
            registry.AddComponent<RangedAttack>(boss, bossShot);
        if (auto* sense = registry.GetComponent<AiPerception>(boss))
        {
            sense->visionRadius = 12.0f;
            sense->hearingRadius = 12.0f;
        }
        const int escortOffsets[3][2] = { { -1, 0 }, { 1, 0 }, { 0, 1 } };
        for (const auto& offset : escortOffsets)
        {
            const int tx = static_cast<int>(bossX) + offset[0];
            const int ty = static_cast<int>(bossY) + offset[1];
            if (tileMap.IsInBounds(tx, ty) && tileMap.IsWalkable(tx, ty))
                SpawnEnemyWithAi(static_cast<float>(tx), static_cast<float>(ty), 99);
            else
                SpawnEnemyWithAi(bossX + 0.2f, bossY, 99);
        }
    }

    if (!enemies.empty())
    {
        EntityId sleeper = enemies.front();

        if (auto* st = registry.GetComponent<AiState>(sleeper))
        {
            st->state = AiStateKind::Sleeping;
            st->timeInState = 0.0f;
        }

        if (auto* pos = registry.GetComponent<Position>(sleeper))
        {
            const int sx = static_cast<int>(pos->x);
            const int sy = static_cast<int>(pos->y);

            const int offsets[4][2] = {
                {  0, -1 },
                {  0,  1 },
                { -1,  0 },
                {  1,  0 }
            };

            bool created = false;

            for (const auto& off : offsets)
            {
                const int tx = sx + off[0];
                const int ty = sy + off[1];

                if (!tileMap.IsInBounds(tx, ty))
                    continue;

                if (!tileMap.IsWalkable(tx, ty))
                    continue;

                AmbushTrigger trig{};
                trig.x = tx;
                trig.y = ty;
                trig.width = 1;
                trig.height = 1;
                trig.fired = false;

                EntityId triggerEntity = registry.CreateEntity();
                registry.AddComponent<AmbushTrigger>(triggerEntity, trig);
                ambushTriggers.push_back(triggerEntity);

                created = true;
                break;
            }

            if (!created)
            {
                AmbushTrigger trig{};
                trig.x = sx;
                trig.y = sy;
                trig.width = 1;
                trig.height = 1;
                trig.fired = false;

                EntityId triggerEntity = registry.CreateEntity();
                registry.AddComponent<AmbushTrigger>(triggerEntity, trig);
                ambushTriggers.push_back(triggerEntity);
            }
        }
    }

    const float lootBaseX = playerStartX + 1.0f;
    const float lootBaseY = playerStartY;

    const ItemKind kRoomLoot[] = {
        ItemKind::HealthPotion,
        ItemKind::FoodRation,
        ItemKind::WaterBottle,
        ItemKind::Bandage
    };
    const ItemKind kGearLoot[] = {
        ItemKind::Ammo_9mm,
        ItemKind::ArmorHelmet,
        ItemKind::ArmorVest,
        ItemKind::ArmorGloves,
        ItemKind::ArmorPants,
        ItemKind::ArmorBoots,
        ItemKind::Sword,
        ItemKind::Axe,
        ItemKind::Colt1911
    };

    std::vector<EntityId> lootItems;
    std::uint32_t lootMix = levelSeed == 0u ? 1u : levelSeed;
    auto nextLoot = [&lootMix]() -> std::uint32_t
        {
            lootMix = lootMix * 1664525u + 1013904223u;
            return lootMix;
        };

    bool backpackPlaced = false;
    for (std::size_t roomIndex = 0; roomIndex < rooms.size(); ++roomIndex)
    {
        const Room& room = rooms[roomIndex];
        if (room.type == RoomType::Start)
            continue;

        const float cx = static_cast<float>(room.x + room.width / 2);
        const float cy = static_cast<float>(room.y + room.height / 2);
        const bool lastRoom = roomIndex + 1 == rooms.size();
            if (!backpackPlaced && (room.type == RoomType::Exit || lastRoom))
            {
                lootItems.push_back(CreateGroundItem(registry, cx, cy, ItemKind::Backpack_5x5));
                backpackPlaced = true;
                continue;
            }

        if ((nextLoot() % 3u) == 0u)
            continue;

        const int piles = 1 + static_cast<int>(nextLoot() % 2u);
        for (int pile = 0; pile < piles; ++pile)
        {
            const ItemKind kind = ((nextLoot() % 5u) == 0u)
                ? kGearLoot[nextLoot() % 9u]
                : kRoomLoot[nextLoot() % 4u];
            const float ox = static_cast<float>(static_cast<int>(nextLoot() % 3u) - 1);
            lootItems.push_back(CreateGroundItem(registry, cx + ox, cy, kind));
        }
    }

    int regularDoors = 0;
    for (const SealedDoor& door : doorGroups)
    {
        if (!door.finalDoor)
            ++regularDoors;
    }

    std::vector<std::pair<int, int>> keySpots;
    std::vector<int> keySpotDistance;
    auto collectKeySpots = [&](int minimumDistance)
        {
            for (int y = 0; y < mapHeight; ++y)
            {
                for (int x = 0; x < mapWidth; ++x)
                {
                    if (!tileReached(keyReach, x, y) || !tileMap.IsWalkable(x, y))
                        continue;
                    const bool inStart = startRoom
                        && x >= startRoom->x && x < startRoom->x + startRoom->width
                        && y >= startRoom->y && y < startRoom->y + startRoom->height;
                    if (inStart || (x == startTileX && y == startTileY))
                        continue;
                    const int distance = std::abs(x - startTileX) + std::abs(y - startTileY);
                    if (distance < minimumDistance)
                        continue;
                    keySpots.push_back({ x, y });
                    keySpotDistance.push_back(distance);
                }
            }
        };
    collectKeySpots(6);
    if (keySpots.empty())
        collectKeySpots(1);
    for (std::size_t i = 1; i < keySpots.size(); ++i)
    {
        const std::pair<int, int> spot = keySpots[i];
        const int distance = keySpotDistance[i];
        std::size_t hole = i;
        while (hole > 0 && keySpotDistance[hole - 1] < distance)
        {
            keySpots[hole] = keySpots[hole - 1];
            keySpotDistance[hole] = keySpotDistance[hole - 1];
            --hole;
        }
        keySpots[hole] = spot;
        keySpotDistance[hole] = distance;
    }

    std::vector<std::pair<int, int>> chosenKeys;
    auto takeSpacedKeys = [&](int minimumSeparation)
        {
            for (const auto& spot : keySpots)
            {
                if (static_cast<int>(chosenKeys.size()) >= regularDoors)
                    return;
                bool separated = true;
                for (const auto& taken : chosenKeys)
                {
                    const int gap = std::abs(spot.first - taken.first) + std::abs(spot.second - taken.second);
                    if (gap < minimumSeparation)
                        separated = false;
                }
                if (separated)
                    chosenKeys.push_back(spot);
            }
        };
    takeSpacedKeys(10);
    takeSpacedKeys(6);
    takeSpacedKeys(4);
    for (const auto& spot : chosenKeys)
    {
        lootItems.push_back(CreateGroundItem(
            registry,
            static_cast<float>(spot.first),
            static_cast<float>(spot.second),
            ItemKind::DoorKey));
    }

    if (!backpackPlaced)
    {
        lootItems.push_back(CreateGroundItem(registry, lootBaseX, lootBaseY, ItemKind::Backpack_5x5));
    }

    const float playerSpeed = 5.0f;      // tiles per second
    const float enemyMoveSpeed = 2.0f;   // tiles per second
    const int   playerDamage = 5;
    const float meleeRange = 1.1f;
    const int   fovRadius = 8;

    CombatRng firearmRng(runMetadata.GetCurrentLevelSeed());

    auto& hudSystem = scheduler.AddSystem<PlayerHudSystem>(
        "Zorb Engine Demo - Survival Slice",
        &window);
    hudSystem.RegisterPlayer(player);
    hudSystem.SetRunMetadata(&runMetadata);
    hudSystem.SetFovGrid(&fovGrid);

    auto& playerControl = scheduler.AddSystem<PlayerControlSystem>(playerSpeed);
    playerControl.SetInputSource(&inputSource);
    playerControl.RegisterPlayer(player);
    playerControl.SetNoiseBuffer(&noiseBuffer);

    auto& playerAttack = scheduler.AddSystem<PlayerAttackSystem>(playerDamage, meleeRange);
    playerAttack.SetInputSource(&inputSource);
    playerAttack.SetAudioBackend(&audioBackend, kPlayerHitSound);
    playerAttack.RegisterPlayer(player);
    playerAttack.SetNoiseBuffer(&noiseBuffer);
    for (EntityId enemy : enemies)
    {
        playerAttack.RegisterTarget(enemy);
    }

    auto& firearmShoot = scheduler.AddSystem<FirearmShootSystem>();
    firearmShoot.SetAudioBackend(&audioBackend, kPlayerHitSound);
    firearmShoot.SetInputSource(&inputSource);
    firearmShoot.SetFovGrid(&fovGrid);
    firearmShoot.RegisterShooter(player);
    firearmShoot.SetRng(&firearmRng);

    auto& aiPerception = scheduler.AddSystem<AiPerceptionSystem>(tileMap, lightGrid);
    aiPerception.RegisterPlayer(player);
    aiPerception.SetNoiseBuffer(&noiseBuffer);

    auto& aiStateMachine = scheduler.AddSystem<AiStateMachineSystem>();
    auto& aiPatrol = scheduler.AddSystem<AiPatrolSystem>(enemyMoveSpeed);
    auto& aiGroup = scheduler.AddSystem<AiGroupCoordinationSystem>();

    auto& ambushSystem = scheduler.AddSystem<AmbushEncounterSystem>();
    ambushSystem.RegisterPlayer(player);
    ambushSystem.SetNoiseBuffer(&noiseBuffer);

    for (EntityId enemy : enemies)
    {
        aiPerception.RegisterEnemy(enemy);
        aiStateMachine.RegisterEnemy(enemy);
        aiPatrol.RegisterEnemy(enemy);
        aiGroup.RegisterEnemy(enemy);

        if (auto* st = registry.GetComponent<AiState>(enemy))
        {
            if (st->state == AiStateKind::Sleeping)
            {
                ambushSystem.RegisterSleepingEnemy(enemy);
            }
        }
    }

    for (EntityId triggerEntity : ambushTriggers)
    {
        ambushSystem.RegisterTrigger(triggerEntity);
    }

    auto& chaseSystem = scheduler.AddSystem<ChasePlayerSystem>(enemyMoveSpeed);
    chaseSystem.RegisterPlayer(player);
    for (EntityId enemy : enemies)
    {
        chaseSystem.RegisterEnemy(enemy);
    }

    auto& enemyAttack = scheduler.AddSystem<EnemyAttackSystem>(enemyDamage, meleeRange);
    enemyAttack.SetAudioBackend(&audioBackend, kEnemyHitSound);
    enemyAttack.SetLoadout(&raidConfig.loadout);
    enemyAttack.RegisterPlayer(player);
    for (EntityId enemy : enemies)
    {
        enemyAttack.RegisterEnemy(enemy);
    }

    auto& enemyRanged = scheduler.AddSystem<EnemyRangedAttackSystem>();
    enemyRanged.SetPlayer(player);

    auto& projectiles = scheduler.AddSystem<ProjectileSystem>(tileMap);
    projectiles.SetLoadout(&raidConfig.loadout);

    auto& damageSystem = scheduler.AddSystem<DamageSystem>();
    damageSystem.RegisterEntity(player);
    for (EntityId enemy : enemies)
    {
        damageSystem.RegisterEntity(enemy);
    }

    auto& statusEffectSystem = scheduler.AddSystem<StatusEffectSystem>();
    statusEffectSystem.RegisterEntity(player);
    for (EntityId enemy : enemies)
    {
        statusEffectSystem.RegisterEntity(enemy);
    }

    auto& deathSystem = scheduler.AddSystem<DeathSystem>();
    deathSystem.SetAudioBackend(&audioBackend, kPlayerDeathSound);
    deathSystem.RegisterEntity(player);
    for (EntityId enemy : enemies)
    {
        deathSystem.RegisterEntity(enemy);
    }

    auto& xpSystem = scheduler.AddSystem<RpgExperienceSystem>();
    xpSystem.SetRunMetadata(&runMetadata);
    xpSystem.RegisterPlayer(player);
    for (EntityId enemy : enemies)
    {
        xpSystem.RegisterEnemy(enemy);
    }

    auto& collisionSystem = scheduler.AddSystem<CollisionSystem>(tileMap);
    collisionSystem.RegisterEntity(player);
    for (EntityId enemy : enemies)
    {
        collisionSystem.RegisterEntity(enemy);
    }

    auto& survivalDecay = scheduler.AddSystem<SurvivalDecaySystem>(
        hungerPerSec,
        thirstPerSec,
        staminaDecayPerSec
    );
    survivalDecay.RegisterEntity(player);

    GameFlowState flowState;
    auto& flowSystem = scheduler.AddSystem<GameFlowSystem>(flowState);
    flowSystem.SetInputSource(&inputSource);
    flowSystem.RegisterPlayer(player);

    auto& pickupSystem = scheduler.AddSystem<PickupSystem>();
    pickupSystem.RegisterPlayer(player);
    for (EntityId item : lootItems)
    {
        pickupSystem.RegisterItem(item);
    }
    pickupSystem.SetRaidLoadout(&raidConfig.loadout);
    std::vector<ItemKind> pickupLog;
    pickupSystem.SetPickupLog(&pickupLog);

    auto& weaponEquipSystem = scheduler.AddSystem<WeaponEquipSystem>();
    weaponEquipSystem.RegisterPlayer(player);
    weaponEquipSystem.SetInputSource(&inputSource);
    weaponEquipSystem.SetRaidLoadout(&raidConfig.loadout);

    auto& consumableSystem = scheduler.AddSystem<ConsumableSystem>();
    consumableSystem.SetInputSource(&inputSource);
    consumableSystem.RegisterPlayer(player);

    const float foodRestore = 40.0f; // reduces hunger by 40
    const float waterRestore = 40.0f; // reduces thirst by 40
    consumableSystem.SetSurvivalRestore(foodRestore, waterRestore);

    auto& diseaseSystem = scheduler.AddSystem<DiseaseSystem>();
    diseaseSystem.RegisterEntity(player);

    auto& visibilitySystem =
        scheduler.AddSystem<VisibilitySystem>(tileMap, fovGrid, fovRadius);
    visibilitySystem.RegisterPlayer(player);

    auto& levelExitSystem = scheduler.AddSystem<LevelExitSystem>(progressionState);
    levelExitSystem.RegisterPlayer(player);
    if (IsValidEntityId(exitEntity))
    {
        levelExitSystem.RegisterExit(exitEntity);
    }

    TileRenderConfig tileCfg;
    tileCfg.tileWidth = 32.0f;
    tileCfg.tileHeight = 32.0f;
    tileCfg.wallColor = Color{ routingParams.wallR, routingParams.wallG, routingParams.wallB, 1.0f };
    tileCfg.floorColor = Color{ routingParams.floorR, routingParams.floorG, routingParams.floorB, 1.0f };

    TileMapRenderer tileRenderer(renderBackend, tileCfg);
    tileRenderer.SetFovGrid(&fovGrid);

    tileRenderer.SetLightGrid(&lightGrid);
    if (exitRoom)
    {
        tileRenderer.SetHighlightCell(
            static_cast<int>(exitTileX),
            static_cast<int>(exitTileY),
            false);
    }

    EntitySpriteRenderer entityRenderer(renderBackend);
    entityRenderer.RegisterEntity(player);
    for (EntityId enemy : enemies)
    {
        entityRenderer.RegisterEntity(enemy);
    }
    for (EntityId item : lootItems)
    {
        entityRenderer.RegisterEntity(item);
    }
    if (IsValidEntityId(exitEntity))
        entityRenderer.RegisterEntity(exitEntity);
    entityRenderer.SetFovGrid(&fovGrid);

    Camera2D camera;
    camera.projection = ProjectionMode::Isometric;
    camera.viewportWidth = static_cast<float>(windowWidth);
    camera.viewportHeight = static_cast<float>(windowHeight);
    camera.x = 0.0f;
    camera.y = 0.0f;
    tileRenderer.SetCamera(&camera);

    bool extractedThisRaid = false;
    bool playerDiedThisRaid = false;
    const float raidTimeLimit = std::max(90.0f, static_cast<float>(mapWidth * mapHeight) / 50.0f);
    float raidTimeLeft = raidTimeLimit;
    float survivedTimer = 0.0f;
    float controlsHelpLeft = 5.0f;
    std::vector<EntityId> countedDead;

    int  prevPlayerTileX = -1;
    int  prevPlayerTileY = -1;
    bool hasPrevPlayerPos = false;

    FpsCounter fpsCounter(0.5f);

    bool running = true;
    std::uint64_t lastTicks = SDL_GetTicks64();
    bool debugOverlayTogglePrev = false;
    bool deathLatched = false;
    bool deathConfirmArmed = false;
    int lastSeenLevel = rpgStateProg.level;
    int keysHeldSeen = 0;
    int artifactsHeldSeen = 0;
    struct RaidBanner
    {
        std::string text;
        Color color;
        float timer = 2.2f;
    };
    std::vector<RaidBanner> banners;
    std::vector<DiseaseKind> knownDiseases;
    bool inventoryOpen = false;
    bool questJournalOpen = false;
    bool inventoryKeyPrev = false;
    bool questKeyPrev = false;
    bool reloadPrev = false;
    bool moveUpPrev = false;
    bool moveDownPrev = false;
    bool moveLeftPrev = false;
    bool moveRightPrev = false;
    bool tabPrev = false;
    bool confirmPrev = false;
    int inventoryPanel = 0;
    int inventoryCursorX = 0;
    int inventoryCursorY = 0;

    while (running)
    {
        SDL_Event e;
        while (SDL_PollEvent(&e))
        {
            if (e.type == SDL_QUIT)
            {
                running = false;
                quitApplication = true;
            }
        }

        float realDeltaTime = ComputeDeltaSecondsLocal(lastTicks);
        float gameDeltaTime = worldTime.Tick(realDeltaTime);
        statusPulseTime += realDeltaTime;
        if (controlsHelpLeft > 0.0f)
            controlsHelpLeft -= realDeltaTime;
        if (!deathLatched && !extractedThisRaid)
        {
            raidTimeLeft -= realDeltaTime;
            if (raidTimeLeft <= 0.0f)
            {
                raidTimeLeft = 0.0f;
                if (auto* hp = registry.GetComponent<Health>(player))
                    hp->current = 0;
            }
        }
        if (extractedThisRaid)
        {
            survivedTimer -= realDeltaTime;
            if (survivedTimer <= 0.0f)
                running = false;
        }

        fpsCounter.AddFrame(realDeltaTime);

        noiseBuffer.Clear();

        if (auto* playerPos = registry.GetComponent<Position>(player))
        {
            const int curX = static_cast<int>(playerPos->x);
            const int curY = static_cast<int>(playerPos->y);

            bool movedThisFrame = false;
            if (hasPrevPlayerPos)
            {
                if (curX != prevPlayerTileX || curY != prevPlayerTileY)
                {
                    movedThisFrame = true;
                }
            }

            if (movedThisFrame)
            {
                const bool sprinting = false;
                NoiseEvent evt = MakeFootstepNoise(
                    static_cast<float>(curX),
                    static_cast<float>(curY),
                    sprinting);

                noiseBuffer.Add(evt);
            }

            prevPlayerTileX = curX;
            prevPlayerTileY = curY;
            hasPrevPlayerPos = true;
        }
        else
        {
            hasPrevPlayerPos = false;
        }

        {
            Zorb::Input::InputState inputState = inputSource.GetState();

            const bool toggleNow = inputState.toggleDebugOverlay;
            const bool toggleEdge = toggleNow && !debugOverlayTogglePrev;
            debugOverlayTogglePrev = toggleNow;

            if (toggleEdge)
            {
                const bool newVisible = !debugOverlayState.IsVisible();
                debugOverlayState.SetVisible(newVisible);
            }

            if (!deathLatched)
            {
                if (inputState.openInventory && !inventoryKeyPrev)
                {
                    inventoryOpen = !inventoryOpen;
                    if (inventoryOpen)
                        questJournalOpen = false;
                }
                if (inputState.openQuestJournal && !questKeyPrev)
                {
                    questJournalOpen = !questJournalOpen;
                    if (questJournalOpen)
                        inventoryOpen = false;
                }
                if (inputState.cancel)
                {
                    inventoryOpen = false;
                    questJournalOpen = false;
                }
            }
            inventoryKeyPrev = inputState.openInventory;
            questKeyPrev = inputState.openQuestJournal;
            if (!deathLatched && inputState.reload && !reloadPrev)
            {
                if (auto* ammo = registry.GetComponent<AmmoContainer>(player))
                    TryReloadFromBackpack(raidConfig.loadout, *ammo);
            }
            reloadPrev = inputState.reload;

            if (inventoryOpen)
            {
                ContainerInstance* panels[3] = {
                    raidConfig.loadout.backpack.grid.IsValid() ? &raidConfig.loadout.backpack : nullptr,
                    raidConfig.loadout.pockets.grid.IsValid() ? &raidConfig.loadout.pockets : nullptr,
                    raidConfig.loadout.chestRig.grid.IsValid() ? &raidConfig.loadout.chestRig : nullptr
                };
                int panelCount = 0;
                int panelMap[3] = { -1, -1, -1 };
                for (int i = 0; i < 3; ++i)
                {
                    if (panels[i])
                        panelMap[panelCount++] = i;
                }
                if (panelCount == 0)
                    inventoryPanel = 0;
                else if (inventoryPanel >= panelCount)
                    inventoryPanel = 0;

                const bool tabNow = (SDL_GetKeyboardState(nullptr)[SDL_SCANCODE_TAB] != 0);
                if (tabNow && !tabPrev && panelCount > 0)
                    inventoryPanel = (inventoryPanel + 1) % panelCount;
                tabPrev = tabNow;

                ContainerInstance* active = (panelCount > 0) ? panels[panelMap[inventoryPanel]] : nullptr;
                const int gridW = (active && active->grid.IsValid()) ? active->grid.width : 1;
                const int gridH = (active && active->grid.IsValid()) ? active->grid.height : 1;
                if (inputState.moveLeft && !moveLeftPrev)
                    inventoryCursorX = (inventoryCursorX + gridW - 1) % gridW;
                if (inputState.moveRight && !moveRightPrev)
                    inventoryCursorX = (inventoryCursorX + 1) % gridW;
                if (inputState.moveUp && !moveUpPrev)
                    inventoryCursorY = (inventoryCursorY + gridH - 1) % gridH;
                if (inputState.moveDown && !moveDownPrev)
                    inventoryCursorY = (inventoryCursorY + 1) % gridH;
                if (inventoryCursorX >= gridW) inventoryCursorX = 0;
                if (inventoryCursorY >= gridH) inventoryCursorY = 0;

                if (active && inputState.confirm && !confirmPrev
                    && inventoryCursorX < active->grid.width
                    && inventoryCursorY < active->grid.height)
                {
                    const auto& slot = active->grid.slots[static_cast<std::size_t>(
                        inventoryCursorY * active->grid.width + inventoryCursorX)];
                    if (slot.occupied && slot.itemIndex >= 0
                        && slot.itemIndex < static_cast<int>(active->items.size()))
                    {
                        const ItemKind kind = active->items[static_cast<std::size_t>(slot.itemIndex)].kind;
                        if (ApplyCarriedItem(registry, player, kind))
                            TakeOneOfKind(*active, kind);
                    }
                }
                confirmPrev = inputState.confirm;
            }
            moveUpPrev = inputState.moveUp;
            moveDownPrev = inputState.moveDown;
            moveLeftPrev = inputState.moveLeft;
            moveRightPrev = inputState.moveRight;
        }

        const bool playerIsDead = [&]()
            {
                auto* healthNow = registry.GetComponent<Health>(player);
                if (!healthNow)
                    return false;
                return healthNow->current <= 0 || registry.HasComponent<DeadTag>(player);
            }();
        if (playerIsDead && !deathLatched)
        {
            deathLatched = true;
            Zorb::Core::LogInfo("[RAID] Player died");
        }

        const bool pauseWorld = deathLatched || inventoryOpen || questJournalOpen;

        if (!pauseWorld)
        {
            if (auto* playerPos = registry.GetComponent<Position>(player))
            {
                const int px = static_cast<int>(std::floor(playerPos->x + 0.5f));
                const int py = static_cast<int>(std::floor(playerPos->y + 0.5f));
                for (std::size_t groupIndex = 0; groupIndex < doorGroups.size();)
                {
                    bool nearDoor = false;
                    for (const auto& door : doorGroups[groupIndex].tiles)
                    {
                        const int dx = std::abs(door.first - px);
                        const int dy = std::abs(door.second - py);
                        if (dx + dy <= 1)
                            nearDoor = true;
                    }
                    const ItemKind keyKind = doorGroups[groupIndex].finalDoor
                        ? ItemKind::ExitKey
                        : ItemKind::DoorKey;
                    const bool hasKey = ContainerHasKind(raidConfig.loadout.backpack, keyKind)
                        || ContainerHasKind(raidConfig.loadout.pockets, keyKind)
                        || ContainerHasKind(raidConfig.loadout.chestRig, keyKind);
                    if (nearDoor && hasKey
                        && (TakeOneOfKind(raidConfig.loadout.backpack, keyKind)
                            || TakeOneOfKind(raidConfig.loadout.pockets, keyKind)
                            || TakeOneOfKind(raidConfig.loadout.chestRig, keyKind)))
                    {
                        for (const auto& door : doorGroups[groupIndex].tiles)
                            tileMap.SetTile(door.first, door.second, TileType::Empty, true);
                        const bool finalDoor = doorGroups[groupIndex].finalDoor;
                        doorGroups.erase(doorGroups.begin() + static_cast<std::ptrdiff_t>(groupIndex));
                        if (finalDoor)
                            ++extractionMeta.exitOpened;
                        else
                            ++extractionMeta.doorsOpened;
                        continue;
                    }
                    ++groupIndex;
                }
            }
            scheduler.UpdateAll(registry, gameDeltaTime);
            if (auto* survival = registry.GetComponent<SurvivalStats>(player))
            {
                if (scenarioTier == Zorb::Core::RaidScenarioTier::Hard)
                {
                    survival->thirst += gameDeltaTime * 2.5f;
                }
                else if (scenarioTier == Zorb::Core::RaidScenarioTier::Catastrophic)
                {
                    survival->fatigue += gameDeltaTime * 1.5f;
                    survival->hunger += gameDeltaTime * 0.6f;
                }
                ClampSurvival(*survival);
            }
            const int heldKeys = static_cast<int>(
                (ContainerHasKind(raidConfig.loadout.backpack, ItemKind::DoorKey) ? 1 : 0)
                + (ContainerHasKind(raidConfig.loadout.pockets, ItemKind::DoorKey) ? 1 : 0)
                + (ContainerHasKind(raidConfig.loadout.chestRig, ItemKind::DoorKey) ? 1 : 0));
            if (heldKeys > keysHeldSeen)
                extractionMeta.keysFound += heldKeys - keysHeldSeen;
            keysHeldSeen = heldKeys;
            const int heldArtifacts = static_cast<int>(
                (ContainerHasKind(raidConfig.loadout.backpack, ItemKind::Artifact) ? 1 : 0)
                + (ContainerHasKind(raidConfig.loadout.pockets, ItemKind::Artifact) ? 1 : 0)
                + (ContainerHasKind(raidConfig.loadout.chestRig, ItemKind::Artifact) ? 1 : 0));
            if (heldArtifacts > artifactsHeldSeen)
                extractionMeta.artifactFound += heldArtifacts - artifactsHeldSeen;
            artifactsHeldSeen = heldArtifacts;
            for (ItemKind picked : pickupLog)
            {
                banners.push_back(RaidBanner{
                    "Picked up " + std::string(ItemKindLabel(picked)),
                    Color::White(),
                    2.2f });
            }
            pickupLog.clear();
            if (!bossRevealed && IsValidEntityId(bossEntity)
                && !registry.HasComponent<DeadTag>(bossEntity))
            {
                if (auto* bossPos = registry.GetComponent<Position>(bossEntity))
                {
                    const int bossTileX = static_cast<int>(std::floor(bossPos->x + 0.5f));
                    const int bossTileY = static_cast<int>(std::floor(bossPos->y + 0.5f));
                    if (fovGrid.IsVisible(bossTileX, bossTileY))
                    {
                        banners.push_back(RaidBanner{ "BOSS REVEAL", Color{ 1.0f, 0.25f, 0.2f, 1.0f }, 2.2f });
                        bossRevealTimer = 2.2f;
                        bossRevealed = true;
                    }
                }
            }
            if (auto* flash = registry.GetComponent<CritFlash>(player))
            {
                if (flash->pulses > 0)
                    banners.push_back(RaidBanner{ "CRITICAL", Color{ 1.0f, 0.85f, 0.2f, 1.0f }, 2.2f });
                flash->pulses = 0;
            }
            if (auto* prog = registry.GetComponent<RpgProgression>(player))
            {
                if (prog->level > lastSeenLevel)
                {
                    banners.push_back(RaidBanner{ "LEVEL UP", Color{ 1.0f, 0.85f, 0.2f, 1.0f }, 2.2f });
                    banners.push_back(RaidBanner{
                        "Level " + std::to_string(prog->level),
                        Color::White(),
                        2.2f });
                    lastSeenLevel = prog->level;
                }
            }
            if (auto* diseases = registry.GetComponent<Diseases>(player))
            {
                for (const Disease& disease : diseases->active)
                {
                    bool known = false;
                    for (DiseaseKind kind : knownDiseases)
                    {
                        if (kind == disease.kind)
                            known = true;
                    }
                    if (known)
                        continue;
                    knownDiseases.push_back(disease.kind);
                    banners.push_back(RaidBanner{
                        DiseaseBannerText(disease.kind),
                        Color{ 0.45f, 0.9f, 0.45f, 1.0f },
                        2.2f });
                }
            }
        }

        if (!pauseWorld)
        for (EntityId enemy : enemies)
        {
            if (!registry.HasComponent<DeadTag>(enemy))
                continue;
            bool already = false;
            for (EntityId deadId : countedDead)
            {
                if (deadId == enemy)
                    already = true;
            }
            if (!already)
            {
                countedDead.push_back(enemy);
                NoteQuestKill(extractionMeta);
                if (registry.HasComponent<BossTag>(enemy))
                {
                    ++extractionMeta.bossKilled;
                    if (auto* deadPos = registry.GetComponent<Position>(enemy))
                    {
                        const ItemKind bossDrops[] = { ItemKind::ExitKey, ItemKind::Artifact };
                        for (ItemKind drop : bossDrops)
                        {
                            const EntityId loot = CreateGroundItem(registry, deadPos->x, deadPos->y, drop);
                            lootItems.push_back(loot);
                            pickupSystem.RegisterItem(loot);
                            entityRenderer.RegisterEntity(loot);
                        }
                    }
                    continue;
                }
                if (auto* deadPos = registry.GetComponent<Position>(enemy))
                {
                    const int roll = (static_cast<int>(deadPos->x) + static_cast<int>(deadPos->y)) % 5;
                    ItemKind drop = ItemKind::Ammo_9mm;
                    if (roll == 0) drop = ItemKind::FoodRation;
                    else if (roll == 1) drop = ItemKind::HealthPotion;
                    else if (roll == 2) drop = ItemKind::Bandage;
                    else if (roll == 3) drop = ItemKind::Antidote;
                    const EntityId loot = CreateGroundItem(registry, deadPos->x, deadPos->y, drop);
                    lootItems.push_back(loot);
                    pickupSystem.RegisterItem(loot);
                    entityRenderer.RegisterEntity(loot);
                }
            }
        }

        if (auto* playerPos = registry.GetComponent<Position>(player))
        {
            float playerWorldX = 0.0f;
            float playerWorldY = 0.0f;
            GridToWorld(camera, playerPos->x, playerPos->y,
                tileCfg.tileWidth, tileCfg.tileHeight, playerWorldX, playerWorldY);

            camera.viewportWidth = static_cast<float>(windowWidth);
            camera.viewportHeight = static_cast<float>(windowHeight);

            camera.x = playerWorldX - camera.viewportWidth / 2.0f + tileCfg.tileWidth / 2.0f;
            camera.y = playerWorldY - camera.viewportHeight / 2.0f + tileCfg.tileHeight / 2.0f;
        }

        if (IsValidEntityId(exitEntity))
        {
            bool showExit = false;
            if (auto* playerPos = registry.GetComponent<Position>(player))
            {
                if (auto* exitPos = registry.GetComponent<Position>(exitEntity))
                {
                    const float dx = playerPos->x - exitPos->x;
                    const float dy = playerPos->y - exitPos->y;
                    showExit = (dx * dx + dy * dy) <= (6.0f * 6.0f);
                }
            }
            if (auto* appearance = registry.GetComponent<SpriteAppearance>(exitEntity))
                appearance->visible = showExit;
            tileRenderer.SetHighlightCell(
                static_cast<int>(exitTileX),
                static_cast<int>(exitTileY),
                showExit);
        }

        const bool reachedExitThisFrame = !deathLatched && progressionState.advanceRequested;

        if (debugOverlayState.IsVisible())
        {
            debugOverlayState.Clear();
            BuildGameplayDebugOverlay(
                debugOverlayState,
                registry,
                player,
                &runMetadata,
                &fovGrid,
                &worldTime,
                &raidRoll,
                &raidMods,
                &diceMods,
                &scenarioTier,
                effectiveTotal);

            FillExtractionOverlay(debugOverlayState, extractionMeta, &raidConfig);

            DebugOverlaySection& perf = debugOverlayState.AddSection("Perf");

            char buf[64];
            std::snprintf(buf, sizeof(buf), "FPS: %.1f", fpsCounter.GetFps());
            perf.AddLine(buf);
        }

        renderBackend.BeginFrame();
        renderBackend.Clear(Color::Black());

        tileRenderer.Render(tileMap, -camera.x, -camera.y);

        const bool rain = scenarioTier == Zorb::Core::RaidScenarioTier::Hard;
        const bool snow = scenarioTier == Zorb::Core::RaidScenarioTier::Catastrophic;
        if (rain)
        {
            for (int i = 0; i < 56; ++i)
            {
                const float x = std::fmod(static_cast<float>(i) * 137.0f + statusPulseTime * 260.0f,
                    static_cast<float>(windowWidth));
                const float y = std::fmod(static_cast<float>(i) * 91.0f + statusPulseTime * 480.0f,
                    static_cast<float>(windowHeight));
                renderBackend.DrawFilledRect(
                    RectF{ x, y, 2.0f, 14.0f },
                    Color{ 0.55f, 0.7f, 0.95f, 0.45f });
            }
        }
        else if (snow)
        {
            for (int i = 0; i < 40; ++i)
            {
                const float drift = std::sin(statusPulseTime * 0.7f + static_cast<float>(i)) * 18.0f;
                const float x = std::fmod(static_cast<float>(i) * 163.0f + drift + static_cast<float>(windowWidth),
                    static_cast<float>(windowWidth));
                const float y = std::fmod(static_cast<float>(i) * 97.0f + statusPulseTime * 90.0f,
                    static_cast<float>(windowHeight));
                renderBackend.DrawFilledRect(
                    RectF{ x, y, 3.0f, 3.0f },
                    Color{ 0.95f, 0.97f, 1.0f, 0.8f });
            }
        }

        const unsigned artifactTicks = SDL_GetTicks();
        const float artifactPhase = static_cast<float>(artifactTicks % 800u) / 800.0f;
        const float artifactWave = artifactPhase < 0.5f ? artifactPhase * 2.0f : (1.0f - artifactPhase) * 2.0f;
        const float artifactAlpha = 0.25f + 0.75f * artifactWave;
        for (EntityId lootId : lootItems)
        {
            auto* item = registry.GetComponent<Item>(lootId);
            auto* look = registry.GetComponent<SpriteAppearance>(lootId);
            if (item && look && item->kind == ItemKind::Artifact)
                look->tintA = artifactAlpha;
        }

        entityRenderer.Render(registry, camera, tileCfg.tileWidth, tileCfg.tileHeight);

        bool bleeding = false;
        bool sick = false;
        bool parasite = false;
        float missingHealth = 0.0f;
        if (auto* hp = registry.GetComponent<Health>(player))
        {
            if (hp->max > 0)
            {
                const float ratio = static_cast<float>(hp->current) / static_cast<float>(hp->max);
                const float clamped = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
                missingHealth = 1.0f - clamped;
            }
        }
        if (auto* effects = registry.GetComponent<StatusEffects>(player))
        {
            for (const StatusEffect& effect : effects->active)
            {
                if (effect.kind == StatusEffectKind::Bleeding && effect.timeLeftSeconds > 0.0f)
                    bleeding = true;
            }
        }
        if (auto* diseases = registry.GetComponent<Diseases>(player))
        {
            for (const Disease& disease : diseases->active)
            {
                if (disease.kind == DiseaseKind::Infection || disease.kind == DiseaseKind::Fever)
                    sick = true;
                if (disease.kind == DiseaseKind::Parasite)
                    parasite = true;
            }
        }
        if (bleeding || sick || parasite)
        {
            const float frequency = 1.1f + missingHealth * 4.0f;
            const float amplitude = 0.12f + missingHealth * 0.20f;
            const float wave = 0.35f + 0.65f * (0.5f + 0.5f * std::sin(statusPulseTime * frequency * 6.2831853f));
            const float alpha = amplitude * wave;
            RectF veil{ 0.0f, 0.0f, static_cast<float>(windowWidth), static_cast<float>(windowHeight) };
            if (bleeding)
            {
                const float bleedWave = 0.45f + 0.55f * (0.5f + 0.5f * std::sin(statusPulseTime * (1.6f + missingHealth * 3.0f) * 6.2831853f));
                const float bleedAlpha = (0.18f + missingHealth * 0.22f) * bleedWave;
                renderBackend.DrawFilledRect(veil, Color{ 0.9f, 0.05f, 0.05f, bleedAlpha });
            }
            if (sick)
                renderBackend.DrawFilledRect(veil, Color{ 0.75f, 0.7f, 0.1f, alpha });
            if (parasite)
                renderBackend.DrawFilledRect(veil, Color{ 0.05f, 0.75f, 0.15f, alpha });
        }

        if (bossRevealTimer > 0.0f)
        {
            bossRevealTimer -= realDeltaTime;
            if (auto* bossPos = registry.GetComponent<Position>(bossEntity))
            {
                float worldX = 0.0f;
                float worldY = 0.0f;
                GridToWorld(camera, bossPos->x, bossPos->y,
                    tileCfg.tileWidth, tileCfg.tileHeight, worldX, worldY);
                RectF worldRect{ worldX, worldY, 0.0f, 0.0f };
                const RectF screen = WorldToScreen(camera, worldRect);
                renderBackend.DrawText("BOSS REVEAL", screen.x - 40.0f, screen.y - 28.0f,
                    Color{ 1.0f, 0.25f, 0.2f, 1.0f });
            }
        }

        if (auto* hp = registry.GetComponent<Health>(player))
        {
            const float ratio = (hp->max > 0)
                ? static_cast<float>(hp->current) / static_cast<float>(hp->max)
                : 0.0f;
            const float clamped = ratio < 0.0f ? 0.0f : (ratio > 1.0f ? 1.0f : ratio);
            RectF back{ 16.0f, 16.0f, 220.0f, 18.0f };
            Color fill = Color::Green();
            if (clamped < 0.25f)
                fill = Color::Red();
            else if (clamped < 0.5f)
                fill = Color{ 1.0f, 0.85f, 0.15f, 1.0f };
            RectF bar = back;
            bar.x += 2.0f;
            bar.y += 2.0f;
            bar.height -= 4.0f;
            bar.width = (back.width - 4.0f) * clamped;
            renderBackend.DrawFilledRect(back, Color{ 0.05f, 0.05f, 0.05f, 0.85f });
            renderBackend.DrawFilledRect(bar, fill);
            char hpLabel[32];
            std::snprintf(hpLabel, sizeof(hpLabel), "HP %d/%d", hp->current, hp->max);
            renderBackend.DrawText(hpLabel, 18.0f, 36.0f, Color::White());
            if (bleeding)
                renderBackend.DrawText("BLEEDING", 120.0f, 36.0f, Color{ 1.0f, 0.25f, 0.25f, 1.0f });
        }

        if (auto* ammo = registry.GetComponent<AmmoContainer>(player))
        {
            char ammoLabel[32];
            std::snprintf(ammoLabel, sizeof(ammoLabel), "Ammo %d", ammo->count);
            renderBackend.DrawText(ammoLabel, 250.0f, 16.0f, Color::White());
        }

        if (auto* survival = registry.GetComponent<SurvivalStats>(player))
        {
            const float food = std::max(0.0f, std::min(1.0f, (100.0f - survival->hunger) / 100.0f));
            const float water = std::max(0.0f, std::min(1.0f, (100.0f - survival->thirst) / 100.0f));
            RectF foodBack{ 16.0f, 58.0f, 140.0f, 12.0f };
            RectF waterBack{ 16.0f, 76.0f, 140.0f, 12.0f };
            renderBackend.DrawFilledRect(foodBack, Color{ 0.05f, 0.05f, 0.05f, 0.85f });
            renderBackend.DrawFilledRect(waterBack, Color{ 0.05f, 0.05f, 0.05f, 0.85f });
            RectF foodBar = foodBack;
            foodBar.width *= food;
            RectF waterBar = waterBack;
            waterBar.width *= water;
            renderBackend.DrawFilledRect(foodBar, Color{ 0.95f, 0.55f, 0.15f, 1.0f });
            renderBackend.DrawFilledRect(waterBar, Color{ 0.25f, 0.45f, 0.95f, 1.0f });
            renderBackend.DrawText("Food", 162.0f, 54.0f, Color::White());
            renderBackend.DrawText("Water", 162.0f, 72.0f, Color::White());
        }
        {
            char timeLabel[32];
            std::snprintf(timeLabel, sizeof(timeLabel), "Time %d", static_cast<int>(raidTimeLeft));
            renderBackend.DrawText(timeLabel, static_cast<float>(windowWidth) - 140.0f, 64.0f, Color::White());
        }
        if (controlsHelpLeft > 0.0f)
        {
            const float helpX = static_cast<float>(windowWidth) - 280.0f;
            renderBackend.DrawText("WASD move", helpX, 120.0f, Color::White());
            renderBackend.DrawText("Space shoot", helpX, 142.0f, Color::White());
            renderBackend.DrawText("R reload", helpX, 164.0f, Color::White());
            renderBackend.DrawText("I inventory", helpX, 186.0f, Color::White());
            renderBackend.DrawText("J journal", helpX, 208.0f, Color::White());
            renderBackend.DrawText("Enter use", helpX, 230.0f, Color::White());
            renderBackend.DrawText("Esc close", helpX, 252.0f, Color::White());
        }
        if (extractedThisRaid)
            renderBackend.DrawText("Survived", 560.0f, 280.0f, Color{ 0.2f, 0.95f, 0.35f, 1.0f });
        if (rain)
            renderBackend.DrawText("RAIN", static_cast<float>(windowWidth) - 80.0f, 40.0f, Color{ 0.65f, 0.8f, 1.0f, 1.0f });
        else if (snow)
            renderBackend.DrawText("SNOW", static_cast<float>(windowWidth) - 80.0f, 40.0f, Color::White());

        std::string armorLine;
        auto appendArmor = [&](EquipmentSlotType type)
            {
                const EquipmentSlot* slot = FindSlot(raidConfig.loadout, type);
                if (!slot || !slot->occupied)
                    return;
                if (!armorLine.empty())
                    armorLine += "  ";
                armorLine += ItemKindLabel(slot->itemKind);
                armorLine += " ";
                armorLine += std::to_string(slot->durability);
            };
        appendArmor(EquipmentSlotType::Head);
        appendArmor(EquipmentSlotType::Chest);
        appendArmor(EquipmentSlotType::Hands);
        appendArmor(EquipmentSlotType::Legs);
        appendArmor(EquipmentSlotType::Feet);
        if (!armorLine.empty())
            renderBackend.DrawText(armorLine, 16.0f, 96.0f, Color{ 0.7f, 0.8f, 0.95f, 1.0f });

        std::vector<std::string> questLines;
        FillQuestJournalLines(extractionMeta, questLines);
        if (questLines.empty())
        {
            renderBackend.DrawText("No active quest",
                static_cast<float>(windowWidth) - 360.0f, 16.0f, Color{ 1.0f, 0.9f, 0.4f, 1.0f });
        }
        else
        {
            float questY = 16.0f;
            for (const std::string& questLine : questLines)
            {
                renderBackend.DrawText(questLine,
                    static_cast<float>(windowWidth) - 360.0f, questY, Color{ 1.0f, 0.9f, 0.4f, 1.0f });
                questY += 18.0f;
            }
        }

        float bannerY = 240.0f;
        for (RaidBanner& banner : banners)
        {
            renderBackend.DrawText(banner.text, 520.0f, bannerY, banner.color);
            bannerY += 28.0f;
            banner.timer -= realDeltaTime;
        }
        banners.erase(std::remove_if(banners.begin(), banners.end(),
            [](const RaidBanner& banner) { return banner.timer <= 0.0f; }), banners.end());

        if (deathLatched)
        {
            RectF panel{ 360.0f, 250.0f, 560.0f, 140.0f };
            renderBackend.DrawFilledRect(panel, Color{ 0.05f, 0.0f, 0.0f, 0.85f });
            renderBackend.DrawText("You died", 520.0f, 280.0f, Color::White());
            renderBackend.DrawText("Enter - return to hub", 430.0f, 320.0f, Color::White());
        }

        if (inventoryOpen || questJournalOpen)
        {
            RectF shade{ 0.0f, 0.0f, static_cast<float>(windowWidth), static_cast<float>(windowHeight) };
            renderBackend.DrawFilledRect(shade, Color{ 0.0f, 0.0f, 0.0f, 0.55f });
        }

        if (inventoryOpen)
        {
            auto kindColor = [&](ItemKind kind) -> Color
                {
                    switch (kind)
                    {
                    case ItemKind::HealthPotion: return Color{ 0.1f, 0.85f, 0.85f, 1.0f };
                    case ItemKind::FoodRation: return Color{ 0.95f, 0.55f, 0.15f, 1.0f };
                    case ItemKind::WaterBottle: return Color{ 0.25f, 0.45f, 0.95f, 1.0f };
                    case ItemKind::Bandage: return Color{ 0.9f, 0.9f, 0.9f, 1.0f };
                    case ItemKind::Artifact: return Color{ 0.75f, 0.2f, 0.95f, artifactAlpha };
                    case ItemKind::Backpack_3x3:
                    case ItemKind::Backpack_5x5:
                    case ItemKind::Backpack_7x7:
                        return Color{ 0.62f, 0.2f, 0.95f, 1.0f };
                    default:
                        return Color{ 0.95f, 0.85f, 0.2f, 1.0f };
                    }
                };
            ContainerInstance* panels[3] = {
                raidConfig.loadout.backpack.grid.IsValid() ? &raidConfig.loadout.backpack : nullptr,
                raidConfig.loadout.pockets.grid.IsValid() ? &raidConfig.loadout.pockets : nullptr,
                raidConfig.loadout.chestRig.grid.IsValid() ? &raidConfig.loadout.chestRig : nullptr
            };
            const char* titles[3] = { "Backpack", "Pockets", "Chest rig" };
            int shown = 0;
            renderBackend.DrawText("Inventory    Tab next    I or Esc close", 40.0f, 24.0f, Color::White());
            for (int i = 0; i < 3; ++i)
            {
                if (!panels[i])
                    continue;
                const float originX = 40.0f + static_cast<float>(shown) * 220.0f;
                renderBackend.DrawText(titles[i], originX, 56.0f, Color::White());
                const bool active = (shown == inventoryPanel);
                const JigsawGrid& grid = panels[i]->grid;
                constexpr float kCell = 28.0f;
                for (int y = 0; y < grid.height; ++y)
                {
                    for (int x = 0; x < grid.width; ++x)
                    {
                        RectF cell{ originX + x * kCell, 84.0f + y * kCell, kCell - 2.0f, kCell - 2.0f };
                        Color fill{ 0.12f, 0.12f, 0.14f, 1.0f };
                        const auto& slot = grid.slots[static_cast<std::size_t>(y * grid.width + x)];
                        if (slot.occupied && slot.itemIndex >= 0
                            && slot.itemIndex < static_cast<int>(panels[i]->items.size()))
                            fill = kindColor(panels[i]->items[static_cast<std::size_t>(slot.itemIndex)].kind);
                        renderBackend.DrawFilledRect(cell, fill);
                        if (active && x == inventoryCursorX && y == inventoryCursorY)
                        {
                            RectF mark = cell;
                            mark.x += 2.0f;
                            mark.y += 2.0f;
                            mark.width -= 4.0f;
                            mark.height -= 4.0f;
                            renderBackend.DrawFilledRect(mark, Color{ 1.0f, 1.0f, 1.0f, 0.35f });
                        }
                    }
                }
                ++shown;
            }

            const char* hovered = "Empty";
            if (inventoryPanel >= 0 && inventoryPanel < shown)
            {
                int seen = 0;
                for (int i = 0; i < 3; ++i)
                {
                    if (!panels[i])
                        continue;
                    if (seen == inventoryPanel)
                    {
                        const JigsawGrid& grid = panels[i]->grid;
                        if (inventoryCursorX >= 0 && inventoryCursorY >= 0
                            && inventoryCursorX < grid.width && inventoryCursorY < grid.height)
                        {
                            const auto& slot = grid.slots[static_cast<std::size_t>(
                                inventoryCursorY * grid.width + inventoryCursorX)];
                            if (slot.occupied && slot.itemIndex >= 0
                                && slot.itemIndex < static_cast<int>(panels[i]->items.size()))
                                hovered = ItemKindLabel(panels[i]->items[static_cast<std::size_t>(slot.itemIndex)].kind);
                        }
                        break;
                    }
                    ++seen;
                }
            }
            renderBackend.DrawText(hovered, 40.0f, 420.0f, Color::White());
        }

        if (questJournalOpen)
        {
            const float lineCount = questLines.empty() ? 1.0f : static_cast<float>(questLines.size());
            const float panelHeight = 110.0f + 22.0f * lineCount;
            RectF panel{ 280.0f, 160.0f, 760.0f, panelHeight };
            renderBackend.DrawFilledRect(panel, Color{ 0.08f, 0.08f, 0.1f, 0.92f });
            renderBackend.DrawText("Quest journal", 310.0f, 180.0f, Color::White());
            float lineY = 214.0f;
            if (questLines.empty())
            {
                renderBackend.DrawText("No active quest", 310.0f, lineY, Color::White());
                lineY += 22.0f;
            }
            else
            {
                for (const std::string& questLine : questLines)
                {
                    renderBackend.DrawText(questLine, 310.0f, lineY, Color::White());
                    lineY += 22.0f;
                }
            }
            renderBackend.DrawText("Turn finished quests in at the trader who gave them.  J or Esc close",
                310.0f, lineY + 16.0f, Color::White());
        }

        if (debugOverlayState.IsVisible())
        {
            RectF bgRect;
            bgRect.x = 4.0f;
            bgRect.y = 4.0f;
            bgRect.width = 420.0f;
            bgRect.height = 240.0f;

            Color bgColor;
            bgColor.r = 0.0f;
            bgColor.g = 0.0f;
            bgColor.b = 0.0f;
            bgColor.a = 0.7f;

            renderBackend.DrawFilledRect(bgRect, bgColor);

            debugOverlayRenderer.SetOrigin(bgRect.x + 4.0f, bgRect.y + 4.0f);

            const float columnWidth = 260.0f;
            const float maxHeight = static_cast<float>(windowHeight) - 16.0f;
            debugOverlayRenderer.SetLayout(columnWidth, maxHeight);
            debugOverlayRenderer.SetLineHeight(14.0f);

            debugOverlayRenderer.Render(debugOverlayState);
        }

        renderBackend.EndFrame();

        if (deathLatched && !quitApplication)
        {
            const bool confirm = inputSource.GetState().confirm;
            if (!confirm)
                deathConfirmArmed = true;
            else if (deathConfirmArmed)
            {
                playerDiedThisRaid = true;
                running = false;
            }
        }

        if (!deathLatched && !quitApplication && flowState.restartRequested)
        {
            playerDiedThisRaid = true;
            running = false;
        }

        if (!quitApplication && reachedExitThisFrame && !flowState.restartRequested && !deathLatched && !extractedThisRaid)
        {
            extractedThisRaid = true;
            survivedTimer = 2.2f;
            Zorb::Core::LogInfo("[RAID] Extracted successfully");
        }
    }

    if (quitApplication)
    {
        audioBackend.StopAllSounds();
        GrantRaidQuestRewards(extractionMeta, false);
        RaidOutcome aborted{};
        aborted.type = RaidOutcomeType::Aborted;
        return aborted;
    }
    if (auto* h = registry.GetComponent<Health>(player))
    {
        hubHealth = *h;
        hubHealthInitialized = true;
    }
    if (auto* st = registry.GetComponent<StatusEffects>(player))
    {
        hubStatus = *st;
    }

    constexpr float kHubRestHours = 8.0f;
    ApplyHubRest(hubHealth, hubStatus, kHubRestHours);

    RaidOutcome outcome = MakeRaidOutcomeFromExitFlags(
        /*reachedExtractionTile=*/extractedThisRaid,
        /*playerDied=*/playerDiedThisRaid
    );

    StashTransferResult transfer{};

    if (auto* attrs = registry.GetComponent<RpgAttributes>(player))
    {
        rpgStateAttrs = *attrs;
    }
    if (auto* prog = registry.GetComponent<RpgProgression>(player))
    {
        rpgStateProg = *prog;
    }
    if (auto* perks = registry.GetComponent<OwnedPerks>(player))
    {
        rpgStatePerks = *perks;
    }

    if (outcome.type == RaidOutcomeType::Extracted)
    {
        if (auto* inv = registry.GetComponent<Inventory>(player))
        {
            BuildStashTransferFromInventory(inv->items, transfer);
        }
    }

    audioBackend.StopAllSounds();
    if (extractedThisRaid)
        extractionMeta.credits += static_cast<int>(raidTimeLeft);
    GrantRaidQuestRewards(extractionMeta, outcome.type == RaidOutcomeType::Extracted);
    RefreshTraderQuests(extractionMeta);
    ApplyRaidOutcomeToMeta(extractionMeta, outcome, transfer);
    Zorb::Demo::LogRaidEnd(raidConfig, outcome, transfer);

    return outcome;
}