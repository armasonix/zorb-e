# gameplay/

High-level game logic and systems built on top of ECS and world data.

Responsibilities:
- Gameplay components and systems:
  - Combat, damage, death, enemy AI stubs.
  - Survival (hunger, thirst, diseases, status effects).
  - RPG (attributes, progression, perks, derived stats).
  - Extraction loop: hub, stash, raid loadout, location selection, pre-raid dice gate.
- Gameplay-facing debug overlay builders that expose gameplay state (HP, inventory, survival, RPG, raid dice).
- Prefabs and rules for enemies, items, loot, survival supplies.

Allowed dependencies:
- `core/` (time, logging, raid dice, debug overlay state, run metadata).
- `ecs/` (EntityId, Registry, SystemScheduler).
- `world/` (dungeon layout, tile map, spawn points).

Not allowed:
- Direct dependencies on SDL2 or platform-specific APIs.
- Direct coupling to demo entry (`main.cpp`); gameplay should be reusable outside the current demo.

---