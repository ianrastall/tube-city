# Tube City · Grand Tour

Race Kite, Nova and Flint through an enclosed, eight-lane tube to Harbor Terminal. Roll around the wall to line up with an exit, collect a boost or dodge a slowdown. Your lane at the junction decides which way you go.

## Play on Windows x64

**[Download the installer](https://github.com/ianrastall/tube-city/releases/download/grand-tour-v0.3.0/TubeCityGrandTourSetup.exe)** · **[Download the portable ZIP](https://github.com/ianrastall/tube-city/releases/download/grand-tour-v0.3.0/TubeCityGrandTour-Windows-x64.zip)** · [Release notes for 0.3.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.3.0)

Open **Tube City - Grand Tour** from Start after installation. For portable play, extract the ZIP and run `TubeCityGrandTour.exe`. Both downloads are unsigned. The installer upgrades the Godot Harbor Line edition. Choose the ZIP if you want to keep that installation unchanged.

![The view inside Aurora as the rider approaches the Prism exit in lanes 1 and 2](docs/grand-tour.png)

## Start a race

Press **Space** to start the countdown. The first rider across the line wins. Score is a separate challenge. Press **Tab** on the grid to switch courses.

| Course | Distance | Route |
| --- | --- | --- |
| **Grand Tour** | 8.24 km | Nine junctions through Harbor, Foundry, Glacier and Aurora |
| **Harbor Sprint** | 1.57 km | Gardens, Skyline and access to the shared loop |
| **Classic** | 1.57 km | Gardens and Skyline only |

### Controls


| Control | Action |
| --- | --- |
| Space | Start a race, pause, resume or race again |
| Left / Right | Roll one lane |
| Hold 2 or 3 and press an arrow | Roll two or three lanes |
| R | Return to the grid |
| Tab at the grid | Cycle through Grand Tour, Harbor Sprint and Classic |
| Esc | Pause or resume |
| F11 | Toggle full screen |

Each rival follows a different line and collects its own pills. You can pass through other riders. Green increases speed by 0.5× up to 3×. Blue reduces speed by 0.5× down to 1×. Purple resets speed to 1×. Red doubles the points multiplier up to 32×.

Gold adds 0.8× for three seconds, even at the 3× cruising limit. Purple also cancels a gold boost. The progress strip shows you in white, Kite in orange, Nova in violet and Flint in red. The lane display previews the next pickup on your stretch. Best times are saved separately for each course in `user://best_times.cfg`.

## Grand Tour

The race opens on Harbor. After Docks, the course continues through Foundry, Glacier and Aurora. Each district has its own lighting. Take an alternate route for two gold pickups, or stay on the main line for one gold and more green pickups. Both paths rejoin before the next junction. Race through the checkered band at full speed. Your clock stops there while your craft coasts into Harbor Terminal.

| District | First exit | Second exit |
| --- | --- | --- |
| Foundry | J4 · Forge · lanes 5–6 | J5 · Lift · lanes 2–3 |
| Glacier | J6 · Falls · lanes 6–7 | J7 · Frost · lanes 3–4 |
| Aurora | J8 · Prism · lanes 1–2 | J9 · Express · lanes 5–6 |

## Harbor and the shared loop

The first three junctions are shared by Grand Tour and Harbor Sprint. Classic skips the loop.

The signs show which lanes take each exit. Roll into position before you reach the junction. The map marks your position with a white dot, and the lane guide shows where your lane leads. The engine hum rises with speed. Junction announcements use an installed English Windows voice when available.

| Junction | From Harbor | From the shared loop |
| --- | --- | --- |
| J1 · Gardens | Lane 1 for the loop, lanes 5–6 for Gardens | Lane 7 for Harbor |
| J2 · Skyline | Lane 1 for the loop, lanes 2–4 for Skyline | Lane 7 for Harbor |
| J3 · Docks | Lane 1 for the loop | Lane 7 for Harbor |

**Lane 0** keeps you on your current tube. Gardens and Skyline merge back into Harbor. Classic keeps those two branches and omits the loop.

To ride the full 3.6 km loop, enter at Docks and stay in lane 0 past Gardens and Skyline. Take lane 7 at Docks to rejoin Harbor and continue toward Harbor Terminal. The clock keeps running on the loop. Each section awards distance points once per race, and missed pills remain on the next lap.

## Build and test

Open [project.godot](project.godot) in Godot 4.8 and press **F5** to play from source. To run the headless tests, use the following commands from the repository root.

```powershell
godot --headless --import
godot --headless --script res://tests/roundabout.gd
```

For Windows x64 packages, install the Godot 4.8 release export template and Inno Setup 6. Run the [build script](installer/build.ps1) with the path to the Godot console executable.

```powershell
.\installer\build.ps1 -Godot "C:\Tools\Godot_v4.8-stable_win64_console.exe"
```

The script runs the tests and exports `build/TubeCityGrandTour.exe`. It writes the setup program and portable ZIP to the repository root.

### Optional local Start shortcut

In an MSVC x64 developer shell, run `.\launcher\install.ps1` to point the current user's **Tube City** shortcut at this checkout. The script backs up the existing shortcut. The launcher selects the newest complete Tube City export by modification time in the local build folder. Keep the checkout in place and use the Windows Desktop preset with an embedded pack.

## Earlier Windows editions

- **[Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/tag/harbor-v0.1.0)** is the solo Godot ride through a glass tube. [Download the installer](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarborSetup.exe) and open **Tube City - Harbor Line** from Start, or [extract the portable ZIP](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarbor-Windows-x64.zip) and run `TubeCityHarbor.exe`. Both downloads are unsigned. [Release source and controls](https://github.com/ianrastall/tube-city/tree/harbor-v0.1.0/godot)
- **[Original Titania edition 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1)** has a 49.44 km route with four districts and 24 junctions. [Download TubeCitySetup.exe](https://github.com/ianrastall/tube-city/releases/download/v0.9.1/TubeCitySetup.exe) for Windows 11 x64. The [original source, controls and build instructions](https://github.com/ianrastall/tube-city/tree/v0.9.1) remain available at the v0.9.1 tag.

The Titania installation is separate from the Godot edition. See the [MIT license](LICENSE) and [Godot notices](installer/Godot-notices.txt).
