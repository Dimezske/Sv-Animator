add_executable(sv_animator
    animator_main.cpp
)

target_include_directories(sv_animator PRIVATE
    ${CMAKE_SOURCE_DIR}/shared
    ${CMAKE_SOURCE_DIR}/tools/animator
    ${CMAKE_SOURCE_DIR}/third_party/nlohmann
)

target_sources(sv_animator PRIVATE
    ui_controls.cpp
    # player_io.hpp is header-only (included by ui_controls.cpp)
)

target_link_libraries(sv_animator PRIVATE
    raylib
    nlohmann_json
)