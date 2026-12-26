# Zorb Engine

2D / 2.5D game engine for roguelike / survival / extraction / RPG.

## Project goals

- A self-contained, component-based engine with ECS.
- Genre support: roguelike, survival, extraction, RPG.
- Development via **Test Driven Development (TDD)**.
- Clear module boundaries and phased roadmap (`docs/master-roadmap.md`).

## Technologies

- Language: **C++20**
- IDE: **Microsoft Visual Studio 2022**
- Platform: **SDL2** (+ optional **OpenGL 3.3** render backend)
- Tests: **GoogleTest**

## Repo structure

- `src/ZorbEngine/` - engine library (core, ECS, world, gameplay, render, input, audio, platform).
- `demo/ZorbEngine.Demo/` - extraction demo (Hub -> raid loop).
- `tests/ZorbEngine.Tests/` - GoogleTest suite.
- `resources/` - fonts and other assets (copied to demo output on build).
- `docs/` - architecture and phase roadmaps.
- `external/` - vendored SDL2 and SDL2_ttf.

## Build and test

Open `ZorbEngine.sln`, build **Debug|x64**, run `ZorbEngine.Tests` or:

```text
msbuild ZorbEngine.sln /p:Configuration=Debug /p:Platform=x64
x64\Debug\ZorbEngine.Tests.exe
```

## Documentation

- [Architecture overview](docs/architecture-overview.md)
- [Render backend](docs/render-backend.md)
- [Master roadmap](docs/master-roadmap.md)