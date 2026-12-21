# Tube City · The White Line 0.8.0

Open project.godot in Godot 4.8 and press F5. The Windows preset embeds the White Line scene, its scripts and shaders, and the shared route definitions. See [README.md](README.md) for the build and test commands and [docs/titania-exceptions.md](docs/titania-exceptions.md) for the Godot tooling.

## Windows x64 verification for 0.8.0

The 120 Hz suite checked 8,400 transfers across 28 incoming paths and 100 lanes at 50, 650 and 1,000 m/s. The open gap took 1.85 seconds in the Gardens preview and 1.20 seconds in the straight maximum-speed test. The peak sampled guide acceleration was 3.83 m/s². The tests covered portal clearance, velocity at the guide ends, coil and jet forces, lane lock, throttle changes, pause, rolling start and the Circle seam. All four drives reached Harbor Terminal from rest at maximum cruise in 3,449.4–3,449.9 simulated seconds. All planned stops were visited. The maximum recorded load was 1.39 g. See the [physics notes](white_line/PHYSICS.md) for model limits.

Both Windows packages matched the release executable by SHA-256. Three consecutive launches of the extracted build through eight headless frames and exit took 1.31 s, 0.83 s and 0.84 s with default engine thread settings. The per-user installer registered 0.8.0 and created a Start shortcut. Its target ran for 12 rendered frames on a GTX 1660 Ti. The test uninstall removed the executable, shortcut and registration. The screenshot run generated 29 views at 1280 × 720.

## Windows x64 verification for 0.7.0

At 120 Hz, the suite checked 8,400 transfers covering 28 incoming paths, 100 lanes and three speeds per path (10 m/s, 75% of the approach limit and the limit itself). It checked portal alignment, transverse velocity, acceleration, jerk and required thrust. The Gardens preview crossed in 27.41 seconds with 4.70 kN peak net cross force. The maximum sampled thrust across the flight checks was 16.48 kN. All three scheduled drives completed their stops and Free drive reached the terminal. At maximum cruise, the four runs took 42.3 to 44.4 simulated minutes. See [flight physics](white_line/PHYSICS.md) for assumptions.

The installed and portable executables matched the release export by SHA-256. Three sequential headless launches of the extracted Windows release through eight frames and exit took 1.16 s, 1.02 s and 0.64 s with default engine thread settings. The temporary per-user installer registered 0.7.0 and created a Start shortcut. Its target rendered 12 frames on a GTX 1660 Ti with the compatibility renderer. Uninstall removed the registration, shortcut and executable.

## Windows x64 verification for 0.6.0

The fixed 120 Hz suite passed 8,400 flight checks across 28 incoming paths, 100 lanes and three forward speeds (50, 650 and 1,800 m/s). It checked the computed endpoint, maximum rise, lane at touchdown and forward speed. All three planned drives visited their four stops, and Free drive reached the terminal. The suite also checked pausing in flight, numeric lane entry, steering, route changes and the Circle seam.

The portable and installed executables matched the tested release export by SHA-256. Three sequential headless launches of the unpacked Windows release through eight frames and exit took 1.94 s, 0.64 s and 0.64 s with the default engine thread settings. The temporary per-user installation created the expected Start shortcut. Its target ran for 12 rendered frames on a GTX 1660 Ti with Godot’s compatibility renderer. Uninstall removed the shortcut, program and registration.

## Grand Tour release history

The Grand Tour scene remains at harbor.tscn. Use the grand-tour-v0.4.0 tag for its original release project and packaging settings.

## Race verification

The 49.44 km course has six 8.24 km legs. Each leg includes one shared ring and six bypasses. The renderer keeps the opening leg for restart, builds the next leg in 32 m sections, and releases previous legs as you advance.

The fixed 120 Hz tests cover all 288 fork lane choices, 15 direct rides, 63 loop entrance and exit combinations (54 Grand Tour and nine Harbor Sprint), repeated laps, signs, audio, pause, restart, replay, course switching and loading the next leg at a simulated 20 frames per second. Scripted winning times were 536.60 seconds on Grand Tour, 97.33 on City Dash, 34.26 on Harbor Sprint and 31.59 on Classic. The clock excludes the countdown and the 120 m runout.

The rendered shell test uses a magenta background to detect gaps in the tube. All 1,935 Grand Tour views passed on a GTX 1660 Ti using the Godot 4.8 compatibility renderer. Run it with a display using the following command.

    godot --script res://tests/shell.gd --audio-driver Dummy --resolution 854x480

## Windows x64 release 0.3.0

The portable ZIP contained the same executable as the tested Godot release export. Three consecutive headless launches of the unpacked executable through six frames and exit took 2.26 s, 1.52 s and 1.29 s on the build machine. All three exited cleanly.

## Windows x64 release 0.4.0

The executable extracted from the portable ZIP matched the tested release export by SHA-256. Three headless launches through six frames and exit took 2.32 s, 1.48 s and 1.49 s on the build machine. All three exited cleanly.
