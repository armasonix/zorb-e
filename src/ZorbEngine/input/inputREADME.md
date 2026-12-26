# input/

Input abstraction layer and SDL2-backed implementations.

Responsibilities:
- Define input state and high-level actions (movement, attack, pickup, toggle debug overlay, etc.).
- Provide an SDL2-based input source (`SDL2InputSource`) that fills the abstract input state from real events.
- Keep raw platform events (SDL key codes) separated from gameplay actions.

Allowed dependencies:
- Standard library.
- SDL2 for concrete input source implementations.
- `core/` only where strictly needed (e.g., logging).

Not allowed:
- Dependencies on `gameplay/` systems or components.
- Direct references to demo-specific flow; input should be reusable for any front-end.

---