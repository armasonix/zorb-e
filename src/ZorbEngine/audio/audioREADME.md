# audio/

Audio backend interfaces and implementations.

Responsibilities:
- Define an abstract audio backend interface used by gameplay systems (e.g., play SFX, music, control volume).
- Provide SDL2-based implementations (`SDLAudioBackend`) for the demo.
- Keep audio concerns isolated from gameplay logic and ECS internals.

Allowed dependencies:
- Standard library.
- SDL2 (or other audio libraries) for concrete backend implementations.
- `core/` for logging or timing utilities, if needed.

Not allowed:
- Direct dependencies on `gameplay/` types or demo-specific code.
- High-level game rules or state; audio should react to events, not encode gameplay logic.

---