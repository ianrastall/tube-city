# Tube City

Tube City is a first-person tube-riding game for Windows. Roll between eight lanes inside a glass tube, collect pills, and choose your route at each junction.

**[Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/latest)** is the latest release, built in Godot 4.8. Three junctions connect Harbor to a shared 3.6 km loop around the waterfront. The [original Titania edition](#original-titania-edition) is also available.

## Play Harbor Line on Windows x64

- **[Download the installer](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarborSetup.exe)** and open **Tube City - Harbor Line** from Start. You can keep Titania installed alongside it.
- **[Download the portable ZIP](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarbor-Windows-x64.zip)**, extract it, and run `TubeCityHarbor.exe`.

Both downloads are unsigned. You can play without installing Godot.

### Ride the loop

Press **Space** to depart. At Gardens, Skyline, or Docks, take **lane 1** from Harbor to enter the loop. Stay in **lane 0** to keep circling. When you're ready to leave, take **lane 7** at any of the three junctions to return to Harbor.

For a full trip around the waterfront, join at Docks, ride past Gardens and Skyline, then exit at Docks on your next pass.

| Junction | From Harbor | From the loop |
| --- | --- | --- |
| Gardens | Lane 1 for the loop, lanes 5–6 for Gardens | Lane 7 for Harbor |
| Skyline | Lane 1 for the loop, lanes 2–4 for Skyline | Lane 7 for Harbor |
| Docks | Lane 1 for the loop | Lane 7 for Harbor |

The white dot on the map marks your position. The center shows where your current lane leads. The announcer calls out lane choices using an installed English Windows voice when available. The engine hum rises in pitch as you accelerate.

Green pills speed you up, blue pills slow you down, and purple pills reset speed to 1×. Red pills double your points multiplier up to 32×. Each loop section awards distance points once per ride. You can collect missed pills on the next lap.

### Harbor Line controls

| Key | Action |
| --- | --- |
| Space | Depart, pause, resume, or ride again |
| Left / Right | Roll one lane |
| Hold 2 or 3 and press Left or Right | Roll two or three lanes |
| R | Return to departure |
| Tab at departure | Switch between the roundabout and the original Harbor course |
| Esc | Pause or resume |
| F11 | Toggle full screen |

### Run Harbor Line from source

The [Godot project](https://github.com/ianrastall/tube-city/tree/harbor-v0.1.0/godot) is on the `harbor-v0.1.0` release tag. The default branch contains the Titania source. To get the Godot project in a separate folder, run

```sh
git clone --branch harbor-v0.1.0 --depth 1 https://github.com/ianrastall/tube-city.git tube-city-harbor
```

Open `tube-city-harbor/godot/project.godot` in Godot 4.8 and press **F5**. See the [Harbor Line build and test instructions](https://github.com/ianrastall/tube-city/blob/harbor-v0.1.0/godot/README.md#build-and-test) for Windows packaging.

## Original Titania edition

[Tube City 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1) is based on the original Unity Spark project. The 49.44 km route has four districts, eight lanes, 24 junctions and 25 red pills. Each district has its own textured sky, lighting, landmarks and ambient sound.

Tube City opens at departure. Press **Space** or **Up Arrow** to start. **Up** and **Down** adjust the throttle from 1× to 5× in 0.5× steps. **Left** and **Right** roll one lane. Press a displayed number on the numpad or number row, or click the glass lane or its number, to move directly there. **Space** pauses or resumes the ride, and **F11** toggles full screen. Leaving the app pauses the ride.

The ride shows the destination, branch choices, heading-up minimap, and estimated time to the split. **Practice** starts 350 m before a junction, and **Next junction** advances through the approaches in practice mode. **Records** shows the best score and fastest completed time. **Audio** controls the sound and announcements, and opens the folder for custom WAVs. The female Windows voice names each branch's lane color and destination before the split. A soft whoosh marks each split and merge. [Recording script and Audacity settings](docs/announcement-recording.md)

Red **⊕** pills double the points multiplier up to 16×. Look for color-matched double chevrons leading to the flat oval pills. The tube widens into a connecting chamber at each split or merge. Glass opacity rises from 30% on the open track to 60% at junctions, and the terminal is fully opaque. A lift lowers the first-person view after the ride clock stops. The game keeps the highest score and fastest completed time as separate local records for each course. [Course and controls](docs/gui-plan.md) · [Sky textures](docs/sky-textures.md)

### Install Titania

Download [TubeCitySetup.exe](https://github.com/ianrastall/tube-city/releases/download/v0.9.1/TubeCitySetup.exe) and run it on Windows 11 x64. Setup installs for the current user without administrator rights and adds **Tube City** to Start. The installer is unsigned, so Windows may show a SmartScreen prompt.

Setup also installs the CLI beside the app.

```powershell
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --route
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --replay
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --junction-replay
```

### Build Titania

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
