# Zorb Engine - Architecture and Subsystems

## 1. Goals and Limitations

**Genres:** Roguelike / Survival / Extraction / RPG
**Type:** 2D game engine, component-based, with ECS support.

Main Goals:

- A self-contained engine without a hard dependency on a specific game framework.
- Component-oriented architecture (Entity Component System).
- Clear separation of subsystems (single responsibility).
- Extensive use of design patterns (Strategy, Observer, Command, Factory, State, Singleton/Service Locator - where appropriate).
- Development using **TDD (GoogleTest)**.
- Ease of maintenance and extension.

Limitations and assumptions:

- Initial target platform: Windows + Visual Studio 2022.
- Initially, the focus will be on gameplay logic and ECS; rendering and other subsystems will be added gradually.
- An external backend (SDL2 + OpenGL or DirectX) will be selected for rendering/window/input, but this will be a separate task.

---

## 2. Principles of architecture

- **Componentization**: Data and behavior are separated into components and systems.
- **Loose coupling**: Subsystems communicate through clearly defined interfaces and events.
- **RAII and security**: Resource management via RAII, smart pointers, and clear ownership.
- **TDD**: any new functionality starts with tests.
- **Explicit**: minimum hidden magics, maximum readability.

---

## 3. Zorb Engine Core Subsystems

### 3.1. Core

**Responsibility:**

- Basic engine information (name, version).
- General workflow (initialization, update, shutdown) - later.
- Time and timers.
- Logging, assertions, diagnostics.
- Basic services (service locator / dependency injection - where needed).
**Patterns:** Singleton/Service Locator, Facade, Observer.

---

### 3.2. ECS (Entity Component System)

**Responsibilities:**

- Entity ID management.
- Component storage (sparse set/registry approach).
- Registration and execution of systems in a specific order.
- World/scene context: a set of entities, components, and systems.
**Patterns:** Component, System, Strategy, Observer.

---

### 3.3. Rendering (2D)

**Responsibility:**

- Window, graphics context.
- Basic 2D rendering: sprites, tiles, text.
- Cameras, layers.
**Patterns:** Facade, Strategy (various backends: OpenGL / DirectX), Flyweight (texture spheres).
**Note:** The specific backend (SDL2 + OpenGL / DirectX) will be chosen in a separate research task.

---

### 3.4. Resources / Asset Management

**Responsibilities:**

- Loading and managing resources (textures, fonts, sounds, configs).
- Caching, reuse, and lifetime of resources.
- Formats: simple (JSON/INI/YAML for configs).
**Patterns:** Factory, Resource Manager, Flyweight.

---

### 3.5. Input

**Responsibilities:**

- Collecting keyboard, mouse, and gamepad events.
- Abstraction: actions/commands instead of raw keys.
- Key remapping will be possible in the future.
**Patterns:** Command, Observer.

---

### 3.6. Audio

**Responsibilities:**

- Playing sound effects and music.
- Managing volume and sound groups.

---

### 3.7. Physics / Collision (2D)

**Responsibilities:**

- Simple 2D collision (AABB, tilemap).
- Entity movement, basic physics.

---

### 3.8. Scene / World Management

**Responsibilities:**

- Scenes/levels, transitions between them (menus, game, lobby, etc.).
- Scene lifecycle: loading, active state, unloading.
- Coordination of ECS worlds at the scene level.

---

### 3.9. Gameplay / Logic

**Responsibilities:**

- High-level systems: AI, inventory, quests, crafting, character progression, etc.
- These systems will be built on top of the ECS and core subsystems.

---

### 3.10. Persistence / Save & Load

**Responsibilities:**

- Serialization of world/character state.
- Save format (most likely JSON/binary).

---

### 3.11. Tools / Debug

**Responsibilities:**

- Debug console, overlay.
- Logs, profiling.
- Future content editor (possibly a separate application using the engine core).

---