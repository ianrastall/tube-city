# Tube City GUI and port plan

## Route map

The desktop starts on the route map. The expanded profile covers 32.96 km, four times the 8.24 km Unity Spark draft. The first six junctions use the draft's split and merge distances. Three new sectors add 18 junctions with distinct spacing. The current schematic previews two side branches per junction and four markers per junction. Its 96 preview placements use a deterministic distribution of 24 markers per pill type.

| Sector | Distance | Scenery direction |
| --- | --- | --- |
| City Center | 0–8.24 km | Preserve the draft's city, first six split/merge points and eight-lane tube |
| Harbor and Canal | 8.24–16.48 km | Piers, cranes, water channels and bridges |
| Skyline and Gardens | 16.48–24.72 km | Long climbs, tall towers, terraces and parks |
| Market and Towers | 24.72–32.96 km | Market roofs, rail viaducts and the terminal approach |

In the playable version, each branch needs a lane group, elevation and direction, span and handcrafted pill strategy. Preserve the original plain and staggered entrances when transferring the detailed City Center rules. Give time-oriented routes reliable green pills and score-oriented routes an earlier chance to build a red multiplier. Place mixed sequences where learning the route rewards both goals. Tune from complete reference runs and keep route revisions on separate record boards.

## Screens and interaction

| Screen or state | Layout and behavior |
| --- | --- |
| Route map | Large, scrollable route diagram, with one row per sector and a pill legend. In the playable version, add a route selector and a **Start ride** command. Show the highest score and fastest completed time for the selected course separately. |
| Lane preview | Eight-lane cross section, current lane, roll controls and a pill tester. Changes to speed, red multiplier and points per metre appear immediately. |
| Ride | A large 3D viewport with a compact stats row for score, speed, multiplier and time. Show a heading-up local map and a labelled lane ring near a split. Branch names and pill symbols accompany color. |
| Pause | An explicit pause/resume command and a choice to restart or return to the map. Paused time does not count toward the elapsed ride time. |
| Terminal | Show final score and elapsed time, with distinct indicators for each new record. Offer **Ride again** and **Route map**. |
| Settings | Shared Titania appearance settings, then graphics quality and input settings when the renderer and rider exist. On graphics failure, show a message with a route back to the map and settings. |

The native menu bar gives keyboard access to Settings, full screen and route controls. In the ride, Left and Right roll one lane. Holding 2 or 3 with an arrow rolls that many, including the numpad keys. Leave 3D view space for the route and use fill layouts for desktop resizing instead of porting the browser's fixed 75% crop. Test 125%, 150% and 200% Windows scaling, keyboard-only control and the 800 × 500 minimum window.

## Pill and record rules

| Pill | Effect |
| --- | --- |
| Green `+` | Add 0.5× base speed, up to 3× |
| Blue `−` | Subtract 0.5× base speed, down to 1× |
| Purple `↺` | Reset to 1× speed and keep the red-pill multiplier |
| Red `×` | Double the points multiplier, up to 32× |

The scaffold computes points per metre as `(10 / 28) × red multiplier × (1 + 0.5 × (speed factor − 1))`. The full rider will apply the same speed bonus to its actual speed through acceleration and deceleration. Track highest score and fastest completed time independently per route revision. Score accumulation stops at the terminal and the timer stops at the platform. Preview actions, incomplete rides and debug jumps do not enter records. Keep the first desktop release offline with local records.

## Port sequence

1. Capture a fixture from the 8.24 km draft at route seed 1145. Check the ordered pill positions and kinds, lane groups at staggered entrances, point tally and terminal stop. Verify the exported files against the live draft where their defaults and saved scene values differ.
2. Port route positions, branching and the fixed-step ride simulation to Rust. Add signed lane steps, distance-crossing detection for pills, actual speed integration, score and elapsed time. Add a timed replay to the CLI for correctness and Release profiling.
3. Render a short D3D11 test segment. Generate route and city chunk meshes on workers, publish immutable buffers, upload bounded chunks, then render opaque scenery before glass and overlays. Profile at 1080p on an integrated GPU with a 60 fps target and evaluate a 30 fps low tier.
4. Connect the HUD, minimap and terminal summary. Compare repeatable rides against the draft and tune all four map sectors.
5. Recreate or import the tower textures, skies and remaining scene assets only after checking redistributable source and licenses. The texture generator is available in the source folder. The four sky images and cover image were referenced in the handoff and were absent from the supplied folder.

Source material is under `D:\unity-spark\tube-city`. The eight Luau files describe behavior and rely on Unity Spark-specific APIs. Use `TubeCity-handoff.md` for captured scene settings and `Desktop Game Stacks.md` for the standalone engine alternatives.
