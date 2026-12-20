# Tube City · Grand Tour

The Godot project now lives at the repository root. See [README.md](README.md) for build commands and [docs/titania-exceptions.md](docs/titania-exceptions.md) for the edition-specific tooling. The original desktop game is preserved at v0.9.1. The solo Godot release is preserved under godot/ at harbor-v0.1.0.

## Race verification

The 49.44 km course has six 8.24 km legs. Each leg includes one shared ring and six bypasses. The renderer keeps the opening leg for restart, builds the next leg in 32 m sections, and releases previous legs as you advance.

The fixed 120 Hz tests cover all 288 fork lane choices, 15 direct rides, 63 loop entrance and exit combinations (54 Grand Tour and nine Harbor Sprint), repeated laps, signs, audio, pause, restart, replay, course switching and loading the next leg at a simulated 20 frames per second. Scripted winning times were 536.60 seconds on Grand Tour, 97.33 on City Dash, 34.26 on Harbor Sprint and 31.59 on Classic. The clock excludes the countdown and the 120 m runout.

The rendered shell test uses a magenta background to detect gaps in the tube. All 1,935 Grand Tour views passed on a GTX 1660 Ti using the Godot 4.8 compatibility renderer. Run it with a display using the following command.

    godot --script res://tests/shell.gd --audio-driver Dummy --resolution 854x480

## Windows x64 release 0.3.0

The portable ZIP contained the same executable as the tested Godot release export. Three consecutive headless launches of the unpacked executable through six frames and exit took 2.26 s, 1.52 s and 1.29 s on the build machine. All three exited cleanly.

## Windows x64 release 0.4.0

The executable extracted from the portable ZIP matched the tested release export by SHA-256. Three headless launches through six frames and exit took 2.32 s, 1.48 s and 1.49 s on the build machine. All three exited cleanly.
