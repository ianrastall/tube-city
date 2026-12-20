# Tube City · Harbor Line

The Godot project now lives at the repository root. See [README.md](README.md) for build commands and [docs/titania-exceptions.md](docs/titania-exceptions.md) for the edition-specific tooling. The original desktop game is preserved at v0.9.1. The solo Godot release is preserved under godot/ at harbor-v0.1.0.

## Race verification

The fixed 120 Hz simulation tests exercise 15 direct rides, all nine pairs of loop entrances and exits, repeated laps, signs, audio, pause, restart, replay, course changes and a winning run on each course. The boost run took 34.26 seconds on the loop course and 31.59 seconds on Classic. The race clock excludes the countdown.

For the wall geometry check, the background was changed to magenta in memory. Across 742 sampled views near junctions, merges and the wrap point on both courses, no background pixels appeared. The check ran in Godot 4.8 with the compatibility renderer on a GTX 1660 Ti.
