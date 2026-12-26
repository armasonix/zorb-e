# world/

World representation and procedural dungeon structures.

Responsibilities:
- Dungeon data model (`DungeonLayout`) and generator (`DungeonGenerator`).
- Tile map representation (`TileMap`) and FOV-related data structures (`FovGrid`).
- Spawn points and markers for player, enemies, loot, and exits.
- World-level metadata that gameplay systems can query (room types, danger/loot tiers).

Allowed dependencies:
- Standard library.
- `core/` for run metadata or logging (where needed).
- `ecs/` only for simple helper types if strictly necessary (most of world should stay data-oriented).

Not allowed:
- Direct gameplay rules (combat, survival, RPG, extraction logic).
- Dependencies on render or input; world should be reusable as a pure data+generation layer.