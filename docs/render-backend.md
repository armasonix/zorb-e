# Render backend and platform for Zorb Engine

## 1. Requirements

Goal: Select a basic backend for window, input, and 2D rendering for Zorb Engine.

Requirements:
- 2D-focused (roguelike / survival / extraction / RPG).
- Good integration with Visual Studio 2022 and Windows.
- Cross-platform support is desirable for the future.
- Open source license, suitable for commercial projects.
- A low enough level of abstraction to build your own engine on top of it, not just a thin wrapper around someone else's.

Options under consideration:
- **SDL2**
- **SFML**
- **raylib**

---

## 2. Candidates

### 2.1. SDL2

**SDL (Simple DirectMedia Layer)** is a cross-platform multimedia library that provides access to windows, input, audio, and 2D rendering, and is often used as the bottom layer of game engines.
- License: **zlib** (very open source, can be used in proprietary/commercial projects, can be statically linked).
- Windows and Visual Studio 2022 support is good, with many tutorials and ready-to-use projects.
- Abstraction level: low-medium (ideal as a platform layer).
SDL3 has been available since early 2025, but SDL2 remains very mature and widely used. SDL3 is still new, and the ecosystem around it is just catching up.

### 2.2. SFML

**SFML (Simple and Fast Multimedia Library)** is a cross-platform C++ library that provides the `System`, `Window`, `Graphics`, `Audio`, and `Network` modules. It uses OpenGL internally, providing a convenient high-level 2D API.
- License: **zlib/png** (similarly, free for commercial projects).
- Official tutorials on Visual Studio integration are available.
- The level of abstraction is higher; SFML often acts as a mini-engine rather than just a platform.

### 2.3. raylib

**raylib** is a simple library for game programming, focused on learning and prototyping.
- License: **zlib/libpng** (also free).
- There are ready-made templates for Visual Studio 2022 and many guides on how to get Raylib working in VS2022.
- Approach: "minimal magic, just drawing and processing input."

---

## 3. Comparison from the Zorb Engine Perspective

### 3.1. Abstraction Layer

- **SDL2**:
- Provides a window, context, raw input, basic 2D rendering, and audio.
- Well suited as a **platform abstraction** layer on top of which to build your own ECS/Renderer/Scene.
- **SFML**:
- Already contains entities like `sf::Sprite`, `sf::Text`, `sf::View`, etc.
- For Zorb Engine, we risk turning the engine into a thin wrapper around SFML rather than a standalone architecture.
- **raylib**:
- The API is extremely simple, but it already offers quite a bit of an "opinion" on how to organize the rendering cycle and resource management.
- It's great for educational projects, but we're building a relatively serious architectural engine.

### 3.2. License and Commercial Use

All three libraries (SDL2, SFML, raylib) use zlib/zlib-like licenses, allowing free use in commercial and proprietary projects, provided basic conditions are met (preserving copyright/license in the source code, etc.).
License-wise, **all options are valid**.

### 3.3. Integration with Visual Studio 2022

- SFML and raylib have specific guides and templates for VS2022.
SDL is also often used with MSVC; documentation and installation examples for Windows are available in the official wiki.
All three versions work with VS2022 without any problems.

---

## 4. Solution

**Main backend for Zorb Engine:**

- Using **SDL2** as the base library:
- window and context;
- input (keyboard/mouse/gamepad);
- audio;
- simple 2D rendering via `SDL_Renderer` at startup.

Reasons:
- SDL2 is low-level, making it a good platform layer for our own ECS/Renderer/Scene.
- A very mature, widely used library with good documentation and a large number of examples.
- A free zlib license, suitable for both open source and potential commercial projects.

About SDL3:
- SDL3 is already stable (release 2025).
- We're starting with SDL2 as a more mature option, but we plan to create a separate issue in the future:
- *"Research: Migration to SDL3"*,
- where we'll assess the risks/benefits and plan for migration once the SDL3 ecosystem has stabilized a bit more.

---

## 5. Renderer and Platform Abstraction Strategy

To avoid coupling the entire engine directly to SDL2:

1. An **abstraction layer** will be introduced into the Zorb Engine, for example:
- `IRenderBackend` / `IRenderDevice` - an interface for 2D drawing (sprites, text, tiles).
- `IWindow` / `IPlatform` - an interface for windows and input events.
2. The specific SDL2 implementation will be packaged as a separate module, for example:
- `Zorb::Platform::SDL2Backend`.
3. This will allow:
- mocking the renderer/window in tests;
- adding other backends (e.g., pure DirectX or OpenGL) in the future without rewriting the entire engine.

**Important note:** In Issue #7, we are only **recording the design and selection**. 
Connecting SDL2 to the project, writing wrappers, and integration tests will be done in separate issues.