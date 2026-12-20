# Handoff

## 10 December 2026 · 0.9.1

Junction announcements name the colors used on the lane guides and then the destinations. The City Center departure call is “Lime for Scenic Loop, white for Central, gold for Express.” The optional junction recordings use `junction-color-01.wav` through `junction-color-24.wav` so the existing direction recordings can stay in the folder. The updated recording script lists the new calls.

The first call synthesized in 5.334 seconds on Microsoft Zira, and the longest of the 25 calls took 5.664 seconds. At both the departure and a later junction, the native 5× test recorded one completed announcement before its cutoff. Both 10-second samples recorded 634 successful presents at 2734 × 1348 on the GTX 1660 Ti. Median and p95 CPU submission times were 2.474 and 3.732 ms at departure, and 2.140 and 2.795 ms on the later approach. Debug and Release passed all 12 checks.

## 10 December 2026 · 0.9.0

Up and Down set the throttle in 0.5× steps between 1× and 5×. Up or Space still starts the ride from departure. The course retains the 25 red pickups at their previous locations, with a 16× point multiplier cap and no speed pills. Manual-throttle runs use a separate record key. The guided replay confirmed all 24 junctions at 5× and reached the stop in 6:02.582 with 773,515 points.

The tube mesh opens into a glazed chamber at each split and merge. The chamber has connected roof and floor panels, destination-colored lane guides, and three framed openings separated by solid plates. Tube glass uses 30% opacity on long stretches and 60% through the junctions. The terminal walls are opaque. After the official time stops, the first-person view follows the terminal lift down 7.5 m and then displays the results.

The audio mixer uses a lower propulsion hum and steady district ambience. The periodic ring noise and radio texture were removed. The short junction whoosh still follows the distance to each split and merge. The first synthesized call was shortened to fit a 5× departure and measured 4.964 seconds. The native departure and later junction runs both recorded a complete call before their cutoffs.

### Release measurements

| Native sample on the GTX 1660 Ti, 2734 × 1348 | Presents in 10 simulation seconds | CPU submission median / p95 | Peak vertices |
| --- | ---: | ---: | ---: |
| Departure with throttle set to 5× | 634 | 2.174 / 2.550 ms | 304,926 |
| Junction approach at 5× | 634 | 2.106 / 2.449 ms | 305,544 |
| Terminal approach and lift | 716 | 0.107 / 1.885 ms | 63,858 |

The terminal check reached the official stop and rendered 134 frames while lowering the view by 7.5 m. Both Debug and Release passed all 12 checks. The installed native input check exercised the accelerator and brake, and the full installed CLI replay verified the 5× cap and 24 branch choices.

## 10 December 2026 · 0.8.0

Tube City opens directly in the ready state at departure, with the clock stopped until Space or Up Arrow. The previous menu bar and extra tabs were removed. The footer provides Pause, Restart, Practice, Records and Audio. Records includes the earlier layouts, and Audio opens the sound switches and custom recording folder.

The destination palette is more saturated and the tube glass has brighter edge panes and staggered variations in pane density. The selected lane's reflected color blends lightly over the nearby glass so that adjacent lanes retain their own colors. The terminal stays warm white.

The junction announcer starts based on anticipated speed, about twelve seconds out at 4×. The cutoff reserves roughly four tenths of a second at top speed before the split. All 25 Zira calls were synthesized to local files for timing. The longest was 7.503 seconds. A native approach at 4× confirmed that the call had already finished when the cutoff was reached.

The 4× release sample at the City Center approach presented 633 frames in ten simulation seconds on the GTX 1660 Ti. The 2734 × 1348 render buffer submitted up to 307,578 vertices, with 2.305 / 3.064 ms median / p95 CPU submission time. A Harbor junction sample at 1× on the Microsoft WARP driver recorded 628 presents at 1025 × 506, with 0.302 / 1.547 ms median / p95 CPU submission. The in-place upgrade preserved the records and Start identity. The installed native input check confirmed the direct-to-ride launch, and Debug and Release passed all 12 checks.

## 10 December 2026 · 0.7.0

Speed tops out at 4× and the red multiplier tops out at 16×. Only pickups that can change the current tally are eligible for collection and appear in the tube, markers and minimap. Blue and purple are inactive at 1×, green is inactive at 4×, and red is inactive at 16×. The guide mesh is refreshed when the visible pickup range or available pill types change. The first double chevron can appear 252 m ahead, about 2.25 seconds at 4×. The 0.6 course records remain available under their original key.

