# Tube City route and GUI design

## Route map

The desktop starts on the route map. The expanded profile covers 32.96 km, four times the 8.24 km Unity Spark draft. The first six junctions use the draft's split and merge distances. Three new sectors add 18 junctions with distinct spacing. Junctions offer a main tube and two side branches with four branch pills in each. Eight pills around departure teach the controls before the first split.

| Sector | Distance | Scenery direction |
| --- | --- | --- |
| City Center | 0–8.24 km | Preserve the draft's city, first six split/merge points and eight-lane tube |
| Harbor and Canal | 8.24–16.48 km | Piers, cranes, water channels and bridges |
| Skyline and Gardens | 16.48–24.72 km | Long climbs, tall towers, terraces and parks |
| Market and Towers | 24.72–32.96 km | Market roofs, rail viaducts and the terminal approach |

Lanes 1 and 5 in the HUD continue straight. Lanes 2–4 select the right branch and lanes 6–8 select the left branch. The branch is decided at the split and stays selected through the merge. Each branch has its own elevation and rotated pill sequence. The City Center uses the draft's junction spans with the desktop course's regular left/right branch rules. It retains the starter course at the head of the 32.96 km ride.

## Screens and interaction

| Screen or state | Layout and behavior |
| --- | --- |
| Route map | Scrollable route diagram with one row per sector, a pill legend, **Start ride**, the highest score and fastest completed time. |
| Lane preview | Eight-lane cross section, current lane, roll controls and a pill tester. Changes to speed, red multiplier and points per metre appear immediately. |
| Ride | 3D viewport, a compact score, speed, multiplier and time row, a lane readout, split guidance and pickup cues. Lit lane strips identify upcoming branches, and pill symbols accompany color. |
| Pause | **Space** or the pause/resume control freezes the simulation and timer. Switching tabs or losing application focus pauses the ride. |
| Terminal | Show final score and elapsed time, with distinct indicators for each new record. Offer **Ride again** and **Route map**. |
| Settings | Shared Titania appearance settings. On graphics failure, the map stays available. |

The native menu bar gives keyboard access to Settings, full screen and route controls. In the ride, **Left** and **Right** roll one lane. Holding **2** or **3** with an arrow rolls that many, including the numpad keys. The viewport fills the space between the HUD and the ride controls.

## Pill and record rules

| Pill | Effect |
| --- | --- |
| Green `+` | Add 0.5× base speed, up to 3× |
| Blue `−` | Subtract 0.5× base speed, down to 1× |
| Purple `↺` | Reset to 1× speed and keep the red-pill multiplier |
| Red `×` | Double the points multiplier, up to 32× |

The ride computes points per metre as `(10 / 28) × red multiplier × (1 + 0.5 × max(0, actual speed factor − 1))`. Score accumulation stops at the terminal and the timer stops at the platform. The highest score and fastest completed time are stored independently per course revision. Preview actions and incomplete rides do not enter the local records.

## Further art and route work

The desktop uses its own procedural scenery, cloud layer and materials. Further visual work can add route-specific landmarks, authored station interiors, day/night presets and a heading-up minimap. A fixture captured from the 8.24 km draft at seed 1145 would allow an exact comparison of that course's staggered entrances and ordered pill placements. The source folder contains a tower texture generator. The four sky images and cover image were referenced in the handoff and were absent from the supplied folder.

Source material is under `D:\unity-spark\tube-city`. The eight Luau files describe behavior and rely on Unity Spark-specific APIs. Use `TubeCity-handoff.md` for captured scene settings and `Desktop Game Stacks.md` for the standalone engine alternatives.
