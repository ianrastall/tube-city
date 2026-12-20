# Tube City for Godot

Grand Tour builds from project.godot at the repository root. The original Titania application and its CMake, Qt, Rust and Direct3D presets remain at the v0.9.1 tag. The Godot edition uses Godot 4.8, GDScript, the compatibility renderer, Godot controls, Windows speech and the embedded Windows export template. Open harbor.tscn, test with tests/roundabout.gd and package with installer/build.ps1. The optional developer launcher uses native MSVC and is excluded from game packages.

Grand Tour keeps the per-user Godot installer identity introduced with Harbor Line. It creates a Grand Tour Start entry and updates the previous Harbor Line shortcut if present. The Titania installer retains its own AppId and executable. The portable ZIP can run separately from either installation.
