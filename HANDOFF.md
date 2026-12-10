# Handoff

## 10 December 2026 · 0.1.0

Created from the Titania template with titania-ui v0.7.0. The default tab is a scrollable, four-sector map of the 32.96 km course. The lane preview lets the user roll between eight lanes and try all four pill effects. The Rust core feeds the desktop app, C ABI DLL and CLI. The profile retains the original six split/merge spans and adds 18 junctions with schematic pill placements.

The [GUI plan](docs/gui-plan.md) covers the 3D viewport, route fixture, full simulation, HUD and independent score and time records.

Both Titania presets pass the 10 CTest entries. The unsigned per-user installer was exercised with a temporary install and uninstall. It launched the app without the Qt SDK on PATH, verified the Start shortcut identity and ran the installed CLI. The app was also installed and opened from Start for a visual check.

## Performance

The Release `tube-city-cli --route` command reported the 32,960 m, eight-lane, 24-junction, 96-pill profile. On the development PC, 15 sequential launches after one warm-up had a 10.17 ms median and a 19.36 ms maximum, including process launch and stdout capture. The CLI uses no worker threads, and every run printed identical output. Mesh generation, simulation and frame pacing are future benchmarks.
