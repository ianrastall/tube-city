# Tube City · The White Line

Drive a hovercraft around the inside of a 400-metre-wide ceramic tube. All 100 lanes are drivable, including the ones overhead. Follow the colored tiles to your next stop or choose **Free drive** and explore. There are no other drivers, pickups or speed boosts.

**[Windows installer](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.6.0/TubeCityWhiteLineSetup.exe)** · **[Portable ZIP](https://github.com/ianrastall/tube-city/releases/download/white-line-v0.6.0/TubeCityWhiteLine-Windows-x64.zip)** · [Release notes for 0.6.0](https://github.com/ianrastall/tube-city/releases/tag/white-line-v0.6.0)

![The Gardens junction in The White Line. Green tiles lead to Gardens on the left, blue to the main line and amber to the Circle on the right.](docs/white-line.png)

## Play on Windows x64

- **Installer** — Run `TubeCityWhiteLineSetup.exe`, then open **Tube City - The White Line** from Start. Setup upgrades earlier Godot editions for the current user.
- **Portable** — Extract `TubeCityWhiteLine-Windows-x64.zip` and run `TubeCityWhiteLine.exe`. Choose this to keep Grand Tour installed alongside The White Line.

Both downloads are unsigned.

## Your first jump

Leave **Garden Line** selected. Type **70**, then press **Space** to depart. The craft rolls toward the green tiles. Watch the lane number change as you move around the wall.

At the first junction, lanes **70–79** lead to Gardens, **20–29** lead to the Circle, and the rest follow the main line. Your actual lane at takeoff determines the destination. Slow down before the edge if you need more time to get across.

The craft jumps the 1.2 km gap automatically. Its speed determines the flight time, and local gravity pulls it back toward the same lane in the receiving tube. The blue panel shows how long until touchdown. You can queue your next lane or speed change while airborne.

## Controls

| Key | Action |
| --- | --- |
| Tab at departure | Cycle through three planned routes and Free drive |
| Space | Depart, pause, resume or return from the terminal |
| Up / Down | Increase or decrease cruising speed |
| Left / Right | Move one lane or hold to keep steering |
| 00–99 | Select a lane using the number row or keypad |
| Backspace | Cancel a partially entered lane number |
| H | Hide or show the instruments |
| M | Mute or restore the motor |
| R | Return to departure |
| F11 | Toggle full screen |

## Plan a route

Each planned drive has four stops on the way to Harbor Terminal. The numbers below are suggested lanes. The junction sign shows the full range for each exit. Lane 99 is next to lane 00.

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

- [Grand Tour 0.4.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.4.0) includes the 49.44 km race against Kite, Nova and Flint, plus City Dash, Harbor Sprint and Classic. [Route guide and build instructions](https://github.com/ianrastall/tube-city/tree/grand-tour-v0.4.0)
- [Grand Tour 0.3.0](https://github.com/ianrastall/tube-city/releases/tag/grand-tour-v0.3.0) introduced the 8.24 km course.
- [Harbor Line 0.1.0](https://github.com/ianrastall/tube-city/releases/tag/harbor-v0.1.0) is the solo Godot ride through a glass tube.
- [Titania 0.9.1](https://github.com/ianrastall/tube-city/releases/tag/v0.9.1) is the original desktop edition with a separate installer.

[MIT license](LICENSE) · [Godot notices](installer/Godot-notices.txt)
