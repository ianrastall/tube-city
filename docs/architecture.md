# Tube City architecture

## Stack

The native window and view models use Titania's pinned C++23 and Qt 6.12 Widgets toolchain. Rust owns route data, lane transitions, scoring and the 120 Hz ride simulation. CMake and Ninja build its static library through locked Cargo in both Titania presets. MSVC 14.52, the Windows SDK and Inno Setup 6 supply the local build and installer.

| Layer | Responsibility |
| --- | --- |
| `core/route` | Qt-free Rust route, branching, acceleration, pill collection and scoring |
| `core` | Internal C header and typed C++ wrappers over the Rust static library |
| `core_c` | Versioned C99 interface in `tubecity_c.dll` for external callers |
| `cli` | Uses the same core with `--route`, `--replay` and `--version` |
| `viewmodels` | Qt Core/Gui presentation state, commands and asynchronous records |
| `app` | Qt Widgets, shared Titania theme, QPainter maps and a Direct3D 11 viewport |

The GUI and CLI call the core in-process. The internal C interface transfers fixed-layout snapshots to caller-owned memory, catches Rust panics and destroys each opaque ride on the side that allocated it. The versioned external DLL exposes release version and route metadata.

### 3D renderer

The ride uses the public Direct3D 11 and DXGI APIs inside a native `QWindow` hosted by Qt Widgets. That keeps the window, menus, HUD and map in Titania and gives the renderer direct control of the swap chain and WARP fallback. The Windows SDK compiles Shader Model 5 at build time. [Qt window containers](https://doc.qt.io/qt-6.12/qwidget.html#createWindowContainer) · [Direct3D 11 swap chains](https://learn.microsoft.com/en-us/windows/win32/direct3d11/overviews-direct3d-11-devices-create-swap-chain)

One worker generates each 144 m scenery and tube chunk. The viewport retains a bounded window of nearby GPU mesh buffers and draws opaque objects before the transparent tube panels. Four equirectangular PNGs decode on a worker and upload together as a texture array. The renderer blends sky and lighting as the route crosses district boundaries. Hardware rendering uses sky reflections on glass and water, and compatible hardware gets 4× multisampling. WARP uses the same skies and a reduced pixel budget. Graphics initialization failure pauses the ride and leaves the route map available. [Sky textures and prompts](sky-textures.md)

The viewport and heading-up minimap sample the same tube centerline. The route specifies the lane groups, the minimap and HUD identify each destination, and the viewport applies the same destination palette. A separate WASAPI worker synthesizes quiet stereo PCM and sends it to the default Windows output. The game runs even when an audio endpoint is absent.

### Records

At a completed stop, compare score and elapsed milliseconds independently. A background task merges both maxima/minima with the saved pair under an application-local file lock. It writes one settings value and finishes before normal application close. The record key includes the course revision.

### Windows delivery

Target Windows 11 x64 first. Verify the full ride on a clean x64 install with integrated graphics. Test Windows on Arm under x64 emulation before advertising support. Keep release notices and corresponding Qt source information with the package. [Qt for Windows](https://doc.qt.io/qt-6.12/windows.html) · [Windows 11 on Arm emulation](https://learn.microsoft.com/en-us/windows/arm/apps-on-arm-x86-emulation)

The app's AppUserModelID is `Titania.TubeCity`. Settings live under `HKCU\Software\Titania\Tube City`. Main-window geometry is read and written through the shared settings worker. See [third-party dependencies](../THIRD_PARTY.md) for licenses.
