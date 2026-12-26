# ecs/

Entity Component System core:

- `EntityId`, `EntityManager`.
- `Registry` for component storage.
- `SystemScheduler` for system updates.

Allowed dependencies:
- Standard library.
- `core/` if necessary.

Not allowed:
- Dependencies on `gameplay/`, `render/`, `input/`, `audio/`, or demo.