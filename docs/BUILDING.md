# Building SDL2_gfx

SDL2_gfx is built with CMake (3.21 or newer) against an installed SDL2 (2.0.18 or newer).
The repository ships helper scripts that build a pinned SDL2 release locally, plus CMake presets
for Windows (MSVC + Ninja) and Linux.

- [Directory layout](#directory-layout)
- [Windows](#windows)
- [Linux](#linux)
- [VS Code](#vs-code)
- [Tests](#tests)
- [Fuzzing](#fuzzing)
- [Benchmarks](#benchmarks)
- [Code style and static analysis](#code-style-and-static-analysis)
- [Build options](#build-options)
- [Using an installed SDL2_gfx](#using-an-installed-sdl2_gfx)

## Directory layout

The scripts and presets assume this layout (the folder that contains the repository is called
`<root>`; any name works):

```
<root>\
  SDL2_gfx\            this repository
  external\SDL2\       SDL2 source (pinned tag, created by scripts/setup-sdl-*)
  build\SDL2\          SDL2 build tree
  install\sdl2\        SDL2 install prefix; the presets use it as CMAKE_PREFIX_PATH and install prefix
```

A different SDL2 location can be used by passing `-DCMAKE_PREFIX_PATH=<prefix>` or by creating a
`CMakeUserPresets.json` (git-ignored) that inherits from the shipped presets.

## Windows

Requirements: Windows 10/11 x64, [Visual Studio 2022 or later](https://visualstudio.microsoft.com/)
with the *Desktop development with C++* workload, Git, CMake ≥ 3.21, Python 3.

1. Install the remaining tools (Ninja, LLVM clang-format/clang-tidy, Doxygen, cppcheck; optional
   Graphviz and GitHub CLI) system-wide via winget. Open a new terminal afterwards.

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\setup-tools-windows.ps1
   ```

2. Build and install SDL2 (default: `release-2.32.10`) into `<root>\install\sdl2`:

   ```powershell
   powershell -ExecutionPolicy Bypass -File .\scripts\setup-sdl-windows.ps1
   ```

3. Configure, build and test. Command-line builds need the MSVC environment, which
   `scripts\devshell.ps1` sets up in the current PowerShell session:

   ```powershell
   . .\scripts\devshell.ps1
   cmake --preset win-debug
   cmake --build --preset win-debug
   ctest --preset win-debug
   cmake --install build\win-debug        # installs into <root>\install\sdl2
   ```

   Executables, `SDL2_gfx.dll`, `SDL2.dll` and the sample images end up in `build\<preset>\bin`.

Available presets: `win-debug`, `win-release` (RelWithDebInfo), `win-analyze` (MSVC `/analyze`),
`win-fuzz` (libFuzzer + AddressSanitizer).

## Linux

Requirements: a recent Debian/Ubuntu or Fedora. The tool script installs compilers, CMake, Ninja,
analysis tools and the SDL build dependencies (X11, Wayland, audio, ...).

```bash
./scripts/setup-tools-linux.sh
./scripts/setup-sdl-linux.sh            # builds SDL2 into <root>/install/sdl2
cmake --preset linux-debug
cmake --build --preset linux-debug
ctest --preset linux-debug
```

A distribution SDL2 package (`libsdl2-dev`, `SDL2-devel`) works as well; the presets fall back to
the system SDL2 when `<root>/install/sdl2` does not exist.

Available presets: `linux-debug`, `linux-release`, `linux-fuzz` (clang libFuzzer + ASan/UBSan).

Verified on Linux Mint 22.3 (Ubuntu 24.04 base) with GCC 13 and clang 18; the golden images are identical on
Windows and Linux.

- `PrimitivesGPU` needs a display (tested with NVIDIA: OpenGL and OpenGL ES 2). From an SSH session, use the desktop
  session of the same user: `DISPLAY=:0 XAUTHORITY=~/.Xauthority ctest --preset linux-debug`. Without a display the
  suite is skipped.
- `linux-fuzz` instruments everything with AddressSanitizer and UndefinedBehaviorSanitizer; undefined behavior aborts
  the test. The test preset sets `LSAN_OPTIONS=suppressions=<repo>/fuzz/lsan.supp` for memory that SDL and system
  libraries (D-Bus, graphics drivers) keep until exit; set it also when running the fuzzers directly:

  ```bash
  export LSAN_OPTIONS=suppressions=$PWD/fuzz/lsan.supp
  mkdir -p build/linux-fuzz/work
  build/linux-fuzz/bin/fuzz_primitives build/linux-fuzz/work fuzz/corpus/primitives -max_total_time=600
  ```

## VS Code

Open the repository folder (or the multi-root `.code-workspace` of the modernization workspace).
Recommended extensions are listed in `.vscode/extensions.json` (CMake Tools, C/C++).

- CMake Tools reads `CMakePresets.json`; pick a configure preset in the status bar. On Windows,
  CMake Tools sets up the MSVC environment automatically (no devshell needed).
- *Build*, *Test* (CTest) and *Debug* are available from the status bar / CMake side bar.
- `.vscode/launch.json` debugs the selected launch target with the working directory set to the
  executable folder, where the sample images are copied.

## Tests

`ctest --preset <preset>` runs the automated tests (the presets skip the `timing` label):

| CTest name | Labels | Content |
|---|---|---|
| `Primitives` | golden, unit | Golden-image test per primitive family (edge cases: reversed/degenerate coordinates, clipping, alpha blending, text), `...Color` vs `...RGBA` equivalence, parameter validation |
| `Rotozoom` | golden, unit | Size calculations, exact zoom/flip/90° rotation/shrink mappings, 8/24/32-bit handling, golden image |
| `ImageFilter` | unit | Every byte filter against its documented formula (lengths 0..67, unaligned buffers, canary bytes) |
| `Framerate` | unit | Parameter validation and frame counting |
| `PrimitivesGPU` | gpu | Every hardware render driver (hidden window, target texture): anti-aliased pixels as batched geometry are bit-identical to individual points, and all primitives match the software renderer within ±2 per channel. Skipped without a hardware renderer |
| `FramerateTiming` | timing | Delay accuracy (machine dependent; run with `ctest --test-dir build/<preset> -L timing`) |
| `package.find_package` | package | Installs into a scratch prefix and builds/runs a `find_package(SDL2_gfx)` consumer |

The suites use SDL2's `SDL_test` harness in one executable, `gfxtests` (`gfxtests --help`). Rendering
is headless: a software renderer draws into an `SDL_Surface` (64x64 canvas) that is compared with
`test/golden/sdl2/*.bmp` without tolerance. On a mismatch the actual image is written to
`build/<preset>/test/failed/`. Only `PrimitivesGPU` uses the real video driver (`gfxtests --real-video`).

The hint `SDL2_GFX_AA_GEOMETRY` (`1`/`0`) forces or disables drawing anti-aliased pixels as
`SDL_RenderGeometry` quads; by default hardware renderers use quads and the software renderer points.

Golden images capture the behavior of the code when they were generated. After an intentional change,
regenerate them and review the image diff before committing (reference the finding in
`docs/CODE_REVIEW.md`):

```powershell
cmake --build --preset win-debug --target gfxtests_generate_golden
```

Test cases that document a known bug are present but disabled (`TEST_DISABLED`) with the finding ID
in their description; they are enabled together with the fix.

## Fuzzing

`fuzz/` contains [libFuzzer](https://llvm.org/docs/LibFuzzer.html) targets for the primitives
(`fuzz_primitives`: a command stream with arbitrary coordinates, radii, angles, vertex arrays, text),
the rotozoomer (`fuzz_rotozoom`), the image filters (`fuzz_imagefilter`, exactly sized buffers) and
custom fonts (`fuzz_font`).

- Every normal build also builds `fuzz_<target>_replay` programs; CTest replays the committed corpus
  `fuzz/corpus/<target>/` (label `fuzz-regression`).
- The `win-fuzz` preset (MSVC, needs the *C++ AddressSanitizer* VS component) and `linux-fuzz`
  (clang, ASan + UBSan) build the libFuzzer executables and instrument everything with
  AddressSanitizer, so `ctest --preset win-fuzz` also runs all test suites under ASan.

```powershell
. .\scripts\devshell.ps1
cmake --preset win-fuzz
cmake --build --preset win-fuzz
ctest --preset win-fuzz
# fuzz for 10 minutes; new inputs go to the scratch corpus, crashes to crash-<hash>
mkdir build\win-fuzz\work
build\win-fuzz\bin\fuzz_primitives.exe build\win-fuzz\work fuzz\corpus\primitives -max_total_time=600
# reproduce a crash with the replay program (any build)
build\win-debug\bin\fuzz_primitives_replay.exe crash-<hash>
# add new coverage to the committed corpus (minimized)
build\win-fuzz\bin\fuzz_primitives.exe -merge=1 fuzz\corpus\primitives build\win-fuzz\work
```

`fuzz/make_seeds.py` regenerates the seed inputs. Inputs that still crash or time out are kept in
`fuzz/regressions/` (not replayed) until the corresponding finding is fixed; then they move to the corpus.

## Benchmarks

`gfxbench` (built with the demos, `SDL2GFX_BENCH`) measures operations per second for every primitive
(opaque and blended), the rotozoomer (256x256 surface) and MB/s for the image filters. Use a Release
build and an otherwise idle machine; results are tracked in [PERFORMANCE.md](PERFORMANCE.md).

```powershell
build\win-release\bin\gfxbench.exe --csv bench-software.csv
build\win-release\bin\gfxbench.exe --renderer direct3d11 --csv bench-d3d11.csv
build\win-release\bin\gfxbench.exe --filter circle --time 1
```

## Code style and static analysis

- Formatting is defined in `.clang-format` (tabs, Linux brace style, existing line breaks kept).
  Run `scripts/format.ps1` (Windows) or `scripts/format.sh` (Linux) to format all sources, or add
  `-Check` / `--check` to verify only. Files in `.clang-format-ignore` are skipped. The bulk
  reformatting commit is listed in `.git-blame-ignore-revs`; enable it locally with
  `git config blame.ignoreRevsFile .git-blame-ignore-revs`.
- `scripts/analyze.ps1` runs MSVC `/analyze` (preset `win-analyze`), clang-tidy (`.clang-tidy`) and
  cppcheck on the library sources and writes reports to `build/analysis/`; `scripts/analyze.sh` runs
  clang-tidy and cppcheck on Linux. Use `-Strict` / `--strict` to fail on any finding.

## Build options

| Option | Default | Description |
|---|---|---|
| `SDL2GFX_SHARED` | `ON` | Build the shared library (`SDL2_gfx::SDL2_gfx`) |
| `SDL2GFX_STATIC` | `OFF` | Build the static library (`SDL2_gfx::SDL2_gfx-static`) |
| `SDL2GFX_DEMOS` | top-level | Build the interactive demo programs in `demo/` |
| `SDL2GFX_TESTS` | top-level | Build the CTest suites in `test/` |
| `SDL2GFX_INSTALL` | top-level | Generate install rules |
| `SDL2GFX_WERROR` | `OFF` | Treat warnings as errors |
| `SDL2GFX_ANALYZE` | `OFF` | Run the MSVC code analyzer on the library sources |
| `SDL2GFX_FUZZ` | `OFF` | Build libFuzzer targets; instrument everything with AddressSanitizer |
| `SDL2GFX_BENCH` | top-level | Build the `gfxbench` benchmark program |
| `SDL2GFX_DOCS` | top-level | Add the `docs` target (Doxygen HTML, needs Doxygen; Graphviz optional) |
| `SDL2GFX_LEGACY_COLOR_BYTE_ORDER` | `OFF` | `...Color` functions use the color bytes in memory order (behavior up to 1.0.4) instead of `0xRRGGBBAA` |

## API documentation

`cmake --build --preset win-release --target docs` generates the HTML reference from the Doxygen comments in
`build/<preset>/docs/html/index.html` (Doxygen is found in `C:\Program Files\doxygen` or on `PATH`). Doxygen
warnings, e.g. an undocumented public function or parameter, fail the target. The HTML is not committed.

## Using an installed SDL2_gfx

Installed files: headers in `include/SDL2/`, the library, `lib/cmake/SDL2_gfx/` (CMake package) and
`lib/pkgconfig/SDL2_gfx.pc`.

CMake:

```cmake
find_package(SDL2 REQUIRED CONFIG)
find_package(SDL2_gfx REQUIRED CONFIG)
target_link_libraries(app PRIVATE SDL2_gfx::SDL2_gfx SDL2::SDL2main)
```

pkg-config:

```bash
cc app.c $(pkg-config --cflags --libs SDL2_gfx) -o app
```

Headers are included like the SDL2 headers: `#include "SDL2_gfxPrimitives.h"`.
