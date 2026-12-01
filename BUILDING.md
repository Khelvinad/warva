# Building WARVA

WARVA is a single-shift 3D warung prototype built directly on GLFW and
OpenGL 3.3. A perspective camera looks down on the warung and its parking
lot; customers sit, order, and wait for the staff. Click a customer once their
order bubble appears and the staff walks over to serve them. Customers arrive
by motorcycle or car, park, and walk to a table. After eating, they pay Rp2,000
to the attendant and drive back to the street in the same vehicle.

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

```powershell
cmake -S . -B build
cmake --build build
.\build\warva.exe
```

With the Visual Studio generator instead:

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Debug
.\build\Debug\warva.exe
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

- **Left-click** a customer whose **PESANAN!** bubble is showing. The staff
  walks to the table automatically; a new customer is served once the staff
  arrives.
- **R** restarts the shift once the result screen is shown.
- **ESC** returns to the main menu during a shift, and closes the game from
  the menu.
- **F11** toggles fullscreen.
- The game pauses automatically when the window loses focus.

## The shift loop

- 90 seconds, 100 coin target, 20 coins per delivered order.
- Customers arrive when a table and a parking bay are free. Their order
  takes 3 seconds to prepare once they sit.
- A **PESANAN!** bubble marks a ready order. Patience is 16 seconds from the
  moment the customer sits; losing a customer costs one reputation.
- The attendant says **MAS, 2 RIBU MAS** and collects Rp2,000 from each customer
  who finishes eating. The HUD and results show parking revenue in rupiah
  alongside the order coin total.
- Three reputation points. The shift is lost when reputation reaches zero or
  time runs out below the coin target. Once the warung closes, the results
  wait for customers to drive out.

## What this build already demonstrates

- OpenGL 3.3 Core context and GLAD loading (`WV-003`).
- Fixed-timestep update with an accumulator, independent of render FPS.
- Perspective 3D camera (`src/Camera.h`) with ground-plane picking for mouse
  input, plus a depth-tested scene render target.
- Procedural lit 3D geometry: warung building, tables, stools, counter,
  plants, barrels, crates, street lamp, trees, ground, and dusk sky.
- Low-poly characters with walk bobbing, palette colors, and simple shadows.
- A 3D parking lot with painted bays, parked vehicles, a cone, a booth, and a
  sign, plus an animated orange-vested parking attendant.
- Click-to-serve flow with walking staff, order bubbles, patience bars, and
  coins; leaving customers detour to the attendant and show a speech bubble.
- HUD and result overlay drawn in a separate UI pass over the pixelated scene.
- Menu background video/PNG, Pixelify Sans font, and assets embedded into the
  executable by CMake; no runtime asset files or network connection required.
- Letterboxed 1280x720 virtual resolution on window resize and a 2x pixelation
  pass for the pixel-art look.
- F11 fullscreen toggle and automatic pause when the window loses focus.
- A small logic test target for isometric math (`iso_math`).

## Not implemented yet

- Cashier, cooking stations, and table cleaning.
- Rush-hour events, upgrades, and additional levels.
- Detail character portraits and audio.
- Pathfinding around obstacles; characters currently walk in a straight line.

## Source layout

| Path | Responsibility |
| --- | --- |
| `src/App.*` | Window, OpenGL context, main loop, menu state, shutdown. |
| `src/Input.*` | Mouse position, click, hold, virtual-screen mapping, keyboard axes. |
| `src/World.*` | Shift state, customers, tables, props, serving, patience, coins. |
| `src/Camera.h` | Perspective camera, view/projection matrices, ground picking. |
| `src/Scene3D.*` | Lit 3D scene: shaders, environment, tables, characters, decals. |
| `src/Renderer.*` | Render targets, 3D scene pass, world labels, HUD, menu, pixelation. |
| `src/Shader.*` | Shader compile/link wrapper with error reporting. |
| `src/Texture.*` | RGBA texture creation and PNG loading via `stb_image`. |
| `src/Iso.h` | Virtual-screen helpers and isometric math (tests). |
| `tests/test_iso.cpp` | Coordinate round-trip checks. |

### Character-selection render capture

To capture the actual OpenGL selection screen and exit automatically after the
window has settled, run (requires a working desktop/OpenGL session):

```sh
WARVA_PREVIEW_CAPTURE=/tmp/warva-selection.ppm ./build/warva
```

The output is a PPM screenshot of the framebuffer, including letterboxing.
This opt-in diagnostic does not change normal startup behavior.