The Windows speech fallback selects a female voice and used Microsoft Zira on the development PC. A mono WAV named for a junction or the terminal takes precedence over the synthesized call. The [recording script and Audacity instructions](docs/announcement-recording.md) ship with the installer.

### Release measurements

| 10-second City Center junction sample | Render buffer | Successful presents | CPU submission median / p95 |
| --- | ---: | ---: | ---: |
| GTX 1660 Ti with female Windows speech | 2858 × 1290 | 626 | 0.115 / 2.476 ms |
| GTX 1660 Ti with a local WAV replacement | 2858 × 1290 | 600 | 0.107 / 2.300 ms |

Both native samples exercised the intersection whoosh and completed the intended call. The guided replay took the last 20 splits at 4×, verified all 24 branch choices and passed 17 inactive red pickups. It reached the terminal in 8:02.331 at a 16× multiplier with 544,092 points. Debug and Release passed all 12 checks. The upgrade preserved the existing records and Start shortcut, and the installed native smoke check and CLI passed without the Qt SDK on PATH.

## 10 December 2026 · 0.6.0

The course advances through 24 numbered junctions with a single terminal stop. The longest split-to-split section is 2,625 m, about 94 seconds at 1×. The ride now displays the next junction number, distance and estimated arrival. **Practice junctions** starts 350 m before a selected approach. **Next practice junction** loads a fresh unranked approach. Practice scores and times stay in the session.

The shared stretches before junctions 7, 13 and 19 now carry one, two and one green pills, respectively. The pickups at 12,375 m, 24,685 m, 25,160 m and 37,095 m came from the nearby branches, so the count remains 50 green and 25 of each other color. The pills lie broadside across the glass. The updated layout has its own record key and the map shows records from the previous layouts.

A short airflow swell marks splits and merges. The installed Windows voice calls the three available destinations ahead of each junction and announces the terminal. **View > Junction announcements** controls speech independently of the master ride-sound switch. The hardware render check confirmed both the intersection mix and a completed Windows speech call during the first junction approach.

### Release measurements

| 10-second junction sample | Render buffer | Successful presents | CPU submission median / p95 |
| --- | ---: | ---: | ---: |
| City Center, GTX 1660 Ti with WASAPI and speech | 2858 × 1290 | 601 | 0.164 / 2.777 ms |
| Harbor and Canal, Microsoft WARP | 1072 × 484 | 627 | 0.305 / 1.596 ms |

The straight-through CLI run picked up four greens and reached 49,365 m in 14:04.974 with 28,477 points. The guided CLI run confirmed all 24 branch choices and all 24 planned pickups, finishing in 10:09.550 with 912,736 points. Debug and Release passed all 12 checks, including practice completion without updating records.

## 10 December 2026 · 0.5.0

All 24 junctions on the 49.44 km route have at least 450 m between the previous merge and the split. Branch pickups begin at least 320 m after the split and end at least 320 m before the merge, with at least 120 m between pickups. At 3× speed, those clearances provide 5.36 seconds to read and choose a lane and 3.81 seconds to line up after the split.

The camera rolls along the center of each glass lane. Its numbered markers move with the lane midpoints. The arrow keys move one lane, the number row and numpad select a lane directly, and a click works on the glass or its marker. Space or Up Arrow starts the clock. The destination and branch choices are centered inside the view. Bright oval pills have distinct symbols and matching double chevrons.

The full native playthrough and the installed CLI replay reached the platform at 49,365 m in 10:09.550 with 912,736 points, 24 correct branch selections and all 24 planned junction pickups. The last 22 splits were taken at 3×. The native input check for the revised camera exercised Up Arrow departure, Space pause and resume, arrow steering, the number row, both numpad event forms, moving markers, and clicks on a marker and its glass lane. Debug and Release passed all 12 checks. The per-user installer upgraded the app, preserved earlier course records and the Start shortcut identity, ran the native input check and CLI without the Qt SDK on PATH, and launched the updated app from Start.

### Release measurements

