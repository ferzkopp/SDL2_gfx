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

With pkg-config: `cc app.c $(pkg-config --cflags --libs sdl2 SDL2_gfx)`.

## Usage notes

- Colors of the `...Color` functions are `0xRRGGBBAA` (since 1.1.0; 1.0.4 used the bytes in memory order, see
  [CHANGELOG.md](CHANGELOG.md) and the `SDL2GFX_LEGACY_COLOR_BYTE_ORDER` build option).
- All drawing functions are thread-safe with respect to SDL2_gfx itself (no global buffers); the usual SDL rules
  for using a renderer from one thread apply. The text functions cache one glyph texture per character for the
  renderer last used: call `gfxPrimitivesSetFont(NULL, 0, 0)` before destroying that renderer.
- Primitives batch their SDL draw calls (one call per primitive instead of one per pixel or span), which makes
  them much faster with hardware renderers; see [docs/PERFORMANCE.md](docs/PERFORMANCE.md). The hint
  `SDL2_GFX_AA_GEOMETRY` (`0`/`1`) controls how anti-aliased pixels are drawn.
- Temporary memory is allocated with `SDL_malloc` and honors custom SDL memory functions.

## Demos and tests

- `demo/` contains interactive programs (`testgfx`, `testrotozoom`, `testframerate`,
  `testimagefilter`) that show and benchmark the library; run them with `--help` for options.
- `test/` contains the automated CTest suites (`ctest --preset win-debug`).

## Documentation

API documentation is in the public headers and source files (Doxygen comments); generate the HTML reference with
`cmake --build --preset win-release --target docs`. Build instructions: [docs/BUILDING.md](docs/BUILDING.md).
Release history: [CHANGELOG.md](CHANGELOG.md). Code review findings and fixes: [docs/CODE_REVIEW.md](docs/CODE_REVIEW.md).
Performance measurements: [docs/PERFORMANCE.md](docs/PERFORMANCE.md).

## Contributing

Bug reports and pull requests are welcome on [GitHub](https://github.com/ferzkopp/SDL2_gfx/issues). Please run the
tests (`ctest`) and the formatter (`scripts/format.ps1` or `scripts/format.sh`) before submitting; behavior changes
need a test and, for drawing changes, regenerated golden images (see [docs/BUILDING.md](docs/BUILDING.md#tests)).

## Credits

SDL2_gfx is written and maintained by Andreas Schiffler. It is the SDL2 version of SDL_gfx; the contributors to
SDL_gfx over the years are listed in the [SDL_gfx README](https://github.com/ferzkopp/SDL_gfx#contributors). The
anti-aliased line code is based on the Wu algorithm as described by Michael Abrash. Fixes from the SDL3 port by
Sulaiman Abdul-Khabir and contributors (sabdul-khabir/SDL3_gfx) were reviewed for this version.

## License

zlib license — see [LICENSE](LICENSE).

Andreas Schiffler — aschiffler at ferzkopp dot net — <https://www.ferzkopp.net>
