# Harbor Line for Godot

The Harbor Line release is a separate Windows game in the godot directory. It uses Godot 4.8, GDScript, the compatibility renderer, Godot controls, Windows speech and the embedded Windows export template. This edition uses the Godot scene, headless ride tests and dedicated Inno Setup build in place of the CMake, Qt, Rust and Direct3D build and test presets. Its optional developer launcher uses native MSVC.

The per-user Harbor Line installer has a separate AppId, executable and Start menu name so it can coexist with the Titania game. It does not change the original installer identity. The optional launcher is local to a developer checkout and is excluded from the game packages.
