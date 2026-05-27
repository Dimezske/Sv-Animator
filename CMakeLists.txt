cmake_minimum_required(VERSION 3.20)

project(sv_animator LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

set(BUILD_EXAMPLES OFF CACHE BOOL "" FORCE)
set(BUILD_GAMES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(
    raylib
    URL https://github.com/raysan5/raylib/archive/refs/tags/5.5.tar.gz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_Declare(
    nlohmann_json
    URL https://github.com/nlohmann/json/releases/download/v3.12.0/json.tar.xz
    DOWNLOAD_EXTRACT_TIMESTAMP TRUE
)

FetchContent_MakeAvailable(raylib nlohmann_json)

add_executable(sv_animator
    animator_main.cpp
)

target_include_directories(sv_animator PRIVATE
    ${CMAKE_SOURCE_DIR}
)

target_sources(sv_animator PRIVATE
    ui_controls.cpp
    # player_io.hpp is header-only (included by ui_controls.cpp)
)

target_link_libraries(sv_animator PRIVATE
    raylib
    nlohmann_json::nlohmann_json
)
