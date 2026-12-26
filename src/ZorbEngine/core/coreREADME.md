# core/

Core engine types and services shared across the engine:

- Time (`Time`, `WorldTime`).
- Logging.
- Game loop helpers.
- Raid dice, raid modifiers, run metadata.
- Debug overlay state and builders (data only, no direct rendering).

Allowed dependencies:
- Standard library.
- Platform abstractions if strictly needed.

Not allowed:
- Direct dependencies on `gameplay/`, demo, or SDL2-specific types.