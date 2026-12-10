# Tube City

Tube City is a Windows desktop port of a Unity Spark tube-riding game. The current build opens a schematic map of the expanded route and an interactive lane and pill preview. See the [GUI and port plan](docs/gui-plan.md).

## Install

Run `TubeCitySetup.exe` on Windows 11 x64. Setup installs for the current user without administrator rights and adds **Tube City** to Start.

The CLI is installed beside the app:

```powershell
& "$env:LOCALAPPDATA\Programs\Tube City\tube-city-cli.exe" --route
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
