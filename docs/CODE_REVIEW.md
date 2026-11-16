# SDL2_gfx code review

Living document of the code review started with the 2026 modernization. Each finding has an ID that
is referenced by the commit that fixes it and, where applicable, by a test case (disabled test cases
name the open finding they document).

## Provenance

- `main` started from the SourceForge trunk r33 (2022 import). It differs from the official
  `SDL2_gfx-1.0.4.tar.gz` only in an MSVC `lrint()` workaround and one cast in the framerate test
  program; the tarball is preserved as branch `archive/1.0.4` / tag `v1.0.4` (byte-identical).
- The SDL3 port by Sulaiman Abdul-Khabir and contributors (`sabdul-khabir/SDL3_gfx`) was reviewed for
  fixes that also apply here (PRIM-002, PRIM-003, IMGF-003).

## Method

| Tool / technique | Baseline (unchanged code) |
|---|---|
| MSVC 19.51 `/W4` | 214 warnings (C4100 unused parameters, C4244 conversions, C4701 possibly uninitialized, C4456 shadowing); now 0 in the library, tests, benchmark and fuzzers |
| MSVC `/analyze` (`scripts/analyze.ps1`) | 0 C6xxx defects (now: 0) |
| clang-tidy 23 (`.clang-tidy`) | 23 (+287 `bugprone-signed-bitwise`, disabled as noise; now: 0) |
| cppcheck 2.22 | 6 (now: 0) |
| Golden-image and unit tests (`test/`) | API-001, FONT-001, FRM-001, IMGF-002, PRIM-002, PRIM-004, PRIM-005, PRIM-012, PRIM-013, PRIM-015, PRIM-018, PRIM-019, ROTO-001, ROTO-005, TOOL-001 |
| Hardware renderer tests (`PrimitivesGPU`), A/B benchmarks | PERF-002 |
| libFuzzer + ASan (`fuzz/`), 5 min per target | ROTO-002 (crash), PERF-001 (timeouts); image filters and fonts clean |
| libFuzzer + ASan after the fixes, 30 min per target | clean: primitives 3.0M, rotozoom 23M, imagefilter 51M, font 8M executions; no crashes, timeouts or OOMs |
| Linux (Mint 22.3): GCC 13 `-Wall -Wextra -Werror`, clang 18 ASan + UBSan (`linux-fuzz`), libFuzzer with UBSan 5 min per target, NVIDIA OpenGL/GLES2 `PrimitivesGPU` | SA-005 (GCC warnings); UBSan: PRIM-018, PRIM-019, PRIM-020, ROTO-006 to ROTO-009; afterwards clean: primitives 112k, rotozoom 1.5M, imagefilter 3.4M, font 0.7M executions; golden images identical to Windows |
| Manual review | PRIM-006, PRIM-007, PRIM-014, PERF-002, IMGF-001/003/004/006 |

## Findings

Severity: **critical** (wrong results in common use), **high** (crash, memory safety, or clearly
wrong output), **medium**, **low**. Status: open / fixed (commit) / wontfix (reason).

