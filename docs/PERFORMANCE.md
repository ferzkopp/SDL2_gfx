# SDL2_gfx performance

Measured with `bench/gfxbench` (see [BUILDING.md](BUILDING.md#benchmarks)): random shapes on a
640x480 target, 0.3 s per item; rotozoom on a 256x256 32-bit surface; image filters on 1 MB buffers.
Raw data: `docs/benchmarks/baseline-software.csv` and `docs/benchmarks/baseline-d3d11.csv`.

## Baseline (2026-11-15)

SDL2_gfx 1.0.4 + modernization branch before primitive optimizations (image filters already
rewritten in C), SDL 2.32.10, MSVC 19.51 RelWithDebInfo x64, AMD Ryzen 9 5950X 16-Core Processor, NVIDIA GeForce RTX 3060.

| Group | Item | Software renderer | Direct3D 11 |
|---|---|---:|---:|
| primitive | pixel | 10,335,997 | 1,258,267 |
| primitive | pixel (blend) | 9,513,628 | 1,299,636 |
| primitive | hline | 7,007,629 | 1,149,499 |
| primitive | hline (blend) | 1,257,187 | 1,146,367 |
| primitive | vline | 3,306,887 | 1,155,365 |
| primitive | vline (blend) | 1,676,244 | 1,128,014 |
| primitive | rectangle | 1,757,078 | 932,494 |
| primitive | rectangle (blend) | 409,355 | 868,324 |
| primitive | roundedRectangle | 234,671 | 58,978 |
| primitive | roundedRectangle (blend) | 157,140 | 49,379 |
| primitive | box | 24,884 | 388,189 |
| primitive | box (blend) | 8,245 | 435,087 |
| primitive | roundedBox | 28,036 | 88,453 |
| primitive | roundedBox (blend) | 8,422 | 88,705 |
| primitive | line | 1,414,575 | 286,873 |
| primitive | line (blend) | 488,905 | 293,927 |
| primitive | aaline | 12,114 | 1,894 |
| primitive | aaline (blend) | 16,301 | 3,902 |
| primitive | thickLine(5) | 32,915 | 8,487 |
| primitive | thickLine(5) (blend) | 27,936 | 8,356 |
| primitive | circle | 32,927 | 7,606 |
| primitive | circle (blend) | 29,932 | 7,742 |
| primitive | aacircle | 12,447 | 3,583 |
| primitive | aacircle (blend) | 12,126 | 3,565 |
| primitive | filledCircle | 46,548 | 13,934 |
| primitive | filledCircle (blend) | 22,336 | 12,934 |
| primitive | arc | 65,895 | 15,283 |
| primitive | arc (blend) | 63,503 | 14,932 |
| primitive | ellipse | 31,658 | 6,848 |
| primitive | ellipse (blend) | 29,880 | 6,876 |
| primitive | aaellipse | 12,208 | 3,222 |
| primitive | aaellipse (blend) | 11,665 | 3,122 |
| primitive | filledEllipse | 53,227 | 14,536 |
| primitive | filledEllipse (blend) | 24,075 | 15,896 |
| primitive | pie | 277,082 | 64,953 |
| primitive | pie (blend) | 224,745 | 69,999 |
| primitive | filledPie | 31,294 | 6,286 |
| primitive | filledPie (blend) | 20,569 | 11,866 |
| primitive | trigon | 607,509 | 21,708 |
| primitive | trigon (blend) | 194,630 | 44,905 |
| primitive | aatrigon | 5,277 | 52 |
| primitive | aatrigon (blend) | 4,094 | 64 |
| primitive | filledTrigon | 22,044 | 492 |
| primitive | filledTrigon (blend) | 6,790 | 421 |
| primitive | polygon(8) | 650,692 | 53,877 |
| primitive | polygon(8) (blend) | 235,706 | 51,773 |
| primitive | aapolygon(8) | 6,161 | 83 |
| primitive | aapolygon(8) (blend) | 6,377 | 94 |
| primitive | filledPolygon(8) | 22,730 | 488 |
| primitive | filledPolygon(8) (blend) | 17,390 | 533 |
| primitive | texturedPolygon(8) | 13,812 | 2,315 |
| primitive | bezier(4,32) | 36,107 | 4,943 |
| primitive | bezier(4,32) (blend) | 28,109 | 10,349 |
| primitive | string(19) | 93,153 | 90,996 |
| primitive | string(19) (blend) | 77,703 | 88,691 |
| rotozoom | rotozoom 30deg x1 | 2,176 | 2,122 |
| rotozoom | rotozoom 30deg x1 smooth | 760 | 802 |
| rotozoom | zoom x2 | 1,448 | 1,389 |
| rotozoom | zoom x2 smooth | 392 | 366 |
| rotozoom | zoom x0.5 smooth | 7,048 | 6,606 |
| imagefilter | Add | 561 | 536 |
| imagefilter | Mean | 1,677 | 1,580 |
| imagefilter | AbsDiff | 19,566 | 15,274 |
| imagefilter | Mult | 726 | 661 |
| imagefilter | AddByte | 611 | 661 |
| imagefilter | ShiftRight | 1,448 | 1,056 |
| imagefilter | BinarizeUsingThreshold | 38,000 | 31,338 |
| imagefilter | NormalizeLinear | 529 | 489 |

Units: primitives and rotozoom in operations per second, image filters in MB/s.

### Observations

- With a GPU renderer, primitives that issue one SDL draw call per pixel or per span are 10-100x
  slower than with the software renderer: `aatrigon` 114 ops/s, `aapolygon` 155 ops/s,
  `filledPolygon` 864 ops/s, `aaline` 1.7k ops/s (PERF-002). Batching points/lines/rects per primitive
  (`SDL_RenderDrawPoints`/`SDL_RenderFillRects`/`SDL_RenderGeometry`) is the main optimization target
  (done, see below).
- `box`/`roundedBox` on the software renderer are fill-rate bound (large random boxes).
- Image filters: MSVC 19.51 vectorizes most loops; saturating add/multiply loops still run at
  0.7-0.9 GB/s versus 20-40 GB/s for compare/select loops (GCC/clang emit saturating SIMD
  instructions for these patterns).

## Changes

Comparisons are A/B runs of the previous and the new commit on the same machine, back to back
(`gfxbench --renderer software --time 2`, mean of two rounds); absolute values vary by 30-50%
between sessions, so only compare numbers measured together.

| Change | Primitive | Before | After |
|---|---|---|---|
| Polygon fill rewrite (PRIM-002/007, PERF-001) | filledPolygon(8) | 33,586 | 37,652 (+12%) |
| | filledPolygon(8) (blend) | 20,213 | 23,763 (+18%) |
| | filledPie | 46,753 | 52,830 (+13%) |
| | filledTrigon, texturedPolygon(8), thickLine(5) | | unchanged (±2%) |
| | `filledPieRGBA` radius 25557 (fuzzer input, ASan build) | > 10 s | 0.08 s |
### Draw call batching (PERF-002)

Primitives collect their points, spans and anti-aliased pixels and draw them with
`SDL_RenderDrawPoints`, `SDL_RenderFillRects` and (anti-aliased pixels on hardware renderers)
`SDL_RenderGeometry` instead of one SDL call per pixel or span. A/B against the previous commit,
`gfxbench --time 0.5`, mean of two rounds (ops/s):

| Primitive | Direct3D 11 before | after | | Software before | after | |
|---|---:|---:|---:|---:|---:|---:|
| aapolygon(8) | 197 | 21,542 | 109x | 8,746² | 9,254² | 1.06x |
| aatrigon | 117 | 11,883 | 102x | 5,640 | 6,015 | 1.07x |
| filledPolygon(8) | 1,381 | 62,949 | 46x | 29,906 | 32,996 | 1.10x |
| filledTrigon | 1,056 | 56,338 | 53x | 23,639 | 24,889 | 1.05x |
| circle | 9,185 | 258,235 | 28x | 36,634 | 381,737 | 10.4x |
| ellipse | 9,589 | 236,350 | 25x | 34,180 | 374,741 | 11.0x |
| arc | 20,227 | 422,958 | 21x | 73,362 | 748,318 | 10.2x |
| aaline | 4,130 | 36,965 | 8.9x | 20,389² | 22,116² | 1.08x |
| aacircle | 4,577 | 35,577 | 7.8x | 18,231² | 19,509² | 1.07x |
| filledCircle | 22,141 | 168,388 | 7.6x | 50,566 | 68,538 | 1.36x |
| filledEllipse | 21,014 | 176,457 | 8.4x | 59,126 | 97,161 | 1.64x |
| thickLine(5) | 13,215 | 84,689 | 6.4x | 36,918³ | 36,947³ | 1.00x |
| roundedRectangle | 56,947 | 215,883 | 3.8x | 164,246 | 442,349 | 2.7x |
| roundedBox | 131,720 | 398,794 | 3.0x | 29,065 | 28,511 | 1.0x |

Software results of unchanged primitives (e.g. `polygon(8)`) varied by ±15% in the full runs, so the
small software differences are within noise.
² Separate interleaved runs with `--time 2`, three rounds each. ³ From an earlier full run of the same change.

On the software renderer, horizontal spans are still drawn as lines (SDL2's software
`SDL_RenderFillRect` costs about three times as much per call) and anti-aliased pixels as points
(software `SDL_RenderGeometry` blits a temporary surface per triangle). Simple primitives (`pixel`,
`hline`, `line`, `box`, ...) issue one SDL call either way and are unchanged.

`string(19)` and `texturedPolygon(8)` are unchanged in isolation, but in a full benchmark run with the
previous code they were 8-14x slower on Direct3D 11 after the per-pixel primitives had run: the old
draw call pattern also slowed down later rendering.
