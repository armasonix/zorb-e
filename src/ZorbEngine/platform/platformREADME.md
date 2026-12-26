# platform/

Windowing and platform abstraction layer.

Responsibilities:
- Define a window interface (`IWindow`) and related platform primitives.
- Provide SDL2-based implementation (`SDL2Window`) used by the demo.
- Isolate platform-specific code and lifecycle (window creation, message pump) from engine logic.

Allowed dependencies:
- Standard library.
- SDL2 and OS-level APIs as needed for window creation and event processing.

Not allowed:
- Dependencies on `gameplay/` or `world/` types.
- Embedding game rules; this layer should remain a thin platform abstraction.

---