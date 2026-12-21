# Tube City · The White Line

Drive a hovercraft through **3,000 km** of ceramic tunnels. Each tube is **800 metres wide**, with **100 lanes** wrapping around the entire inside wall. Follow the colored tiles to your next stop or choose **Free drive** and explore. There are no other drivers, pickups or speed boosts.

**[Windows installer](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.8.0/TubeCityWhiteLineSetup.exe)** · **[Portable ZIP](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.8.0/TubeCityWhiteLine-Windows-x64.zip)** · [Release notes for 0.8.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.8.0)

![Three openings at the first junction. Green leads to Gardens, blue to the main line and amber to the Circle.](docs/white-line.png)

## Play on Windows x64

- **Installer** — Run `TubeCityWhiteLineSetup.exe`, then open **Tube City - The White Line** from Start. Setup upgrades earlier Godot editions for the current user.
- **Portable** — Extract `TubeCityWhiteLine-Windows-x64.zip` and run `TubeCityWhiteLine.exe`. Choose this to keep an earlier Godot edition installed alongside 0.8.0.

Both downloads are unsigned.

## Three ways to start

| At departure | What happens |
| --- | --- |
| **J** | Preview the first junction at 2,340 km/h. The open gap is about 13 seconds ahead. |
| **F** | Start a full drive already moving at 3,600 km/h. |
| **Space** | Accelerate from rest toward the default cruise speed of 2,340 km/h. |

For a quick look, press **J** to take lane **75** into Gardens. Press **R** to return to departure, then type **25** and press **J** to try the Circle. Type **00** before **J** to go straight through on the main line.

![A flight into Gardens with the jets carrying the craft across the open gap.](docs/gardens-flight.png)

## Navigating a junction

On a full drive, choose a lane early. At the first junction, **70–79** lead to Gardens, **20–29** lead to the Circle, and the remaining lanes continue straight. When **Lane lock** appears, your current lane determines the exit. New lane requests wait until the receiving guide ends.

Each junction spans **50 km**. The colored lanes curve apart over a 24.4 km approach. Onboard jets carry the craft across a 1.2 km open gap, then magnetic guidance takes over for the remaining 24.4 km. The Gardens crossing takes about **1.85 seconds** in open space at default cruise.

Watch **Coils / Jets** for the handoff. **SET** is the requested cruise speed. The speedometer includes sideways motion. You can change speed on either guide. Throttle changes just before launch or during flight take effect after capture. The [physics notes](white_line/PHYSICS.md) explain the force readings, flight path and limits of the simulation.

## Controls

| Key | Action |
| --- | --- |
| J at departure | Preview the first junction in the selected lane, defaulting to 75 |
| F at departure | Start at maximum cruise |
| Tab at departure | Cycle through three planned routes and Free drive |
| Space | Depart, pause, resume or return from the terminal |
| Up / Down | Change the cruise setting by 180 km/h per tap |
| Left / Right | Move one lane or hold to keep steering |
| 00–99 | Select a lane using the number row or keypad |
| Backspace | Cancel a partially entered lane number |
| H | Hide or show the instruments |
| M | Mute or restore the motor |
| R | Return to departure |
| F11 | Toggle full screen |

## Plan a route

Each planned drive has four stops on the way to Harbor Terminal. Allow about 58 minutes from rest at maximum cruise. The numbers below are suggested lanes. The junction sign shows the full range for each exit. Lane 99 is next to lane 00.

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

- [The White Line 0.7.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.7.0) introduced guided transfers, automatic approach braking and live force readings in the original 400-metre tubes.
- [The White Line 0.6.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.6.0) introduced the 100-lane ceramic highway and the original jump model.
- [Grand Tour 0.4.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.4.0) includes the 49.44 km race against Kite, Nova and Flint, plus City Dash, Harbor Sprint and Classic. [Route guide and build instructions](https://github.com/ianrastall/tube-city/tree/grand-tour-v0.4.0)
- [Grand Tour 0.3.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.3.0) introduced the 8.24 km course.
- [Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/tag/harbor-v0.1.0) is the solo Godot ride through a glass tube.
- [Titania 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1) is the original desktop edition with a separate installer.

[MIT license](LICENSE) · [Godot notices](installer/Godot-notices.txt)
