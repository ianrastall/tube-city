# Tube City for Godot

The White Line 0.8.0 uses the Godot 4.8 engine, GDScript, the compatibility renderer and an embedded Windows pack. The game uses the Godot scene tree, fonts and shaders in place of the Titania C++, Qt and CMake stack. Verification uses the Godot headless driving tests, rendered screenshots, release startup checks and the per-user Inno Setup package. The optional local launcher is a separate native MSVC program.

The White Line is the default scene in project.godot. The Windows preset exports that scene and its dependencies. Grand Tour remains in harbor.tscn. Its packaged release and its original build instructions are preserved at grand-tour-v0.4.0. The original Titania application is preserved at v0.9.1.

The installer retains the per-user Godot AppId used by Harbor Line and Grand Tour. It creates a White Line Start entry and redirects the previous Godot shortcuts if present. The original Titania installer retains its own identity. Use the portable ZIP to keep an existing Godot installation unchanged.
