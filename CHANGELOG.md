# Changelog

All notable changes to SDL2_gfx. The `archive/1.0.4` branch and tag `v1.0.4` contain the exact
1.0.4 release tarball from ferzkopp.net.

## 1.1.0 (unreleased)

- **Behavior change:** all `...Color` functions now decode the color as `0xRRGGBBAA` as documented.
  Up to 1.0.4 the bytes were used in memory order (`0xAABBGGRR` on little-endian machines, API-001).
  Build with the CMake option `SDL2GFX_LEGACY_COLOR_BYTE_ORDER=ON` to keep the old behavior.
- Fixed text drawing with more than one renderer: the glyph texture cache now tracks its renderer
  (FONT-001). Call `gfxPrimitivesSetFont(NULL, 0, 0)` before destroying a renderer used for text.
- Fixed `rotozoomSurfaceXY`/`rotozoomSurfaceSizeXY` with different horizontal and vertical zoom factors
  (ROTO-001, GitHub SDL_gfx#2).
- Fixed a crash when zooming 8-bit surfaces with negative (mirroring) factors on 64-bit platforms (ROTO-002).
- Rotozoom functions return NULL (size functions 0x0) for NaN or infinite angles/zoom factors and destinations larger
  than 0x0FFFFFFF pixels instead of converting them to garbage sizes (ROTO-004).
- `shrinkSurface` returns NULL for factors < 1 instead of dividing by zero (ROTO-003).
- `rotateSurface90Degrees` keeps the palette of 8-bit surfaces (ROTO-005).
- Large shapes: ellipses and anti-aliased ellipses with radii above about 1000 have the correct shape (32-bit
  overflow, PRIM-019); anti-aliased lines spanning 32768 pixels or more have the correct slope (PRIM-018); thick
  lines and bezier curves beyond the coordinate range are clamped instead of wrapping around (PRIM-020).
- Rotozoomer: 64-bit source positions, correct for small zoom factors and sources wider than 32767 pixels
  (ROTO-008); no division by zero for a smooth zoom to one pixel (ROTO-007); `shrinkSurface` with a factor larger
  than the source returns its empty surface without touching NULL pixels (ROTO-009); no undefined shifts (ROTO-006).
- `roundedBoxRGBA` clamps large radii instead of flooding the target (PRIM-004) and fills narrow boxes
  completely (PRIM-012).
- `arcRGBA`/`arcColor` with a span of 360 degrees (e.g. 0 to 360) draw a full circle instead of nothing (PRIM-005).
- `texturedPolygon`/`texturedPolygonMT` no longer call `SDL_RenderPresent` (PRIM-001).
- `thickLineRGBA`: a zero-length line of width w is a centered w x w square (was 1.5w and off-centre, PRIM-010).
- `SDL_initFramerate`/`SDL_setFramerate` accept a NULL manager (no-op / -1) instead of crashing (FRM-001).
- `SDL_framerateDelay` no longer hangs after the 32-bit tick counter wraps (49.7 days) and keeps an exact frame
  schedule in long runs (FRM-002).
- Filled and textured polygons (and everything built on them: pies, trigons, thick lines):
  - thread-safe: no global intersection buffer any more, which also leaked (PRIM-002, PRIM-006)
  - correct for coordinates spanning more than 32767 pixels (PRIM-007)
  - only rows/columns inside the viewport and clip rectangle are processed: huge shapes such as
    `filledPieRGBA` with radius 25557 take milliseconds instead of > 10 s (PERF-001)
  - `texturedPolygon` returns 0 on success as documented (it returned 1, PRIM-013); the documentation of
    `texture_dx`/`texture_dy` describes the actual (asymmetric) mapping (PRIM-014)
- Performance: primitives batch their draw calls (points, spans and anti-aliased pixels; PERF-002). With
  hardware renderers anti-aliased polygons are about 100x, filled polygons about 50x, circles/ellipses/arcs
  20-30x and anti-aliased lines/circles about 8x faster; with the software renderer outlines of circles,
  ellipses and arcs are about 10x faster. See `docs/PERFORMANCE.md`.
- Semi-transparent circles, ellipses, rounded rectangles, filled polygons and bezier curves blend every pixel once
  (some pixels, most of a bezier curve, were blended twice and appeared darker, PRIM-016).
- Fixed invisible one-pixel blended spans on SDL2's software renderer (polygon tips, `hlineRGBA`/`vlineRGBA`/
  `lineRGBA` with equal endpoints; PRIM-015).
- Linux/macOS: the shared library exports only the functions declared in the headers (as the Windows DLL
  always did); internal helpers such as `pixel`, `hline` or `filledPolygonRGBAMT` are hidden. MinGW builds
  use `dllexport`/`dllimport` (BLD-001). The soname stays `libSDL2_gfx-1.0.so.0` (BLD-002).
