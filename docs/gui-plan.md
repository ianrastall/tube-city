# Tube City route and GUI design

## Course

The 49.44 km profile includes 24 junctions in four districts. Each junction offers a main tube and two named side branches. One red pill comes before the first split, and each junction has one red pill on a side branch.

| Sector | Distance | Scenery direction |
| --- | --- | --- |
| City Center | 0–12.36 km | Copper sunset, a sandstone viaduct, stepped towers and quiet civic squares |
| Harbor and Canal | 12.36–24.72 km | Cool marine haze, lighthouse lanterns, cargo boats, dock cranes and reflecting water |
| Skyline and Gardens | 24.72–37.08 km | Bright cumulus, a glass conservatory, more open planted terraces and white needle towers |
| Market and Towers | 37.08–49.44 km | Indigo twilight, a clock tower, lit awnings and varied blocks of apartment towers |

Lanes **2** and **8** continue straight. Lanes **3**, **6** and **9** select the right branch. Lanes **1**, **4** and **7** select the left branch. The branch is decided at the split and stays selected through the merge. The centered destination changes as the player selects lanes. The branch choices appear up to 690 m ahead, with at least 450 m between the preceding merge and the split. That leaves at least 3.21 seconds in the common tube at 5× speed.

## Screens and interaction

| Screen or state | Layout and behavior |
| --- | --- |
| Departure | Tube City opens at the start of the route with the clock stopped. The view and lane inputs are available immediately. **Space** or **Up Arrow** starts the ride. |
| Ride | The camera follows the center of the glass lane and rolls with the tube. On approach each lane picks up its destination color, with variations across adjacent panes. The numbered markers, branch choices, heading-up minimap and estimated time to the next split are drawn inside the view. |
| Pause | **Space** or **Pause** freezes the simulation and timer. **Up Arrow** also resumes the ride. Losing application focus pauses the ride. |
| Practice | **Practice** loads an approach 350 m before a split. **Next junction** loads the next approach. **Full ride** returns to departure. |
| Terminal | The ride brakes and stops on a lift. The first-person view descends 7.5 m with the lift before displaying score and time. **Ride again** queues the next ride. |
| Audio and records | **Audio** opens the two sound switches and the recordings folder. **Records** shows the current and earlier course results. |

**Up** and **Down** raise or lower the throttle by 0.5× per step, between 1× and 5×. **Left** and **Right** roll one lane. The numpad, number row and mouse select a lane directly. **F11** toggles full screen.

## Red pills, junctions and sound

A red **⊕** pill doubles the points multiplier, up to 16×. The course has 25 red pickups. Each branch pickup leaves at least 320 m to the split and merge, or 2.29 seconds at 5×. The first double chevron appears up to 310 m ahead, about 2.21 seconds at 5×. The other pairs are placed 235, 165, 100 and 45 m ahead. At the multiplier cap, the pill and its cues disappear.

Each split and merge uses a shared glazed chamber, with illuminated lane guides and three separate tube openings. Glass is 30% opaque on long stretches, 60% through each junction, and fully opaque at the terminal. Dim visual rings appear every 36 m in the open tube. The sound mix has a subdued propulsion hum, steady district ambience and a whoosh at splits and merges. The local Windows voice announces the branch names in advance and calls the terminal. The **Junction announcements** setting in **Audio** controls speech separately.

The ride computes points per metre as `(10 / 28) × red multiplier × (1 + 0.5 × max(0, actual speed factor − 1))`. Score accumulation stops at the terminal and the timer stops at the platform. The highest score and fastest completed time from full rides are stored independently per course revision.

## Further art and route work

The desktop uses procedural scenery and original sky textures embedded in the game. A fixture captured from the 8.24 km draft at seed 1145 would allow an exact comparison of that course's staggered entrances and ordered pill placements. [Sky textures and generation prompts](sky-textures.md)

Source material is under `D:\unity-spark\tube-city`. The eight Luau files describe behavior and rely on Unity Spark-specific APIs. Use `TubeCity-handoff.md` for captured scene settings and `Desktop Game Stacks.md` for the standalone engine alternatives.
