# Building WARVA

This is the Sprint 1 walking skeleton: a GLFW/OpenGL 3.3 window, a fixed
1/60 s game loop, an isometric floor, click-to-move, and depth-sorted
placeholder sprites.

## Prerequisites

### Windows (target platform)

- Windows 10/11 x64
- Visual Studio 2022 Build Tools with **Desktop development with C++**
- CMake 3.21 or newer
- Git

### Linux (optional, for quick testing)

- A C++17 compiler
- CMake 3.21+
- X11 development headers (or Wayland)
- OpenGL development headers

GLFW and GLM are downloaded automatically on the first configure. The
versions are pinned in `CMakeLists.txt`. GLAD, `stb_image`, and
`stb_truetype` are vendored in `third_party/`, so the runtime build has no
external asset dependency.

## Windows build

The `Visual Studio 17 2022` generator is only available in a Windows CMake
installation. If you are on Linux, use the Linux build section below instead.

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
.\build\Debug\warva.exe
```

For the release build:

```powershell
cmake --build build --config Release
.\build\Release\warva.exe
```

## Linux build

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
./build/warva
```

Run the logic tests with:

```bash
ctest --test-dir build --output-on-failure
```

## Controls

- **WASD** or the **arrow keys** move the staff character in screen space.
- Hold **Shift** while moving to sprint.
- **Left-click** a free tile to walk there.
- Hover a table to see its name and availability.
- **F11** toggles fullscreen; **ESC** closes the game.
- Red highlight means the tile is occupied by a table, prop, or another character.
- The window title shows the current FPS.

## What this skeleton already demonstrates

- OpenGL 3.3 Core context and GLAD loading (`WV-003`).
- Fixed-timestep update with an accumulator, independent of render FPS.
- Isometric tile projection and inverse screen-to-tile conversion.
- WASD/arrow movement with collision sliding, click-to-move, hover, and sprint (`WV-005`).
- Procedural character atlas: four chibi characters and two-frame walk (`WV-030` placeholder).
- Animated Start scene converted from the project's MP4 and embedded for offline playback, plus Mulai, Cara Bermain, Kredit, and Keluar.
- Gohu Pixel TrueType UI rendered after scene pixelation, with actual glyph measurements and mixed-case text.
- Title PNG and font embedded into the executable by CMake; no runtime asset files or network connection required. Sources and font license are in `assets/`.
- Warm Indonesian warung scene: wooden floor, batik rugs, red-and-cream awning, menu board, plants, barrels, crates, string lights, and dust motes.
- Sprite batch, alpha blending, `GL_NEAREST` filtering, and a 2x pixelation pass.
- Depth sorting by foot position with stable layer/id tie-breakers (`WV-007`).
- Letterboxed 1280x720 virtual resolution on window resize.
- F11 fullscreen toggle, ESC to quit, and automatic pause when the window loses focus.
- A small logic test target for isometric math.

## Not implemented yet

- Remaining gameplay/portrait PNG atlases and audio embedding.
- Real character art (`WV-029`, `WV-030`).
- Customer, order, cooking, cashier, and parking logic (`S2`/`S3`).
- Pathfinding around obstacles; the player currently walks in a straight line.

## Source layout

| Path | Responsibility |
| --- | --- |
| `src/App.*` | Window, OpenGL context, main loop, shutdown. |
| `src/Input.*` | Mouse position, click, hold, WASD/arrow axes, sprint, virtual-screen mapping. |
| `src/World.*` | Grid, characters, tables, props, movement, collision, hover state. |
| `src/Renderer.*` | Procedural pixel-art atlas, warung scene, HUD, pixelation pass. |
| `src/Shader.*` | Shader compile/link wrapper with error reporting. |
| `src/Texture.*` | RGBA texture creation and PNG loading via `stb_image`. |
| `src/Iso.h` | Isometric coordinate conversion. |
| `tests/test_iso.cpp` | Coordinate round-trip checks. |