- `gfxPrimitivesSetFont` rejects glyphs larger than 4096 pixels (uses the built-in font, FONT-002).
- Temporary buffers are allocated with `SDL_malloc`/`SDL_free` and honor custom SDL memory functions.
- GitHub is now the primary development repository.
- Build: replaced the Visual Studio solution/projects with CMake (presets for Windows/MSVC and Linux),
  exported CMake package (`find_package(SDL2_gfx)`, targets `SDL2_gfx::SDL2_gfx` /
  `SDL2_gfx::SDL2_gfx-static`) and pkg-config file `SDL2_gfx.pc`; headers install to `include/SDL2`.
- Added scripts to set up the Windows and Linux development environment and build a pinned SDL2. Verified on Linux
  (GCC, clang with AddressSanitizer and UndefinedBehaviorSanitizer, NVIDIA OpenGL).
- Moved the interactive test programs to `demo/` and the sample images to `test/data/`; added CTest.
- Added `LICENSE` (zlib) and this changelog; documentation in `docs/BUILDING.md`.
- Image filters rewritten in portable C (the inline MMX assembly was removed):
  - fixed: on x64/MSVC builds every filter processed only the last `length % 8` bytes (IMGF-002)
  - fixed: `ClipToRange` did nothing for `Tmin = 0, Tmax = 25` (IMGF-005)
  - fixed: copy shortcuts (`AddByte` with C=0, `ShiftRight` with N=0, ...) overwrote Src instead of Dest (IMGF-006)
  - changed: `ShiftRightUint`/`ShiftLeftUint` process all bytes (native-endian 32-bit words, zero-padded
    tail) instead of skipping the last word (IMGF-003)
  - changed: `NormalizeLinear` uses the exact scale factor; `Cmax == Cmin` returns -1 (IMGF-004)
  - deprecated: `SDL_imageFilterMMXdetect` (always 0), `SDL_imageFilterMMXoff`/`On` (no effect)
  - removed: the undeclared, non-functional convolution/Sobel functions (IMGF-001)
  - in-place operation (`Dest == Src`) is supported by all filters
- Worked around an MSVC 19.51 optimizer bug that broke `SDL_imageFilterAbsDiff` in Release builds.

## 1.0.4 - 2018-02-11

- Fix int overflow in ellipseRGBA for large radii (thanks for reporting David)
- Fix aaline wrong direction hline bug (thanks Andre)
- Fix off-by-1 error in rotateSurface90Degrees (thanks Austin)
- After the release, on GitHub (2022): VS2022 solution update and an MSVC fix for the `lrint`
  helper (`C2169: intrinsic function, cannot be defined` in Release builds)

## 1.0.3 - 2017-02-20

- Updates to VS solution; README for VS2015
- Fix to rotozoomSurfaceSizeTrig (thanks hydren)
- Fix for special case of roundedBoxRGBA (thanks LukeMS)

## 2015-12-10

- Added XCode.zip (thanks Matthias for contributing)

## 2014-07-13

- Added TestFramerate

## 2014-07-11

- Rewrote thick line algorithm using polygon drawing (much less code and faster than the original
  Murphy-Bresenham algorithm)
- Updated TestThickLine accuracy test in TestGfx; updated file headers

## 2014-07-04

- Rewrote the ellipse algorithm used by non-AA line/filled circle/ellipse functions: integer
  midpoint algorithm with 4x overscan for visual accuracy
- Fixed bugs in TestGfx; added screenshot image

## 2014-06-15

- Fixed roundedBox by rewriting the algorithm based on filledCircle
- Fixed textured polygon algorithm
- Updated testgfx extensively (visual accuracy tests, textured polygon tests); updated README

## 2014-06-09

- Removed VS2010 solution files; updated VS2012 solution files for SDL2 updates

## 2014-06-02

- Added pkg-config support (thanks Sylvain)
- Updated tests to use the SDLTest library; fixed command line parsing in testgfx

## 2014-05-12

- Fixed boxRGBA size off-by-1 error (thanks Stefan for reporting)

## 2014-02-02

- Fixed and optimized rotateSurface90Degrees
- Updated testrotozoom to allow specification of test range

## 2013-11-03

- Updated testgfx for benchmarking primitive rendering performance
- Updated test programs based on VS warnings; fixed VS2012 solution for Release build

## 2013-10-28

- Bugfix to _aaline special cases
- Added image filter functions; documentation; README and changelog updates
- Updated solutions for VS2010 and VS2012

## 2012-09-04

- Initial release of the development version (partially finished)
