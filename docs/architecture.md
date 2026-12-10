# Tube City architecture

## Stack

Use Titania's pinned C++23 and Qt 6.12 Widgets toolchain for the native window, view models and app-local deployment. Put route generation, lane transitions, the scoring policy and the future fixed-step simulation in Rust. CMake and Ninja build the Rust static library through locked Cargo in both Titania presets. MSVC 14.52 and Inno Setup 6 are the standard build and delivery tools.

| Layer | Responsibility |
| --- | --- |
| `core/route` | Qt-free Rust route data, map pills and tally rules |
| `core` | Internal C header and typed C++ wrappers over the Rust static library |
| `core_c` | Versioned C99 interface in `tubecity_c.dll` for external callers |
| `cli` | Reads the same core through the C++ wrappers with `--route` and `--version` |
| `viewmodels` | Qt Core/Gui presentation state and commands |
| `app` | Qt Widgets, shared Titania theme and settings, and QPainter diagrams |

The GUI and CLI call the core in-process. The internal C interface transfers fixed-layout values to caller-owned memory and catches Rust panics. The versioned DLL exposes release version and route metadata. A public simulation API can follow when a consumer needs it.

### 3D renderer

Prototype a C++ `QRhiWidget` with the Direct3D 11 backend in the same main window. Render a short tube, lane cues, pills and transparent glass. Qt Widgets can keep the HUD and menus in the same window, and D3D11 avoids a Vulkan runtime requirement. Keep QRhi calls in one renderer and test upgrades against the pinned Qt kit because the QRhi classes have limited compatibility guarantees. Keep the map usable if graphics initialization fails. Test an integrated GPU and assess WARP separately before relying on software rendering. [Qt QRhiWidget](https://doc.qt.io/qt-6.12/qrhiwidget.html) · [Qt Rendering Hardware Interface](https://doc.qt.io/qt-6.12/qrhi.html)

Godot and Bevy from the research notes offer 3D tooling for standalone games. Qt Widgets gives Tube City Titania's shared desktop shell, commands, settings and deployment. The procedural content needs mesh generation, culling and a transparent render pass. The design files contain no gameplay requirement for a general physics engine or an editor.

### Windows delivery

Target Windows 11 x64 first. Verify the full ride on a clean x64 install with integrated graphics. Test Windows on Arm under x64 emulation before advertising support. Keep release notices and corresponding Qt source information with the package. [Qt for Windows](https://doc.qt.io/qt-6.12/windows.html) · [Windows 11 on Arm emulation](https://learn.microsoft.com/en-us/windows/arm/apps-on-arm-x86-emulation)

The app's AppUserModelID is `Titania.TubeCity`. Settings live under `HKCU\Software\Titania\Tube City`. Main-window geometry is read and written through the shared settings worker. See [third-party dependencies](../THIRD_PARTY.md) for licenses.
