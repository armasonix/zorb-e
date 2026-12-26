# Zorb Engine - High-Level Roadmap (15 Phases)

This document is the **canonical high-level roadmap** for Zorb Engine.

---

## Phase 1 - Engine Skeleton & Test Harness (done)

**Status:** DONE

Core goals:

- Minimal engine identity: `Engine::GetName`, `Engine::GetVersion`.
- Project structure: `ZorbEngine`, `ZorbEngine.Tests`, `ZorbEngine.Demo`.
- PCH, build setup, CI-friendly test layout.
- GoogleTest integration and first sanity tests.

Result: solid foundation to build everything in TDD style.

---

## Phase 2 - ECS Core, World & Basic Movement (done)

**Status:** DONE

Core goals:

- ECS foundations:
  - `EntityId`, `EntityManager`, `Registry`, `SystemScheduler`.
- World representation:
  - `TileMap` with walkability.
- Platform & render stubs:
  - SDL2 window, `IWindow`, `IRenderBackend` (+ SDL2 implementation).
- Basic gameplay:
  - Player entity with `Position` / `Velocity`.
  - `PlayerControlSystem` + `LocomotionSystem` + `CollisionSystem`.

Result: a player walking inside a simple room without going through walls.

---

## Phase 3 - Enemies, Combat & Basic HUD (done)

**Status:** DONE

Core goals:

- Combat data:
  - `Health`, `Damage`, `Faction`, `DeadTag`.
- Systems:
  - `DamageSystem`, `DeathSystem`.
  - `PlayerAttackSystem` (melee), `EnemyAttackSystem`.
  - Simple AI: `ChasePlayerSystem`.
- HUD:
  - Player HP display, basic Game Over flow.
- Audio:
  - `IAudioBackend`, `FakeAudioBackend`, optional `SDLAudioBackend` stubs.

Result: first combat slice - player vs enemies, visible HP, death & Game Over.

---

## Phase 4 - Items, Inventory & Game Flow (done)

**Status:** DONE

Core goals:

- Items:
  - `Item`, `ItemKind`, `GroundItemTag`, prefabs for ground items.
- Inventory:
  - `Inventory` component, `PickupSystem`.
- Consumables:
  - `HealthPotion`, `ConsumableSystem` (use-on-key).
- Weapons:
  - `WeaponSlot` / equip & `WeaponEquipSystem`, damage scaling.
- HUD extensions:
  - Minimal indication of items/inventory state.
- Game Flow:
  - `GameFlowSystem`: Game Over, restart on key, integration with demo.

Result: basic loot loop - pick up items, heal, strengthen, die, restart.

---

## Phase 5 - Procedural Dungeon & Level Progression (done)

**Status:** DONE

Core goals:

- Dungeon layout:
  - `DungeonLayout`, `Room`, `RoomType`, `CorridorConnection`.
  - `DungeonGenerator` (chain of rooms + corridors).
- Tile map building:
  - `BuildTileMapFromLayout` -> `TileMap`.
- Run/level metadata:
  - `RunMetadata`, run index, seeds, depth.
- Spawning:
  - Player in Start-room, enemies in other rooms, basic loot placement.
  - Exit-room tile as extraction point.
- Demo integration:
  - Level progression (depth++), restart whole run, reuse seeds.

Result: A scaled run through a procedural dungeon with level transitions.

---

## Phase 6 - Visibility, FOV & Basic Lighting (done)

**Status:** DONE

Core goals:

- Tile-based **Field of View** around the player.
- **Fog-of-war**:
  - never seen / explored / currently visible.
- Rendering:
  - Tiles and entities are drawn only in FOV.
  - Explored-but-not-visible - darkened.
- Basic lighting:
  - Light from player (radius).
  - Preparing for multiple light sources in the future.
- Integration:
  - Works with procedural dungeons and existing demo loop.

Result: A classic roguelike exploration game set in a dark dungeon..

---

## Phase 7 - Survival Core Systems (done)

**Status:** DONE

Core goals:

- Survival stats:
  - Hunger, Thirst, Fatigue, Temperature (or similar).
- Status effects:
  - Poisons, diseases, bleeding, etc.
- Time & environment:
  - Simple time-of-day and environment controller hooks.
  - Basic weather hooks (rain, cold, heat) affecting survival stats.
- Items:
  - Food, water, meds, bandages with effects on survival stats.

Result: The run becomes not only a combat race, but also a survival one.

---

## Phase 7A - Survival Completion (Core Systems) (done)

**Status:** DONE

## Phase 7B - Debug Overlay MVP (done)

**Status:** DONE

---

## Phase 8 - RPG Character, Attributes & Progression (done)

**Status:** DONE

Core goals:

- Character sheet:
  - Base attributes (STR/DEX/INT/etc.).
  - Derived stats (damage, evasion, crit, carry weight, etc.).
- Experience & leveling:
  - XP, levels, attribute/perk points.
- Skill/perk tree:
  - Simple data-driven layout of perks/skills.
- Item integration:
  - Weapons/armor/consumables scale via attributes & perks.

Result: A real RPG skeleton, builds, character progression.

---

## Phase 9 - Raid Dice, Scenario Modifiers & Perk-based Adjustments (done)

**Status:** DONE

Core goals:

