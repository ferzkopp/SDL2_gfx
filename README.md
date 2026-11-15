# SDL2_gfx

Graphics primitives (line, box, circle, polygon, ...), surface rotozoomer, framerate control and
image filters for [SDL2](https://github.com/libsdl-org/SDL).

![Screenshot of Filled Circle Test](Screenshots/FilledCircle.jpg)

## Components

| Component | Header | Description |
|---|---|---|
| Graphics primitives | `SDL2_gfxPrimitives.h` | Pixels, lines (plain, anti-aliased, thick), rectangles, rounded boxes, circles, arcs, ellipses, pies, triangles, polygons (filled, textured), Bézier curves, 8x8 bitmap font text — drawn with an `SDL_Renderer` |
| Rotozoomer | `SDL2_rotozoom.h` | Rotate, zoom, shrink and flip `SDL_Surface`s (with optional smoothing) |
| Framerate control | `SDL2_framerate.h` | Simple frame-rate limiter (`FPSmanager`) |
| Image filters | `SDL2_imageFilter.h` | Byte-buffer arithmetic and filter functions (add, mean, multiply, shift, binarize, ...) |

SDL2_gfx works with SDL 2.0 (for SDL 1.2 use [SDL_gfx](https://github.com/ferzkopp/SDL_gfx), for SDL3
use [SDL3_gfx](https://github.com/ferzkopp/SDL3_gfx)).

## Quick start

Build with CMake against an installed SDL2 (see [docs/BUILDING.md](docs/BUILDING.md) for the full
Windows/Linux setup, presets and VS Code integration):

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH=/path/to/SDL2
cmake --build build
ctest --test-dir build
cmake --install build --prefix /path/to/install
```

Use it from CMake:

```cmake
find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2_gfx REQUIRED CONFIG)
target_link_libraries(app PRIVATE SDL2_gfx::SDL2_gfx SDL2::SDL2main)
```

```c
#include "SDL.h"
#include "SDL2_gfxPrimitives.h"

/* ... after creating an SDL_Renderer: */
filledCircleRGBA(renderer, 160, 120, 50, 255, 128, 0, 255);
aalineRGBA(renderer, 0, 0, 319, 239, 255, 255, 255, 255);
stringRGBA(renderer, 10, 10, "Hello SDL2_gfx", 255, 255, 255, 255);
SDL_RenderPresent(renderer);
```

Drawing functions return 0 on success and -1 on error.

## Demos and tests

- `demo/` contains interactive programs (`testgfx`, `testrotozoom`, `testframerate`,
  `testimagefilter`) that show and benchmark the library; run them with `--help` for options.
- `test/` contains the automated CTest suites (`ctest --preset win-debug`).

## Documentation

API documentation is in the public headers and source files (Doxygen comments). Build instructions:
[docs/BUILDING.md](docs/BUILDING.md). Release history: [CHANGELOG.md](CHANGELOG.md).

## Contributing

Bug reports and pull requests are welcome on [GitHub](https://github.com/ferzkopp/SDL2_gfx/issues).

## License

zlib license — see [LICENSE](LICENSE).

Andreas Schiffler — aschiffler at ferzkopp dot net — <https://www.ferzkopp.net>
