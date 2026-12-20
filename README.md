> **Harbor Line for Godot** is in [godot](godot/README.md). Use that directory for the 3.6 km loop, Windows packages and build instructions. The rest of this document covers the original Titania edition.

# Tube City

Tube City is a first-person Windows tube-riding game based on the original Unity Spark project. The 49.44 km route has four districts, eight lanes, 24 junctions and 25 red pills. Each district has its own textured sky, lighting, landmarks and ambient sound.

Tube City opens at departure. Press **Space** or **Up Arrow** to start. **Up** and **Down** adjust the throttle from 1× to 5× in 0.5× steps. **Left** and **Right** roll one lane. Press a displayed number on the numpad or number row, or click the glass lane or its number, to move directly there. **Space** pauses or resumes the ride, and **F11** toggles full screen. Leaving the app pauses the ride.

The ride shows the destination, branch choices, heading-up minimap, and estimated time to the split. **Practice** starts 350 m before a junction, and **Next junction** advances through the approaches in practice mode. **Records** shows the best score and fastest completed time. **Audio** controls the sound and announcements, and opens the folder for custom WAVs. The female Windows voice names each branch's lane color and destination before the split. A soft whoosh marks each split and merge. [Recording script and Audacity settings](docs/announcement-recording.md)

Red **⊕** pills double the points multiplier up to 16×. Look for color-matched double chevrons leading to the flat oval pills. The tube widens into a connecting chamber at each split or merge. Glass opacity rises from 30% on the open track to 60% at junctions, and the terminal is fully opaque. A lift lowers the first-person view after the ride clock stops. The game keeps the highest score and fastest completed time as separate local records for each course. [Course and controls](docs/gui-plan.md) · [Sky textures](docs/sky-textures.md)

## Install

Download `TubeCitySetup.exe` from the [latest GitHub release](https://github.com/ianrastall/tube-city/releases/latest) and run it on Windows 11 x64. Setup installs for the current user without administrator rights and adds **Tube City** to Start. The installer is unsigned, so Windows may show a SmartScreen prompt.

The CLI is installed beside the app:

```powershell
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --route
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --replay
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --junction-replay
```

## Build

The release uses MSVC 14.52 and the Windows SDK, Qt 6.12 for MSVC x64 with Qt SVG, CMake 3.28 or newer, Ninja, vcpkg, and the Rust toolchain pinned in `rust-toolchain.toml`. Packaging also requires Inno Setup 6 and the MSVC x64 redistributable. The commands below use the Titania toolchain environment. CMake fetches the pinned `titania-ui` source from GitHub.

```powershell
. D:\titania\toolchain\Enter-Toolchain.ps1
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
.\installer\build.ps1
.\installer\test.ps1
```

`build\windows-msvc-release\bin` holds the app, the CLI, the C ABI DLL and the tests. Setup is written to `build\installer\TubeCitySetup.exe`. See [architecture](docs/architecture.md), [handoff](HANDOFF.md) and [third-party dependencies](THIRD_PARTY.md). Tube City is licensed under the [MIT License](LICENSE).
