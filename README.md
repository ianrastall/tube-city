# Tube City

Tube City is a first-person race through an enclosed, eight-lane tube. Beat Kite, Nova and Flint to Harbor Terminal. The first rider across the line wins. Points are a separate challenge.

The **main branch** contains the Godot 4.8 race in development. It adds three computer riders, opaque walls, overhead junction signs, a countdown, live position and finish times. The [published Windows release](https://github.com/ianrastall/tube-city/releases/latest) is the earlier solo ride.

## Run the race

Clone this repository, open [project.godot](project.godot) in Godot 4.8 and press **F5**. The game starts on the grid. Press **Space** to start the countdown.

```sh
git clone https://github.com/ianrastall/tube-city.git
```

| Control | Action |
| --- | --- |
| Space | Start a race, pause, resume or race again |
| Left / Right | Roll one lane |
| Hold 2 or 3 and press an arrow | Roll two or three lanes |
| R | Return to the grid |
| Tab at the grid | Switch between the loop course and Classic |
| Esc | Pause or resume |
| F11 | Toggle full screen |

Each rival follows a different line and collects its own pills. You can pass through other riders. Green increases speed by 0.5× up to 3×. Blue reduces speed by 0.5× down to 1×. Purple resets speed to 1×. Red doubles the points multiplier up to 32×.

## Choose a route

The signs show which lanes take each exit. Roll into position before you reach the junction. The map marks your position with a white dot, and the lane guide shows where your lane leads. The engine hum rises with speed. Junction announcements use an installed English Windows voice when available.

| Junction | From Harbor | From the shared loop |
| --- | --- | --- |
| J1 · Gardens | Lane 1 for the loop, lanes 5–6 for Gardens | Lane 7 for Harbor |
| J2 · Skyline | Lane 1 for the loop, lanes 2–4 for Skyline | Lane 7 for Harbor |
| J3 · Docks | Lane 1 for the loop | Lane 7 for Harbor |

**Lane 0** keeps you on your current tube. Gardens and Skyline merge back into Harbor. Classic keeps those two branches and omits the loop.

To ride the full 3.6 km loop, enter at Docks and stay in lane 0 past Gardens and Skyline. Take lane 7 at Docks to rejoin Harbor and finish the race. The clock keeps running on the loop. Each section awards distance points once per race, and missed pills remain on the next lap.

## Build and test

From the repository root, import the assets and run the headless tests with Godot 4.8.

```powershell
godot --headless --import
godot --headless --script res://tests/roundabout.gd
```

For Windows x64 packages, install the Godot 4.8 release export template and Inno Setup 6. Run the [build script](installer/build.ps1) with the path to the Godot console executable.

```powershell
.\installer\build.ps1 -Godot "C:\Tools\Godot_v4.8-stable_win64_console.exe"
```

The script runs the tests and exports `build/TubeCityHarbor.exe`. It writes the setup program and portable ZIP to the repository root.

### Optional local Start shortcut

In an MSVC x64 developer shell, run `.\launcher\install.ps1` to point the current user's **Tube City** shortcut at this checkout. The script backs up the existing shortcut. The launcher selects the newest complete Tube City export by modification time in the local build folder. Keep the checkout in place and use the Windows Desktop preset with an embedded pack.

## Published Windows editions

- **[Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/tag/harbor-v0.1.0)** is the solo Godot ride through a glass tube. [Download the installer](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarborSetup.exe) and open **Tube City - Harbor Line** from Start, or [extract the portable ZIP](https://github.com/ianrastall/tube-city/releases/download/harbor-v0.1.0/TubeCityHarbor-Windows-x64.zip) and run `TubeCityHarbor.exe`. Both downloads are unsigned. [Release source and controls](https://github.com/ianrastall/tube-city/tree/harbor-v0.1.0/godot)
- **[Original Titania edition 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1)** has a 49.44 km route with four districts and 24 junctions. [Download TubeCitySetup.exe](https://github.com/ianrastall/tube-city/releases/download/v0.9.1/TubeCitySetup.exe) for Windows 11 x64. The [original source, controls and build instructions](https://github.com/ianrastall/tube-city/tree/v0.9.1) remain available at the v0.9.1 tag.

The two editions install separately. See the [MIT license](LICENSE) and [Godot notices](installer/Godot-notices.txt).
