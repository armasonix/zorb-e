# render/

Rendering abstractions and concrete SDL2-based rendering backend.

Responsibilities:
- Define render backend interfaces (`IRenderBackend`) for drawing tiles, sprites, and text.
- Provide SDL2-based implementation (`SDL2RenderBackend`) for the demo.
- Implement camera logic (`Camera2D`) and renderers:
  - Tile map rendering (walls, floors, fog-of-war).
  - Entity sprite rendering.
  - Debug overlay text rendering on top of the game.

Allowed dependencies:
- Standard library.
- SDL2 for the concrete backend.
- `core/` for debug overlay state and world time.
- `world/` for tile map and FOV structures.

Not allowed:
- Direct dependencies on `gameplay/` systems or components.
- Making gameplay decisions; rendering should only visualize already computed state.

---