| 10-second sample | Render buffer | Successful presents | CPU submission median / p95 |
| --- | ---: | ---: | ---: |
| City Center, GTX 1660 Ti and WASAPI | 2858 × 1290 | 626 | 0.263 / 3.103 ms |
| Harbor and Canal, GTX 1660 Ti | 2858 × 1290 | 628 | 0.169 / 2.320 ms |
| Skyline and Gardens, GTX 1660 Ti | 2858 × 1290 | 628 | 0.112 / 2.417 ms |
| Market and Towers, GTX 1660 Ti | 2858 × 1290 | 628 | 0.183 / 2.257 ms |
| Harbor and Canal, Microsoft WARP | 1072 × 484 | 624 | 0.506 / 7.127 ms |

Peak vertex counts in the hardware samples ranged from 163,560 to 315,912. The HUD uploads only its changed regions. CPU submission timing includes HUD painting and texture uploads. Present counts measure successful swap-chain submissions. The departure run confirmed nonzero PCM to WASAPI.

## 10 December 2026 · 0.4.0

The first-person course now spans 49.44 km. It retains 125 pills, with 50 green and 25 of each other color, puts at least 90 m between pickups, and keeps branch pickups 225 m from splits and merges. Five color-matched chevrons precede each enlarged capsule. Earlier course scores and times remain visible separately.

The ride adds glowing rings at 36 m intervals, a heading-up minimap with pickup markers, and named routes with lane groups and matching colors on the map. The glass is clearest between junctions, gains tint near splits and merges, and becomes opaque ivory at the terminal. Surroundings vary in building density and height, with quieter squares, planted pockets, cargo piers and boats among the developed blocks. A separate Windows audio worker mixes a low vehicle hum, ring whooshes, district ambience and occasional wordless radio noise. **View > Ride sound** mutes and unmutes the mix.

Both Titania configurations pass all 11 checks. The installer upgraded in place, preserved the earlier course data and Start identity, and ran the installed app and CLI without the Qt SDK on PATH. `--district-preview 5` opens a paused view inside the terminal without writing course records.

### Release measurements

| 10-second district sample | GeForce GTX 1660 Ti presents | CPU submission median / p95 |
| --- | ---: | ---: |
| City Center departure, audio enabled | 600 | 0.141 / 0.175 ms |
| Harbor and Canal | 598 | 0.129 / 0.162 ms |
| Skyline and Gardens | 600 | 0.102 / 0.124 ms |
| Market and Towers | 598 | 0.128 / 0.157 ms |

The viewport was 2,504 × 1,058–1,064 pixels, with one mesh-generation worker. The Harbor sample on Microsoft WARP reported 628 presents with its reduced pixel budget and 0.340 / 0.496 ms median / p95 CPU submission. These counts measure successful submissions and CPU timing excludes GPU completion. The departure run confirmed that the audio worker sent nonzero PCM to WASAPI.

On one simulation thread, `tube-city-cli --replay` reached 49,365 m with 21,958 points in 1,179.391 seconds and one pickup. Output matched over 15 runs. Median wall time was 13.85 ms and maximum was 26.97 ms, including startup and output capture.

## 10 December 2026 · 0.3.0

Each district has an embedded sky panorama, a separate lighting and fog palette, and a landmark designed for its surroundings. City Center has a sunset viaduct, Harbor and Canal has a lighthouse and docks, Skyline and Gardens has the conservatory and planted terraces, and Market and Towers has an illuminated clock tower and market awnings. The buildings have more varied profiles and façade details. The tube adds double collars, panel seams and sky reflections. The four original PNGs and their built-in ImageGen prompts are documented in [Sky textures](docs/sky-textures.md).

The new layout contains 50 green pills and 25 each of blue, purple and red. Lanes are unique within each junction and at departure. Picks have a 60 m minimum gap, branch picks clear both ends by 150 m, and the departure picks clear both ends of their stretch by at least 72 m. The floor plates start 84 m before pickup and repeat the pill symbol. The current course has a separate records key, and the route map shows the previous layout's records when they exist.

Both Titania presets pass all 11 checks. The Rust tests verify the exact count, spacing, lane uniqueness, branch clearance and pickup effects. The view-model tests verify that current and previous course records remain separate. The four district views were inspected on Windows. The installed app passed its smoke test without the Qt SDK on PATH and opened to the updated map from Start.

### Release measurements

