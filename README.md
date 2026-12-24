# OSHGui

![Example](docs/example.png)

A retained mode user interface library for C++ and Rust: forms, buttons, text boxes, sliders, lists, color pickers, tabs and more.

OSHGui is only the user interface. It does not create windows. Your program (or the program it is loaded into) owns the window and the graphics device, sends the input and OSHGui draws into it.

- Windows, macOS and Linux, as a static or a shared library
- draws with Direct3D 11 or Direct3D 10 itself, or gives you triangle lists for any other API (OpenGL, Vulkan, Metal, SDL, wgpu, ...)
- no runtime dependencies except system libraries, FreeType is inside of the library
- a font is built in, so text works without any files. Any number of installed fonts and TTF/OTF files can be used too, also for single controls.
- a dark default theme, every color can be changed at runtime
- images and button icons from PNG, JPEG, BMP, GIF, TGA or raw pixels

## Download

Every [release](https://github.com/hasirciogluhq/OSHGui/releases) has a static and a shared package for:

| | x64 | arm64 | x86 |
|---|---|---|---|
| Windows (MSVC) | yes | | yes |
| Linux (glibc 2.35+) | yes | yes | |

macOS works too, but there are no packages for it yet: [build](#build) it from the sources.

`include/OSHGui` has the headers and `lib` (`bin` for DLLs) the library.

## C++

`Bindings/oshgui.hpp` is a header only C++17 wrapper of the C API in `Bindings/oshgui.h`. It works with both library types and every compiler.

```cpp
#include <OSHGui/Bindings/oshgui.hpp>

oshgui::Gui gui(800, 600);
// or on Windows: auto gui = oshgui::Gui::d3d11(device, context, 800, 600);

oshgui::Form form("Hello", 50, 50, 300, 200);
oshgui::Label label(form, "Not clicked", 10, 10);
oshgui::Button button(form, "Click me", 10, 40);
button.set_icon(oshgui::Image::file("icon.png"));
button.on_click([=] { label.set_text("Clicked"); });
form.show();

// every frame
gui.mouse_move(x, y);
gui.mouse_button(OSHGUI_MOUSE_LEFT, true, x, y);
gui.text("typed text");
const oshgui_draw_data data = gui.render(); // empty with Direct3D, it is already drawn
```

[examples/sdl/main.cpp](examples/sdl/main.cpp) is a complete program that uses SDL3 for the window.

Linking the static library:

| | also link |
|---|---|
| Windows | `user32 advapi32 d3d10 d3dcompiler`, runtime `/MD` |
| macOS, Linux | the C++ standard library |

The original C++ classes (`OSHGui.hpp`) are part of the static library. The shared library only exports the C API.

Fonts and theme:

```cpp
gui.set_default_font(oshgui::Font::name("Arial", 9), oshgui::Font::file("bold.ttf", 9)); // before controls are created
label.set_font(oshgui::Font::builtin(14, true));
gui.set_theme_color(OSHGUI_THEME_ACCENT, 0xFF4080FF);
oshgui::Form plain("", 50, 50, 300, 200); // no title: no caption bar
```

## Rust

```toml
[dependencies]
oshgui = { git = "https://github.com/hasirciogluhq/OSHGui", tag = "v1.0.0" }
# features = ["shared"] links the shared library
```

Set `OSHGUI_LIB_DIR` to the `lib` directory of a downloaded package. Without it, the library is built from the sources, which needs [xmake](https://xmake.io).

```rust
use oshgui::{Container, Control, Gui, Text};

let mut gui = Gui::new(800, 600)?;
let form = gui.form("Hello", 50, 50, 300, 200)?;
let label = form.label("Not clicked", 10, 10)?;
let button = form.button("Click me", 10, 40)?;
button.on_click(move || label.set_text("Clicked").unwrap())?;
form.show()?;

let frame = gui.render()?; // frame.textures(), frame.vertices(), frame.commands()
```

## Build

```sh
xmake f -m release -k static   # or -k shared
xmake
xmake install -o package oshgui

xmake f --examples=y && xmake && xmake run example
xmake f --tests=y && xmake && xmake test
```

## Notes

- All calls have to come from one thread, usually the one that renders.
- Text is UTF-8. Western European and Turkish letters can be shown.

## License

Free to use, change and sell, also inside of commercial and closed source products. Publishing the library itself under another name, as your own UI library, is not allowed. See [LICENSE](LICENSE) for the exact terms.

This is a fork of [OSHGui by KN4CK3R](https://github.com/KN4CK3R/OSHGui), the original code stays under the MIT License. Licenses of the included libraries and fonts are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt).