- Raid entry dice:
  - Roll **2d20** at the start of each raid / dungeon depth.
  - Combine raw dice result with build-based modifiers into an effective score.
- Scenario tiers:
  - Map the effective total to tiers: **Catastrophic / Hard / Normal / Favorable / Jackpot**.
  - Each tier drives enemy intensity, loot quantity/quality, and survival pressure.
- Perk & item influence:
  - Character perks (later also item perks/loadout) apply **positive or negative modifiers** to the dice total.
  - Builds can tilt luck in their favor or risk cursed runs with worse outcomes.
- Procedural integration:
  - Feed raid modifiers into dungeon generation and tuning:
    - enemy count / HP / damage,
    - loot density & tier bias,
    - survival decay multipliers.
  - Expose all raid info (raw roll, modifiers, tier, resulting multipliers) in the **Debug Overlay**.

Result: A DnD-style **pre-raid fortune roll** that makes each run feel unique and tightly linked to the players character build.

---

## Phase 10 - Extraction Loop & Safe Hub (done)

**Status:** DONE

Core goals:

- Safe hub & meta loop:
  - Non-combat base between raids with no survival pressure.
  - Persistent meta state so multiple raids can be chained in a single session.
- Stash & jigsaw inventory:
  - Large out-of-raid stash with Tetris-style grid.
  - Items keep their physical footprint across stash and all raid containers.
- Raid loadout & containers:
  - Fixed equipment layout (head, chest, rig, hands, legs, feet, primary/secondary/melee weapons).
  - Container slots for pockets, chest rigs, and backpacks, each with their own grid capacity.
- Location selection & raid dice gate:
  - Choose a location (City Streets, Forest, Warehouse, ...) rather than explicit difficulty.
  - Explicit Roll the Dice? step that runs the Phase 9 raid dice pipeline before entering the dungeon.
- Extraction & persistence:
  - Extraction points that transfer loot from raid containers to stash using jigsaw rules.
  - Clear death penalties: raid loot/loadout is lost while stash remains intact.
- Recovery between raids:
  - Hub rest that gradually restores health and status effects earned during raids.

Result: A full **extraction roguelike loop** where you manage long-term stash and loadouts in a safe hub, gamble on raid dice, and risk everything on making it to extraction.

## Phase 11 - Core Refactor, Performance & Save/Load

**Status:** DONE

Core goals:

- Large-scale refactor / cleanup:
  - Revisit ECS boundaries, naming, folder structure.
  - Remove duplication, stabilize public APIs.
- Performance:
  - Basic profiling, hot-path optimizations.
  - ECS memory layout / iteration improvements where needed.
- Save/Load infrastructure:
  - Core serialization for world state, run metadata, player build, stash.
- Testing:
  - Harden tests around core subsystems after refactor.

Result: a cleaner, faster, and more maintainable base for "heavy" systems (AI, dialogs, Lua, advanced graphics).

---

## Phase 12 - Advanced AI, Encounters & Stealth

**Status:** DONE

Core goals:

- AI states & behaviors:
  - Patrol, chase, search, flee, group aggression.
- Perception:
  - Vision/hearing hooks that reuse FOV and environment.
- Encounter design:
  - Basic encounter templates (ambush, patrol groups, mini-boss).
- Early stealth:
  - Conditions where player can avoid detection (darkness, noise level hooks).

Result: smarter and more interesting opponents and situations, not just go to the player.

---

## Phase 13 - Dialogue, Quests & Narrative Systems

**Status:** PARTIAL

Core goals:

- Dialogue system:
  - Nodes, choices, conditions, simple scripting hooks.
- Quest system:
  - Objectives, triggers, state tracking, rewards.
- Data model:
  - Definitions for NPCs, items, locations used in dialogues/quests.
- Integration:
  - Quests are tied to extraction, hub, survival, and RPG systems..

Result: narrative layer - goals, quests, characters and context.

---

## Phase 14 - Rendering 2.5D: Layers, Isometric, Shaders & VFX

**Status:** PARTIAL

Core goals:

- Render layers:
  - i. background (ground/floor)  
  - ii. low objects (lying/low props)  
  - iii. characters/creatures  
  - iv. tall objects (walls/trees/etc.)  
  - v. effects & UI overlays
- Z-order / depth sorting:
  - Deterministic draw order based on layer + position.
- Coordinate transforms:
  - Support for **isometric projection** (grid -> iso).
- Advanced shaders:
  - Basic lighting shaders, color grading, tints.
  - Weather/effects hooks (rain/snow/fog).
- VFX and destruction:
  - Simple particle/explosion effects.
  - Destructible props hooked into render + gameplay.

Result: visually a much more lively and expressive 2D/2.5D world.

---

## Phase 15 - Tools, Modding & Final Polish

**Status:** PLANNED

Core goals:

- Dev tools:
  - Debug console, entity inspector, simple level/room editor.
  - Basic profiler overlay / counters.
- Modding hooks:
  - Package format, content discovery, override rules.
- UX & polish:
  - Input settings, small usability improvements.
  - Final pass on error handling, logging, docs.
- Documentation:
  - High-level architecture overview.
  - Guides for adding content, scripts, and systems.

Result: developer-friendly Zorb Engine version: not just the core, but also the ecosystem around it.

---