| 10-second district sample | GeForce GTX 1660 Ti presents | CPU submission median / p95 | Peak submitted vertices |
| --- | ---: | ---: | ---: |
| City Center, departure | 600 | 0.165 / 0.200 ms | 251,760 |
| Harbor and Canal | 600 | 0.174 / 0.211 ms | 251,838 |
| Skyline and Gardens | 601 | 0.137 / 0.171 ms | 301,548 |
| Market and Towers | 600 | 0.159 / 0.194 ms | 297,846 |

All samples used a 2,504 × 1,234 viewport and one mesh worker. The Harbor sample also finished in WARP with 465 presents, a median / p95 of 0.461 / 0.672 ms and a 518,400-pixel render budget. CPU submission excludes GPU completion. Use `TubeCity.exe --district-preview <1–4> --render-check <report-path>` for the measurements and omit the report switch for a paused visual preview.

The no-input `tube-city-cli --replay` printed the same result across 15 sequential runs on one simulation thread. It stopped at 32,910 m with 14,637 points, 787.465 s and one pickup. Median wall time was 12.89 ms and maximum was 27.29 ms including startup and output capture.

## 10 December 2026 · 0.2.0

The expanded 32.96 km course is playable in 3D. The 120 Hz Rust simulation handles acceleration, linked lane rolls, branch commitment, 104 lane-specific pickups, scoring and the terminal stop. Score and time save separately after a completed run and reload from local settings. The Direct3D 11 viewport adds a procedural dusk skyline and clouds, window and lane lighting, transparent glass, pill symbols, water, piers, cranes and antialiasing.

Both Titania presets pass all 11 checks. The tests cover all four pickup effects, choosing and leaving a branch, the whole course, pause behavior and record persistence. The per-user upgrade preserved settings and the Start identity. The installed app and CLI passed without the Qt SDK on PATH. Windows visual checks exercised launch, live pickups, camera roll and pause.

### Release measurements

| Check | Result |
| --- | --- |
| `tube-city-cli --replay` | 32,910 m stop, 69,756 points, 594.423 s and four pickups. The output matched across 15 sequential launches, with an 11.12 ms median and 22.40 ms maximum including startup and stdout. One simulation thread. |
| 3D departure on GeForce GTX 1660 Ti | 2,504 × 1,234 viewport, 600 presents in 10 simulated seconds, 0.207 ms median and 0.277 ms p95 CPU submission time. Peak 234,606 submitted vertices. |
| 3D departure on Microsoft WARP | 2,504 × 1,234 viewport with a 518,400-pixel render budget, 531 presents in 10 simulated seconds, 0.508 ms median and 0.870 ms p95 CPU submission time. Peak 190,452 submitted vertices. |

The two rendering checks ran the same no-input departure, with one mesh-generation worker. CPU submission times measure time in the viewport render call and exclude GPU completion. Run them with `TubeCity.exe --render-check <report-path>` and optionally set `TUBECITY_SOFTWARE_RENDERER=1`.

## 10 December 2026 · 0.1.0

Created from the Titania template with titania-ui v0.7.0. The default tab is a scrollable, four-sector map of the 32.96 km course. The lane preview lets the user roll between eight lanes and try all four pill effects. The Rust core feeds the desktop app, C ABI DLL and CLI. The profile retains the original six split/merge spans and adds 18 junctions with schematic pill placements.

The [GUI plan](docs/gui-plan.md) covers the 3D viewport, route fixture, full simulation, HUD and independent score and time records.

Both Titania presets pass the 10 CTest entries. The unsigned per-user installer was exercised with a temporary install and uninstall. It launched the app without the Qt SDK on PATH, verified the Start shortcut identity and ran the installed CLI. The app was also installed and opened from Start for a visual check.

## Performance

The Release `tube-city-cli --route` command reported the 32,960 m, eight-lane, 24-junction, 96-pill profile. On the development PC, 15 sequential launches after one warm-up had a 10.17 ms median and a 19.36 ms maximum, including process launch and stdout capture. The CLI uses no worker threads, and every run printed identical output. Mesh generation, simulation and frame pacing are future benchmarks.
## Harbor Line 0.1.0 for Godot

The Windows installer and portable ZIP contain the same embedded x64 game. Setup, silent uninstall and both packaged executables passed a local smoke test. The headless suite covers 15 direct rides, all nine combinations of loop entrance and exit, repeated laps, motor pitch, pause, restart and course selection. Run the suite in the godot directory using the instructions there.
