# Tube City · Grand Tour

The Godot project now lives at the repository root. See [README.md](README.md) for build commands and [docs/titania-exceptions.md](docs/titania-exceptions.md) for the edition-specific tooling. The original desktop game is preserved at v0.9.1. The solo Godot release is preserved under godot/ at harbor-v0.1.0.

## Race verification

The fixed 120 Hz tests cover all 48 lane choices at the six new forks, 15 direct rides, all nine pairs of loop entrances and exits, repeated laps, signs, audio, pause, restart, replay and switching courses. The scripted winning lines took 97.33 seconds on Grand Tour, 34.26 seconds on Harbor Sprint and 31.59 seconds on Classic. The countdown is excluded. The Grand Tour clock stops before the 120 m station runout.

For the wall geometry check, the background was changed to magenta in memory. Across 1,134 views of the new forks and merges and 1,195 views around the Harbor junctions, merges and loop seam on all three courses, no background pixels appeared. The check ran in Godot 4.8 with the compatibility renderer on a GTX 1660 Ti.

## Windows x64 release 0.3.0

The portable ZIP contained the same executable as the tested Godot release export. Three consecutive headless launches of the unpacked executable through six frames and exit took 2.26 s, 1.52 s and 1.29 s on the build machine. All three exited cleanly.
