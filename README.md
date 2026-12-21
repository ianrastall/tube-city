# Tube City · The White Line

Drive a hovercraft around the inside of a 400-metre-wide ceramic tube. All 100 lanes are drivable, including the ones overhead. Follow the colored tiles to your next stop or choose **Free drive** and explore. There are no other drivers, pickups or speed boosts.

**[Windows installer](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.7.0/TubeCityWhiteLineSetup.exe)** · **[Portable ZIP](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.7.0/TubeCityWhiteLine-Windows-x64.zip)** · [Release notes for 0.7.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.7.0)

![The Gardens junction in The White Line. Green tiles lead to Gardens on the left, blue to the main line and amber to the Circle on the right.](docs/white-line.png)

## Play on Windows x64

- **Installer** — Run `TubeCityWhiteLineSetup.exe`, then open **Tube City - The White Line** from Start. Setup upgrades earlier Godot editions for the current user.
- **Portable** — Extract `TubeCityWhiteLine-Windows-x64.zip` and run `TubeCityWhiteLine.exe`. Choose this to keep Grand Tour installed alongside The White Line.

Both downloads are unsigned.

## Try a junction in 0.7.0

Press **J** at departure to start 1 km before the Gardens junction in lane **75**. Watch **Cross force** in the upper left. The craft pushes toward the green opening, then reverses thrust halfway across to cancel its sideways speed. Press **R** to return to departure.

![The flight to Gardens, with the approach timer on the right and live thrust, felt load and cross force on the left.](docs/gardens-flight.png)

## Start a full drive

Leave **Garden Line** selected. Type **70**, then press **Space** to depart. The craft rolls toward the green tiles. Watch the lane number change as you move around the wall.

At the first junction, lanes **70–79** lead to Gardens, **20–29** lead to the Circle, and the rest follow the main line. Choose early. The craft slows for bends and junctions, and needs time to stop moving around the wall. When **Lane lock** appears, your current lane determines the exit. Further steering commands wait until landing.

The craft crosses the 1.2 km gap automatically. In the Gardens preview, it shifts 510 m sideways over 27.4 seconds. The blue instruments show total thrust in kilonewtons, felt load in g and time to landing. **SET** is the requested forward speed in km/h. The speedometer includes sideways motion. Speed changes during final approach and flight take effect after landing.

The simulation assumes a 1,200 kg hovercraft with steerable thrusters, Earth gravity and thin air. Read the [physics notes](white_line/PHYSICS.md) for the equations, assumptions and limits.

## Controls

| Key | Action |
| --- | --- |
| J at departure | Try the Gardens approach in lane 75 |
| Tab at departure | Cycle through three planned routes and Free drive |
| Space | Depart, pause, resume or return from the terminal |
| Up / Down | Change the cruise setting by 36 km/h per tap |
| Left / Right | Move one lane or hold to keep steering |
| 00–99 | Select a lane using the number row or keypad |
| Backspace | Cancel a partially entered lane number |
| H | Hide or show the instruments |
| M | Mute or restore the motor |
| R | Return to departure |
| F11 | Toggle full screen |

## Plan a route

Each planned drive has four stops on the way to Harbor Terminal. Allow about 44 minutes at maximum cruise. The numbers below are suggested lanes. The junction sign shows the full range for each exit. Lane 99 is next to lane 00.

| Route | First stop | Second stop | Third stop | Fourth stop |
| --- | --- | --- | --- | --- |
| Garden Line | Gardens · 70 | Forge · 75 | Frost · 15 | Express · 60 |
| Sky Line | Skyline · 45 | Lift · 40 | Falls · 95 | Prism · 05 |
| Circle Line | Circle · 20 | Forge · 75 | Falls · 95 | Express · 60 |

On the Circle, take **70–79** at a junction to rejoin the main line. Stay in any other lane to keep circling. At Falls, the exit spans the seam from **95 through 99** and **00 through 04**.

The dashboard tracks visits and missed stops. The terminal reports your total distance, jumps, travel time and completed stops. **Free drive** has no required stops.

## Build and test

Open [project.godot](project.godot) with Godot 4.8 and press **F5** to drive. The [White Line source](white_line/) uses GDScript and the compatibility renderer.

Run these commands from the repository root to check all 100 lanes at three speeds across 28 junction approaches, then drive all four routes in simulation.

```powershell
godot --headless --import
godot --headless --script res://tests/white_line.gd
```

To capture gameplay frames with a display, create the output directory and run the same test without the headless flag.

```powershell
New-Item -ItemType Directory -Force build | Out-Null
godot --script res://tests/white_line.gd --audio-driver Dummy --resolution 1920x1080
```

For the Windows x64 packages, install the Godot 4.8 release export template and Inno Setup 6. Run the [build script](installer/build.ps1) with the path to your Godot console executable.

```powershell
.\installer\build.ps1 -Godot "C:\Tools\Godot_v4.8-stable_win64_console.exe"
```

The script runs the tests, exports `build/TubeCityWhiteLine.exe`, checks startup and writes the installer and portable ZIP to the repository root.

## Earlier editions

- [The White Line 0.6.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.6.0) introduced the 100-lane ceramic highway and the original jump model.
- [Grand Tour 0.4.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.4.0) includes the 49.44 km race against Kite, Nova and Flint, plus City Dash, Harbor Sprint and Classic. [Route guide and build instructions](https://github.com/ianrastall/tube-city/tree/grand-tour-v0.4.0)
- [Grand Tour 0.3.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.3.0) introduced the 8.24 km course.
- [Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/tag/harbor-v0.1.0) is the solo Godot ride through a glass tube.
- [Titania 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1) is the original desktop edition with a separate installer.

[MIT license](LICENSE) · [Godot notices](installer/Godot-notices.txt)
