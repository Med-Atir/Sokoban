#
# THIS FILE HAS BEEN CREATED AND WRITTEN BY HANDS BY : ATIR MOHAMMED (THE WARNINGS ARE FROM GEMINI POUR GERER LES ERREURS)
#

cmake_minimum_required(VERSION 3.24)
project(Sokoban LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(externals/SDL)

if(UNIX AND NOT APPLE)
    if(NOT SDL_PIPEWIRE AND NOT SDL_PULSEAUDIO AND NOT SDL_ALSA)
        message(WARNING
                "\n[Sokoban] No Linux audio backend found! Sound will be muted.\n"
                "Install headers first:\n"
                "  - Fedora:              sudo dnf install pipewire-devel\n"
                "  - Ubuntu/Debian/Mint:  sudo apt install libpipewire-0.3-dev\n"
        )
    endif()
    if(SDL_WAYLAND AND NOT SDL_WAYLAND_LIBDECOR)
        message(WARNING
                "\n[Sokoban] libdecor-0 not found! Window title bars may be missing on GNOME/Wayland.\n"
                "Install headers first:\n"
                "  - Fedora:              sudo dnf install libdecor-devel\n"
                "  - Ubuntu/Debian/Mint:  sudo apt update && sudo apt install libpipewire-0.3-dev libdecor-0-dev\n"
        )
    endif()
endif()

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(SDLTTF_SAMPLES OFF CACHE BOOL "" FORCE)
set(SDLTTF_VENDORED ON CACHE BOOL "" FORCE)
add_subdirectory(externals/SDL_ttf)

add_executable(Sokoban
        main.c
        core/grid.c
        core/rules.c
        core/stack.c
        core/bfs.c
        core/game.c
        storage/storage.c
        ui/assets.c
        ui/ui_board.c
        ui/ui_hud.c
        ui/ui_menus.c
        ui/ui_audio.c
        core/grid.h
        core/rules.h
        core/stack.h
        core/bfs.h
        core/game.h
        storage/storage.h
        ui/assets.h
        ui/ui_board.h
        ui/ui_hud.h
        ui/ui_menus.h
        ui/ui_audio.h
)

target_include_directories(Sokoban PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}
)

if(MSVC)
    target_compile_options(Sokoban PRIVATE /W4)
else()
    target_compile_options(Sokoban PRIVATE -Wall -Wextra -Wpedantic)
endif()

target_link_libraries(Sokoban PRIVATE
        SDL3::SDL3
        SDL3_ttf::SDL3_ttf
)

if(UNIX)
    target_link_libraries(Sokoban PRIVATE m)
endif()

# Correction : Claude (Claude Code) - copie assets/ et cree data/ a cote de l'executable
add_custom_command(TARGET Sokoban POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
        ${CMAKE_SOURCE_DIR}/assets $<TARGET_FILE_DIR:Sokoban>/assets
        COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:Sokoban>/data
)