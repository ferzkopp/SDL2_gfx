cmake_minimum_required(VERSION 3.21)
project(sdl2gfx_consumer LANGUAGES C)

find_package(SDL2_gfx REQUIRED CONFIG)

add_executable(consumer main.c)
target_link_libraries(consumer PRIVATE SDL2_gfx::SDL2_gfx)
if(TARGET SDL2::SDL2main)
    target_link_libraries(consumer PRIVATE SDL2::SDL2main)
endif()
if(WIN32)
    add_custom_command(TARGET consumer POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E
            "$<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:consumer>>,copy_if_different;$<TARGET_RUNTIME_DLLS:consumer>;$<TARGET_FILE_DIR:consumer>,true>"
        COMMAND_EXPAND_LISTS)
endif()
