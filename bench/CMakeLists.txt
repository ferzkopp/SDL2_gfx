# Benchmark program (see docs/PERFORMANCE.md). Run from a Release build, e.g.
#   build\win-release\bin\gfxbench.exe --csv bench.csv
#   build\win-release\bin\gfxbench.exe --renderer direct3d11
set(SDL2GFX_BENCH_LIB SDL2_gfx::SDL2_gfx)
if(NOT TARGET SDL2_gfx::SDL2_gfx)
    set(SDL2GFX_BENCH_LIB SDL2_gfx::SDL2_gfx-static)
endif()

add_executable(gfxbench gfxbench.c)
target_link_libraries(gfxbench PRIVATE ${SDL2GFX_BENCH_LIB} sdl2gfx_build_flags)
if(TARGET SDL2::SDL2main)
    target_link_libraries(gfxbench PRIVATE SDL2::SDL2main)
endif()
if(UNIX)
    target_link_libraries(gfxbench PRIVATE m)
endif()
set_target_properties(gfxbench PROPERTIES C_STANDARD 99 FOLDER bench RUNTIME_OUTPUT_DIRECTORY "${SDL2GFX_RUNTIME_DIR}")
add_dependencies(gfxbench sdl2gfx_runtime)
