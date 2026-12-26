# Module Ownership & Dependencies

This document formalizes module boundaries for the ZorbEngine solution, as prepared in Phase 11 (Issue #134).

## Solution Layout

- `src/ZorbEngine` - engine core and gameplay modules.
- `tests/ZorbEngine.Tests` - unit and integration tests.
- `demo/ZorbEngine.Demo` - demo application entry point (currently just `main.cpp`).
- `docs` - design docs.
- `external` - third-party libraries (SDL2, SDL2_ttf, GoogleTest).
- `resources` - assets used by the demo (fonts, etc.).

## Engine Modules (src/ZorbEngine)

- `core/`
  - Responsibility: time (`Time`, `WorldTime`), logger, game loop, raid dice & modifiers, run metadata, debug overlay state/builders.
  - May depend on: standard library, minimal platform abstractions if needed.
  - Must NOT depend on: `gameplay/`, demo, SDL2 directly.
- `ecs/`
  - Responsibility: `EntityId`, `EntityManager`, `Registry`, `SystemScheduler`.
  - May depend on: `core/` types if absolutely necessary, but not on gameplay or rendering.
  - Must NOT depend on: `gameplay/`, `render/`, `input/`, `audio/`, demo.
- `world/`
  - Responsibility: dungeon layout & generator, tile map, FOV grid, spawn points.
  - May depend on: `core/`, `ecs/`.
  - Must NOT depend on: `gameplay/` systems, demo.
- `gameplay/`
  - Responsibility: gameplay systems and data (combat, survival, RPG, extraction, hub/raid loop, debug overlay builders that expose gameplay state).
  - May depend on: `core/`, `ecs/`, `world/`.
  - Must NOT depend on: demo or platform-specific SDL2 types.
- `render/`
  - Responsibility: rendering abstraction (`IRenderBackend`), camera, tile/entity rendering, debug overlay rendering.
  - May depend on: `core/` (for overlay state), `world/` (for tile maps, FOV), but not on `gameplay/` logic.
- `input/`
  - Responsibility: input state abstraction and SDL2-based input source for the demo.
  - May depend on: SDL2, but only through an abstraction (`InputState`, `IInputSource`).
- `audio/`
  - Responsibility: audio backend interface and SDL2-based implementation.
  - May depend on: SDL2_mixer or similar, but remain behind an interface usable by gameplay systems.
- `platform/`
  - Responsibility: window and platform abstraction (`IWindow`, `SDL2Window`).
  - May depend on: SDL2, but not on gameplay.

## Tests (tests/ZorbEngine.Tests)

- Tests are currently flat in the project root but grouped by file name prefixes:
  - `Core*Tests.cpp` - tests for `core/`.
  - `Ecs*Tests.cpp` - tests for `ecs/`.
  - `World*Tests.cpp` - tests for `world/`.
  - `Gameplay*Tests.cpp` - tests for `gameplay/`.
  - `Render*Tests.cpp` - tests for `render/`.
  - `Input*Tests.cpp`, `Audio*Tests.cpp`, etc.

This naming convention is sufficient for Phase 11. Future phases may reorganize tests into subfolders mirroring the engine modules, but that is not required for Issue #134.