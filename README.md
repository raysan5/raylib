# raylib

A C library for learning and enjoying videogame programming.

raylib provides the building blocks for games and graphical applications, including window management, input, graphics and audio. It is suited to education, prototyping and tooling: you write code rather than work in a visual editor.

## Quick start

From a raylib repository checkout, use Zig to compile and run the basic window example. The Zig build requires the minimum version specified in [build.zig.zon](build.zig.zon) and may require platform-specific dependencies; see the [platform setup guides](https://github.com/raysan5/raylib/wiki#development-platforms).

```sh
zig build core_basic_window
```

The example opens a window and draws text. Its core looks like this:

```c
#include "raylib.h"

int main(void)
{
    InitWindow(800, 450, "raylib example - basic window");
    while (!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        DrawText("Congrats! You created your first window!", 190, 200, 20, LIGHTGRAY);
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
```

See the complete [basic window example](examples/core/core_basic_window.c) and the [examples collection](examples/README.md) for more programs. For your own application, install a library release or follow the platform guides below.

## Highlights

- **Cross-platform**: targets include Windows, Linux, macOS, Android, the web and Raspberry Pi.
- **Graphics**: draw 2D shapes and textures, or use 3D models, animation, materials and shaders.
- **Audio**: load and play sounds and music, including streaming audio.
- **Input and windows**: manage windows and input through a C API.
- **Rendering backends**: use OpenGL or the optional software renderer.
- **Language bindings**: use community-maintained [bindings and wrappers](BINDINGS.md) for other languages.

## Installation

Prebuilt libraries for Windows, Linux, macOS, Android and HTML5 are available from [GitHub Releases](https://github.com/raysan5/raylib/releases). raylib is also available through package managers on multiple operating systems.

For building and using raylib on your target, follow the [platform setup guides](https://github.com/raysan5/raylib/wiki#development-platforms). The [projects directory](projects/README.md) contains templates for different development environments.

## Learning and reference

raylib is designed to be learned by reading code and examples. The [cheatsheet](https://www.raylib.com/cheatsheet/cheatsheet.html) lists API functions with short descriptions; the [wiki](https://github.com/raysan5/raylib/wiki) covers design and platform setup.

- [Examples collection](examples/README.md) and [online examples](https://www.raylib.com/examples.html)
- [raylib architecture](https://github.com/raysan5/raylib/wiki/raylib-architecture)
- [Public C API](src/raylib.h)
- [raymath](src/raymath.h) for vectors, matrices and quaternions; [rlgl](src/rlgl.h) for the graphics abstraction layer

## Development

To compile all examples from the repository root with Zig:

```sh
zig build examples
```

See [Building the examples](examples/README.md) for individual examples and GNU make targets. CMake builds require CMake 3.22 or newer. Its options include `PLATFORM`, `OPENGL_VERSION`, `BUILD_EXAMPLES` and `BUILD_SHARED_LIBS`; see [CMakeOptions.txt](CMakeOptions.txt). On Linux, a desktop build cannot disable both X11 and Wayland support.

## Limitations

- By default, raylib uses a single window and OpenGL context; multi-window support is not provided.
- Resizing or moving a window stops the rendering loop on platforms that support a window.
- Render textures are vertically flipped as provided by OpenGL; drawing them flipped is the application's responsibility.
- Font rasterization has lower quality than some alternatives, and text drawing does not support right-to-left text, ligatures or emoji.

## Contributing

Read [CONTRIBUTING.md](CONTRIBUTING.md) before contributing. See [SECURITY.md](SECURITY.md) for reporting security issues.

## License

raylib is available under the zlib/libpng license; see [LICENSE](LICENSE). The [dependency licenses](https://github.com/raysan5/raylib/wiki/raylib-dependencies) are documented separately.
