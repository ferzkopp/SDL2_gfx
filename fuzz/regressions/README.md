# Fuzz regressions

Inputs found by the fuzzers that still crash or time out. They are not replayed by CTest; when the
finding is fixed, move the input into `fuzz/corpus/<target>/` so it is replayed in every build.

| File | Finding | Notes |
|---|---|---|
| `rotozoom-crash-ba8f8715...` | ROTO-002 | 8-bit `zoomSurface` with negative zoom: wild read (Uint32 step table) |
| `primitives-timeout-b993262a...` | PERF-001 | `filledPieRGBA` with radius 25557 runs > 10 s |
