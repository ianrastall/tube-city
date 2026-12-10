# Handoff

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
