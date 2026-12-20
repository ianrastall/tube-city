# Tube City · Harbor Line

A first-person tube ride for Windows x64, built in Godot 4.8. The default course adds a 3.6 km loop to Harbor Line. Press **Tab** at departure to switch to the original course.

## Play

Run **TubeCityHarborSetup.exe** and open **Tube City - Harbor Line** from Start, or extract **TubeCityHarbor-Windows-x64.zip** and run **TubeCityHarbor.exe**. The separate Harbor Line installer leaves the original Titania edition in place.

| Control | Action |
| --- | --- |
| Space | Depart, pause, resume or ride again |
| Left / Right | Roll one lane |
| Hold 2 or 3 and press an arrow | Roll two or three lanes |
| Tab at departure | Switch courses |
| Esc | Pause or resume |
| R | Return to departure |
| F11 | Toggle full screen |

## Ride the loop

From Harbor, roll into **lane 1** at Gardens, Skyline or Docks to join the same loop. **Lane 7** takes you from the loop back to Harbor at any of those junctions. Lane 0 keeps you on your current tube. You can ride past Docks, circle the waterfront and exit at Gardens on the next pass.

The white dot marks your position. The middle of the map shows where your lane leads. Look for the lane guide at the lower right. The announcer uses an English Windows voice when available. The motor rises in pitch as you speed up.

| Junction | From Harbor | From the loop |
| --- | --- | --- |
| 1 · Gardens | 1 for the loop, 5–6 for Gardens | 7 for Harbor |
| 2 · Skyline | 1 for the loop, 2–4 for Skyline | 7 for Harbor |
| 3 · Docks | 1 for the loop | 7 for Harbor |

Gardens and Skyline merge back into Harbor. Green adds 0.5× speed up to 3×. Blue takes away 0.5× speed down to 1×. Red doubles the points multiplier up to 32×. Purple resets speed to 1×. Each loop section pays distance points once per ride. Missed pills remain on the next pass.

## Build and test

Open project.godot in Godot 4.8 and press **F5**. For a Windows release install the Godot 4.8 x64 release template and Inno Setup 6. From PowerShell in this directory run the following command with the path to the Godot console executable.

```powershell
.\installer\build.ps1 -Godot "C:\Tools\Godot_v4.8-stable_win64_console.exe"
```

The script imports resources, runs tests/roundabout.gd, exports build/TubeCityHarbor.exe and packages the installer and portable ZIP. The Harbor panorama comes from Tube City. See LICENSE and installer/Godot-notices.txt for credits.

## Optional local development shortcut

In an MSVC x64 developer shell, run `./launcher/install.ps1` to point the current user's **Tube City** Start shortcut at this checkout. The script backs up an existing shortcut first. Keep the checkout in place. Every launch selects the most recently modified Tube City executable directly inside the build folder, checking the product name and embedded Godot pack. Use the Windows Desktop preset with the embedded pack enabled. The launcher never downloads updates.

The installer uses a separate **Tube City - Harbor Line** shortcut for the packaged version.
