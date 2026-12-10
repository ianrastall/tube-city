# Tube City

Tube City is a first-person Windows tube-riding game based on the original Unity Spark project. The 49.44 km route has four districts, eight lanes, 24 junctions and 125 pills. Each district has its own textured sky, lighting, landmarks and ambient sound.

Choose **Start ride** on the route map. Press **Left** or **Right** to roll one lane. Hold **2** or **3** while pressing an arrow to roll farther. **Space** pauses or resumes the ride and **F11** toggles full screen. The heading-up minimap, destination label and lane colors show which way each lane goes. Use **View > Ride sound** to mute or unmute the quiet audio. Changing tabs or leaving the app pauses the ride.

Green **+** adds half of base speed, blue **−** subtracts half, purple resets speed to 1× and red doubles the point multiplier. Look for five color-matched chevrons in each pickup's lane and a lane-number cue in the HUD. Higher speed also increases points per metre. The map keeps the highest score and fastest completed time as separate local records for each course. [Route and GUI design](docs/gui-plan.md) · [Sky textures](docs/sky-textures.md)

## Install

Run `TubeCitySetup.exe` on Windows 11 x64. Setup installs for the current user without administrator rights and adds **Tube City** to Start.

The CLI is installed beside the app:

```powershell
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --route
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --replay
```

## Build

```powershell
. D:\titania\toolchain\Enter-Toolchain.ps1
cmake --preset windows-msvc-release
cmake --build --preset windows-msvc-release
ctest --preset windows-msvc-release
.\installer\build.ps1
.\installer\test.ps1
```

`build\windows-msvc-release\bin` holds the app, the CLI, the C ABI DLL and the tests. Setup is written to `build\installer\TubeCitySetup.exe`. See [architecture](docs/architecture.md), [handoff](HANDOFF.md) and [third-party dependencies](THIRD_PARTY.md). Tube City is licensed under the [MIT License](LICENSE).
