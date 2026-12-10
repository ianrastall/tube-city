# Tube City route and GUI design

## Route map

The desktop starts on the route map. The 49.44 km profile is 50% longer than the earlier desktop route. It keeps the order of the draft's first six split and merge spans and the three additional districts' 18 junctions. Each junction offers a main tube, two named side branches and five branch pickups. Five departure pills teach the controls before the first split.

| Sector | Distance | Scenery direction |
| --- | --- | --- |
| City Center | 0–12.36 km | Copper sunset, a sandstone viaduct, stepped towers and quiet civic squares |
| Harbor and Canal | 12.36–24.72 km | Cool marine haze, lighthouse lanterns, cargo boats, dock cranes and reflecting water |
| Skyline and Gardens | 24.72–37.08 km | Bright cumulus, a glass conservatory, more open planted terraces and white needle towers |
| Market and Towers | 37.08–49.44 km | Indigo twilight, a clock tower, lit awnings and varied blocks of apartment towers |

Lanes 1 and 5 in the HUD continue straight. Lanes 2–4 select the right branch and lanes 6–8 select the left branch. The branch is decided at the split and stays selected through the merge. Each branch has its own name, color, elevation and rotated pill sequence. The HUD lists the lanes for each destination and changes the “Track leads to” message as the player rolls.

## Screens and interaction

| Screen or state | Layout and behavior |
| --- | --- |
| Route map | Scrollable route diagram with one row per sector, a pill legend, **Start ride**, the highest score and fastest completed time. |
| Lane preview | Eight-lane cross section, current lane, roll controls and a pill tester. Changes to speed, red multiplier and points per metre appear immediately. |
| Ride | A cockpit-free first-person view, named destinations, a heading-up minimap, and score, speed, multiplier, time, lane and current section. A second destination-colored strip appears as the player approaches a split. |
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

The course has 50 green pills and 25 of each other color. Pickups are at least 90 m apart along the course, occupy different lanes within any single junction or the departure stretch, and preserve 225 m between successive uses of the same lane. Branch pickups sit at least 225 m from the split and merge. The tunnel telegraphs each pickup with matching chevrons at 116, 91, 66, 41 and 17 m. The larger capsules retain the lime plus and cobalt minus symbols.

Dim rings are set every 36 m. Between junctions the glass is nearly clear and reflects the current lane's color. The glass thickens at the split and merge, and the terminal walls are opaque warm white. The sound mix adds low propulsion hum, ring whooshes, changing outdoor ambience, and occasional wordless radio texture.

The ride computes points per metre as `(10 / 28) × red multiplier × (1 + 0.5 × max(0, actual speed factor − 1))`. Score accumulation stops at the terminal and the timer stops at the platform. The highest score and fastest completed time are stored independently per course revision. Preview actions and incomplete rides do not enter the local records.

## Further art and route work

The desktop uses procedural scenery and original sky textures embedded in the game. A fixture captured from the 8.24 km draft at seed 1145 would allow an exact comparison of that course's staggered entrances and ordered pill placements. [Sky textures and generation prompts](sky-textures.md)

Source material is under `D:\unity-spark\tube-city`. The eight Luau files describe behavior and rely on Unity Spark-specific APIs. Use `TubeCity-handoff.md` for captured scene settings and `Desktop Game Stacks.md` for the standalone engine alternatives.
