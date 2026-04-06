cmake_minimum_required(VERSION 3.25)
project(tekken8-combo-addon VERSION 1.0.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ReShade requires the .addon64 extension to discover and load the addon
set(CMAKE_SHARED_LIBRARY_PREFIX "")
set(CMAKE_SHARED_LIBRARY_SUFFIX ".addon64")

add_library(tekken8-combo-addon SHARED
    src/addon.cpp
    src/overlay.cpp
    src/combo_data.cpp
    src/notation_parser.cpp
    src/texture_manager.cpp
    src/character_select.cpp
    src/config.cpp

    # ImGui compiled into the addon (we call ImGui::SetCurrentContext with ReShade's ctx)
    vendor/imgui/imgui.cpp
    vendor/imgui/imgui_draw.cpp
    vendor/imgui/imgui_tables.cpp
    vendor/imgui/imgui_widgets.cpp
)

target_include_directories(tekken8-combo-addon PRIVATE
    src/
    vendor/reshade/
    vendor/imgui/
    vendor/nlohmann/
    vendor/stb/
)

target_compile_definitions(tekken8-combo-addon PRIVATE
    UNICODE
    _UNICODE
    WIN32_LEAN_AND_MEAN
    NOMINMAX
    # Tell ImGui not to define its own allocators so we can set the context from ReShade
    IMGUI_DISABLE_DEFAULT_ALLOCATORS
)

target_compile_options(tekken8-combo-addon PRIVATE
    $<$<CXX_COMPILER_ID:MSVC>:/W3 /MP /utf-8>
)

target_link_libraries(tekken8-combo-addon PRIVATE
    winhttp.lib
    shlwapi.lib
)

# Copy assets folder next to the .addon64 for development convenience
add_custom_command(TARGET tekken8-combo-addon POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_directory
        "${CMAKE_SOURCE_DIR}/assets"
        "$<TARGET_FILE_DIR:tekken8-combo-addon>/tekken8-combo-addon-assets"
    COMMENT "Copying addon assets..."
)

# ── Standalone notation parser test binary ─────────────────────────────────
add_executable(notation-test
    src/notation_parser.cpp
    src/notation_parser_test.cpp
)
target_include_directories(notation-test PRIVATE src/ vendor/nlohmann/)
target_compile_definitions(notation-test PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_compile_options(notation-test PRIVATE $<$<CXX_COMPILER_ID:MSVC>:/W3 /MP /utf-8>)
