# Third-party dependencies

| Dependency | Use | License and upstream |
| --- | --- | --- |
| Qt 6.12.x | Core, Gui, Widgets, SVG and deployed Windows plugins | LGPL-3.0 terms. [Qt obligations](https://www.qt.io/development/open-source-lgpl-obligations) |
| titania-ui v0.7.0 | Shared theme, settings, icons, build and installer tooling | Unlicense. [Source](https://github.com/ianrastall/titania-ui/tree/v0.7.0) |
| Rust 1.99.1 | Rust compiler and standard library. The route crate adds no dependencies. | MIT or Apache-2.0 with component notices. [Rust license](https://github.com/rust-lang/rust/blob/1.99.1/COPYRIGHT) |
| Catch2 v3 | Tests through the vcpkg manifest | BSL-1.0. [Source](https://github.com/catchorg/Catch2) |
| vcpkg | Build-time dependency resolution | MIT. [Source](https://github.com/microsoft/vcpkg) |
| MSVC 14.52 and Windows SDK | Windows build tools, including the FXC shader compiler. Setup includes the Microsoft x64 C++ runtime. The viewport uses Windows' Direct3D 11 and DXGI APIs. | Microsoft software and redist terms. [Redistribution terms](https://learn.microsoft.com/en-us/cpp/windows/redistributing-visual-cpp-files) |
| Inno Setup 6 | Windows setup and uninstaller | Separate Inno Setup terms. [Project and licensing](https://jrsoftware.org/isinfo.php) |

Setup packages Qt as separate DLLs with the LGPL-3.0 and GPL-3.0 texts and the Rust standard library notices in `licenses`. The [Qt 6.12 source archive](https://download.qt.io/archive/qt/6.12/) provides versioned source distributions. Tube City's own scaffold is MIT-licensed.