| ID | Sev. | Area | Summary | Status |
|---|---|---|---|---|
| IMGF-002 | critical | imageFilter | On MMX-capable CPUs without `USE_MMX` (every MSVC x64 build) the `...MMX` helpers return -1 without doing anything, the result is ignored, and only the last `length % 8` bytes are computed; every filter returns 0 with wrong output for `length > 7`. | fixed ("Replace the MMX image filters with portable C") |
| API-001 | high | primitives | `...Color` functions decode the color from its bytes in memory (`(Uint8 *)&color`), i.e. `0xAABBGGRR` on little-endian machines, not the documented `0xRRGGBBAA` (SDL_gfx 1.2 decodes with shifts). Golden images show "magenta" `0xFF00FFFF` drawn yellow. | fixed ("Decode ...Color arguments as 0xRRGGBBAA") — legacy order via `SDL2_GFX_LEGACY_COLOR_BYTE_ORDER` |
| FONT-001 | high | primitives/text | The glyph texture cache `gfxPrimitivesFont[256]` is global and not tied to a renderer: after `SDL_DestroyRenderer` the cached textures dangle (use-after-free, double free in the next `gfxPrimitivesSetFont`); with a second renderer text drawing fails. | fixed ("Track the renderer that owns the glyph cache") — the cache is reset when the renderer changes; `gfxPrimitivesSetFont(NULL, 0, 0)` before `SDL_DestroyRenderer` remains required |
| IMGF-001 | high | imageFilter | Convolution/Sobel functions exist only as 32-bit x86 MMX assembly; elsewhere they return 0 without computing. In SDL2_gfx they are defined but not declared in `SDL2_imageFilter.h`. | fixed ("Replace the MMX image filters with portable C") — removed (Q18) |
| PRIM-004 | high | primitives | `roundedBoxRGBA` with a radius larger than half the box floods (almost) the whole render target (`roundedRectangleRGBA` clamps correctly). | fixed ("Fix roundedBox, arc 0..360, texturedPolygon present and NULL FPS manager") |
| ROTO-001 | high | rotozoom | `_rotozoomSurfaceSizeTrig` multiplies sin by `zoomx` and cos by `zoomy` (axes mixed): `rotozoomSurfaceXY`/`rotozoomSurfaceSizeXY` are wrong for `zoomx != zoomy` (GitHub SDL_gfx#2). | fixed ("Fix rotozoom with different x/y zoom and 8-bit flips") |
| ROTO-002 | high | rotozoom | `_zoomSurfaceY` (8-bit) stores signed steps in `Uint32` arrays; a negative zoom stores -1 as `0xFFFFFFFF` and the source pointer jumps +4 GB on 64-bit: wild read/crash. | fixed (same commit) |
| SA-001 | high | primitives | Static analyzers flag the pie vertex buffer (`vx = vy = malloc(2 * sizeof(Uint16) * n)`, Sint16 vs Uint16 sizeof, possible out-of-bounds) — verify/clarify. | fixed ("Resolve static analysis findings") — no actual overflow (both loops take the same steps); separate `vy = vx + n`, `sizeof(Sint16)`, explicit bound |
| TOOL-001 | high | imageFilter | MSVC 19.51 `/O2` vectorizer drops `abs()` in `abs((int)a - (int)b)` narrowed to a byte → wrong `SDL_imageFilterAbsDiff` in Release (VS 2022 and `/Od` are fine). | fixed (workaround commit "Work around MSVC 19.51 optimizer bug") |
| PORT-001 | high | primitives | Local MSVC `lrint()` replacement: C2169 in optimized builds (GitHub #1) and rounding through `float`. | fixed ("Fix MSVC Release build") |
| FRM-001 | medium | framerate | `SDL_setFramerate(NULL, …)` dereferences NULL. | fixed ("Fix roundedBox, arc 0..360, texturedPolygon present and NULL FPS manager") — `SDL_initFramerate(NULL)` as well |
| IMGF-003 | medium | imageFilter | `ShiftRightUint`/`ShiftLeftUint`: `(i + 4) < length` skips the last full word, tail bytes are ignored, `unsigned int` read through unaligned byte pointers (UB). | fixed ("Replace the MMX image filters with portable C") — whole buffer as native-endian words, zero-padded tail |
| PERF-001 | medium | primitives | Polygon fill scans all lines of the polygon, not clipped to the render target; pie vertex count grows with the radius: `filledPieRGBA(rad = 25557)` takes > 10 s. | fixed ("Rewrite polygon fill: thread-safe buffer, 64-bit intersections, visible rows") — only rows (and, for textures, columns) inside the viewport/clip rect are scanned: 0.08 s; the pie vertex count is unchanged (output identical) |
| PERF-002 | medium | primitives | Blend mode/color set per scanline, one `SDL_RenderDrawLine` per span, per-pixel SDL calls in AA code: batch draw calls. | fixed ("Batch draw calls of the primitives") — points/spans/AA pixels are batched per primitive (`SDL_RenderDrawPoints`/`FillRects`/`Geometry`); Direct3D 11: 3-110x faster, software: equal or faster (`docs/PERFORMANCE.md`); verified on all Windows render drivers by `PrimitivesGPU` |
| FRM-002 | medium | framerate | `SDL_framerateDelay` compared tick values unsigned: when the target was in the past but the 32-bit tick counter had wrapped (after 49.7 days), it delayed for up to 49 days; the target time `(float)framecount * rateticks` loses precision after hours of steady frames (8 ms after a day). | fixed ("Make SDL_framerateDelay robust for long runs") — signed difference, double product, rebase every 2^20 frames |
| PRIM-012 | medium | primitives | `roundedBoxRGBA` leaves the middle rows unfilled when the corner circles touch horizontally (e.g. width 21, radius 10). | fixed ("Fix roundedBox, arc 0..360, texturedPolygon present and NULL FPS manager") |
| PRIM-001 | medium | primitives | `texturedPolygonMT` calls `SDL_RenderPresent` (GitHub SDL_gfx#3). | fixed ("Fix roundedBox, arc 0..360, texturedPolygon present and NULL FPS manager") |
| PRIM-002 | medium | primitives | Global polygon intersection buffer is never freed and not thread-safe (SDL3 port PR #23). | fixed ("Rewrite polygon fill: thread-safe buffer, 64-bit intersections, visible rows") — stack buffer (≤ 64 vertices) or temporary allocation per call |
| PRIM-003 | medium | primitives | Circles/ellipses with radii between 0 and 1 loop forever in the float-based SDL3 port (PR #20) — verify for the `Sint16` API. | not applicable (integer radii; 0 is handled, fuzzing with arbitrary radii found no hangs) — relevant for the SDL3 port |
| PRIM-006 | medium | primitives | Polygon fill `realloc` failure path tests the wrong condition: continues with the old, smaller buffer → heap overflow; old block leaked. | fixed ("Rewrite polygon fill: thread-safe buffer, 64-bit intersections, visible rows") |
| PRIM-007 | medium | primitives | Fixed-point edge intersection `65536 * (y - y1) / (y2 - y1) * (x2 - x1)` overflows `int` for polygons spanning more than ~32k pixels; the `qsort` comparator `a - b` overflows as well, and `_HLineTextured` stores the span width in a `Sint16`. | fixed ("Rewrite polygon fill: thread-safe buffer, 64-bit intersections, visible rows") |
| PRIM-013 | medium | primitives | `texturedPolygon` returns 1 on success (`_HLineTextured` returns `SDL_RenderCopy(…) == 0`) and 0 if drawing failed. | fixed ("Rewrite polygon fill: thread-safe buffer, 64-bit intersections, visible rows") — returns 0 / -1 as documented |
| ROTO-004 | medium | rotozoom | NaN/infinite angles or zoom factors and sizes beyond the `int` range were converted to `int` (undefined behavior): `zoomSurface(src, 1e12, 1)` silently returned a 1x16 surface. | fixed ("Reject NaN, infinite and huge rotozoom parameters") — transformations return NULL, size functions 0x0 |
| SA-002 | medium | primitives | Negative shift counts (clang-analyzer) in `arcRGBA` octant masks. | fixed ("Resolve static analysis findings") — false positive (angles are normalized to 0..359); normalization and octant step made explicit |
| ROTO-003 | medium | rotozoom | `shrinkSurface` divides by `factorx`/`factory` without validation: factor 0 crashes. | fixed (same commit) |
| SA-003 | medium | rotozoom | `dst` used before its NULL check; `malloc` element type mismatch; integer division in a floating-point context. | fixed (ROTO commit: unchecked conversion surface, leak on error, element types; "Resolve static analysis findings": redundant NULL check that made cppcheck assume NULL; the integer halves in `_rotozoomSurfaceSizeTrig` are intended and kept) |
| BLD-001 | low | headers | Export macros only handle `_MSC_VER`; MinGW DLLs export implicitly, no `visibility("default")` for GCC/clang; on Linux ~30 internal functions with generic names (`pixel`, `hline`, `line`, `polygon`, …) are exported and can be interposed by applications. | fixed ("Export only the public API; keep the 1.0 soname") — MinGW/Cygwin use `dllexport`/`dllimport`; GCC/clang build with hidden visibility and export only the header functions (same 102 symbols as the Windows DLL) |
| IMGF-005 | medium | imageFilter | `ClipToRange` shortcut tests `Tmax == 25` (typo for 255) and copies the input: clipping to [0, 25] does nothing. | fixed ("Replace the MMX image filters with portable C") |
| IMGF-006 | high | imageFilter | The copy shortcuts (`AddByte`/`SubByte` with C=0, `MultByByte` with C=1, `ShiftRight`/`ShiftLeft` with N=0, ...) called `memcpy(Src1, Dest, length)` with swapped arguments: the input was overwritten with the uninitialized output. Same as in SDL_gfx. | fixed ("Replace the MMX image filters with portable C") — the filter tests cover these parameters |
| IMGF-004 | low | imageFilter | `NormalizeLinear` truncates the scale factor to an integer (`255 / 100 = 2`); `Cmax == Cmin` returns 0 without writing `Dest`. | fixed ("Replace the MMX image filters with portable C") — exact 64-bit formula, `Cmax == Cmin` returns -1 |
| PRIM-014 | low | primitives | `texturedPolygon` maps x with `x - texture_dx` but y with `y + texture_dy`; the documentation described neither. | documented (behavior kept for compatibility) |
| BLD-002 | low | build | The CMake soname was derived from the project version: 1.1.0 would have built `libSDL2_gfx-1.1.so.0` (not a drop-in replacement for `libSDL2_gfx-1.0.so.0`) with file version `0.0.0` (lower than 1.0.4's `0.0.2`). | fixed ("Export only the public API; keep the 1.0 soname") — soname fixed to the 1.0 ABI series, file version `0.<minor>.<patch>` |
| PRIM-015 | low | primitives | On SDL2's software renderer, a blended zero-length line (`SDL_BlendLines`) draws nothing, so one-pixel spans of blended polygons (tips) and `hlineRGBA`/`vlineRGBA`/`lineRGBA` with equal endpoints were invisible (opaque and hardware renderers draw them). | fixed ("Batch draw calls of the primitives") — single points are drawn with `SDL_RenderDrawPoint`; goldens `filled_polygon`, `trigon`, `thick_line`, `blend_overlap` gained 1-4 tip pixels |
| PRIM-010 | low | primitives | A zero-length thick line of width w draws a box from `x - w/2` to `x + w` ((1.5w)² and off-centre; found in SDL_gfx, same code here). | fixed ("Center the thick point of thickLineRGBA") |
| PRIM-016 | low | primitives | Semi-transparent primitives blended some pixels twice: the horizontal end points of circles/ellipses, the corner/edge joints of rounded rectangles, pixels where polygon spans meet at a vertex, and the joints of bezier segments (most bezier pixels). | fixed ("Blend every pixel of a primitive once") — test `api_blend_once` covers 21 primitives |
| FONT-002 | low | primitives/text | `gfxPrimitivesSetFont` accepted any glyph size; `ci * charSize` overflows 32 bits for glyphs above 16 MB (pointer wraps around). | fixed ("Reject oversized custom fonts") — sizes above 4096 select the built-in font |
| ROTO-005 | low | rotozoom | `rotateSurface90Degrees` gave 8-bit results the default (white) palette instead of the palette of the source. Found while porting to SDL3. | fixed ("Keep the palette in rotateSurface90Degrees") |
| PRIM-018 | medium | primitives | `aalineRGBA`: the 16.16 error step `((dy << 16) / dx) << 16` used signed shifts; for lines spanning 32768 pixels or more they overflowed (undefined behavior) and the line was drawn with a wrong slope. Found by UBSan on Linux. | fixed ("Fix undefined behavior found by the Linux sanitizers") — unsigned arithmetic; test `api_aaline_long` |
| PRIM-019 | medium | primitives | `ellipseRGBA`/`filledEllipseRGBA` (midpoint algorithm) and `aaellipseRGBA` used 32-bit error terms that overflow for radii above about 1000 (aaellipse: 1200): large ellipses were drawn with a wrong shape or partly not at all. Found by UBSan on Linux. | fixed ("Fix undefined behavior found by the Linux sanitizers") — 64-bit error terms; test `api_ellipse_large` |
| PRIM-020 | low | primitives | `thickLineRGBA` corners and bezier points were converted from `double` to `Sint16` without a range check (undefined beyond ±32767; in practice the coordinates wrapped around). | fixed ("Fix undefined behavior found by the Linux sanitizers") — clamped to the `Sint16` range |
| ROTO-006 | low | rotozoom | 16.16 fixed-point setup shifted negative values left (`(src->w - dst->w) << 15`; undefined behavior). | fixed ("Fix undefined behavior found by the Linux sanitizers") — multiplications |
| ROTO-007 | low | rotozoom | Smooth zoom to a destination one pixel wide or high divided by zero (an infinite step converted to `int`). | fixed ("Fix undefined behavior found by the Linux sanitizers") |
| ROTO-008 | medium | rotozoom | The 16.16 source positions of the rotozoomer overflowed 32 bits for small zoom factors (steps above 32768 pixels) or large surfaces; the unsmoothed paths truncated the position to `short`, which sampled wrong pixels from sources wider than 32767. | fixed ("Fix undefined behavior found by the Linux sanitizers") — 64-bit positions |
| ROTO-009 | low | rotozoom | `shrinkSurface` with a factor larger than the source size: the destination is empty with `pixels == NULL` and the loop did pointer arithmetic on NULL. | fixed ("Fix undefined behavior found by the Linux sanitizers") — empty destinations are skipped |
| PRIM-005 | low | primitives | `arcRGBA(…, 0, 360)` draws nothing (angles reduced modulo 360 → empty range). | fixed ("Fix roundedBox, arc 0..360, texturedPolygon present and NULL FPS manager") |
| SA-004 | low | craft | Dead stores, `switch` without `default`. | fixed ("Resolve static analysis findings") |
| SA-005 | low | craft | GCC 13 warnings not reported by MSVC: helpers unused since the draw call batching (`pixel`, `hline`, `vline`, `line`, `pixelRGBAWeight`), missing `(void)` prototypes, a non-literal `SDL_Log` format in the `testgfx` demo, a possibly uninitialized `dest` in `testrotozoom`. | fixed ("Remove unused primitive helpers and fix GCC warnings", "Initialize the destination rectangle in testrotozoom") |

## Decisions

- **Q18 (IMGF-001):** the undeclared convolution/Sobel functions are removed from SDL2_gfx (they never
  worked on x64, are not exported on Windows, and are not part of the public header). SDL_gfx 1.2,
  where they are public, gets portable C implementations.
- **Q19 (API-001):** decode `0xRRGGBBAA` as documented (behavior change, CHANGELOG entry, version 1.1.0);
  the CMake option `SDL2GFX_LEGACY_COLOR_BYTE_ORDER` (macro `SDL2_GFX_LEGACY_COLOR_BYTE_ORDER`) keeps the old byte order.
- **FONT-001:** keep the per-renderer glyph texture cache and track its renderer (instead of drawing glyphs as points).
- **PRIM-002:** the `...MT` polygon functions stay internal in SDL2_gfx (never declared in the header nor
  exported on Windows); the regular functions are thread-safe now.

## Appendix: MSVC 19.51 auto-vectorizer repro (TOOL-001)

```c
#include <stdio.h>
#include <stdlib.h>
__declspec(noinline) void absdiff(const unsigned char *a, const unsigned char *b, unsigned char *d, unsigned int n)
{
    unsigned int i;
    for (i = 0; i < n; i++) {
        int result = abs((int)a[i] - (int)b[i]);
        d[i] = (unsigned char)result;
    }
}
int main(void)
{
    unsigned char a[64], b[64], d[64];
    int i, bad = 0;
    for (i = 0; i < 64; i++) { a[i] = (unsigned char)(i * 37 + 3); b[i] = (unsigned char)(i * 11 + 200); }
    absdiff(a, b, d, 64);
    for (i = 0; i < 64; i++) bad += d[i] != abs((int)a[i] - (int)b[i]);
    printf("%s (%d mismatches)\n", bad ? "MISCOMPILED" : "OK", bad);
    return bad != 0;
}
```

`cl /O2 repro.c` (19.51.36260, x64): `MISCOMPILED (19 mismatches)`; `/Od` or cl 19.44: `OK`.
