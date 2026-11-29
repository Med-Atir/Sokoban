cmake_minimum_required(VERSION 4.3)
project(Sokoban LANGUAGES CXX C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)

set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TESTS OFF CACHE BOOL "" FORCE)
add_subdirectory(Externals/SDL)

find_package(Threads REQUIRED)
add_library(sqlite3 STATIC Externals/SqLite/sqlite3.c)
target_include_directories(sqlite3 PUBLIC Externals/SqLite)
target_link_libraries(sqlite3 PUBLIC Threads::Threads ${CMAKE_DL_LIBS})

add_executable(Sokoban
        main.c
)

target_link_libraries(Sokoban PRIVATE
        SDL3::SDL3
        sqlite3
)