# Harbor Line for Godot

The default branch builds Harbor Line for Windows from project.godot at the repository root. The original Titania application and its build presets remain at the v0.9.1 tag. It uses Godot 4.8, GDScript, the compatibility renderer, Godot controls, Windows speech and the embedded Windows export template. For this edition, open harbor.tscn, test with tests/roundabout.gd and package with installer/build.ps1. The CMake, Qt, Rust and Direct3D build and test presets apply to the Titania tag. Its optional developer launcher uses native MSVC.

The per-user Harbor Line installer has a separate AppId, executable and Start menu name so it can coexist with the Titania game. It does not change the original installer identity. The optional launcher is local to a developer checkout and is excluded from the game packages.
