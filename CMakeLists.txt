cmake_minimum_required(VERSION 3.16)

project(Tetris LANGUAGES CXX)

# ---------------------------------------------------------------------------
# Compiler settings shared by every target
# ---------------------------------------------------------------------------
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON) # lets editors/clangd see include paths

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Debug CACHE STRING "Build type" FORCE)
endif()

add_library(tetris_warnings INTERFACE)
if(MSVC)
    target_compile_options(tetris_warnings INTERFACE /W4 /permissive-)
else()
    target_compile_options(tetris_warnings INTERFACE -Wall -Wextra -Wpedantic)
endif()

# ---------------------------------------------------------------------------
# Allegro 5, found through pkg-config.
# Works with MSYS2 (Windows), Homebrew (macOS) and apt/dnf (Linux).
# ---------------------------------------------------------------------------
find_package(PkgConfig REQUIRED)
pkg_check_modules(ALLEGRO REQUIRED IMPORTED_TARGET
    allegro-5
    allegro_main-5
    allegro_primitives-5
    allegro_font-5
    allegro_ttf-5
    allegro_image-5
    allegro_audio-5
    allegro_acodec-5
)
# Core Allegro only (no addons). Constants.h needs it for ALLEGRO_COLOR.
pkg_check_modules(ALLEGRO_CORE REQUIRED IMPORTED_TARGET allegro-5)

# ---------------------------------------------------------------------------
# tetris_core: game rules (Person A). No display, audio or input code here,
# so it can be unit tested without opening a window.
# Add A's new .cpp files to this list.
# ---------------------------------------------------------------------------
add_library(tetris_core STATIC
    Game.cpp
    Tetromino.cpp
)
target_include_directories(tetris_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(tetris_core
    PUBLIC  PkgConfig::ALLEGRO_CORE
    PRIVATE tetris_warnings
)

# ---------------------------------------------------------------------------
# tetris_render: rendering and UI (Person B). Everything that draws.
# Add B's new .cpp files to this list.
# ---------------------------------------------------------------------------
add_library(tetris_render STATIC
    src/Renderer.cpp
    src/DrawUtils.cpp
    src/Effects.cpp
    src/LineClearDetection.cpp
)
target_link_libraries(tetris_render
    PUBLIC  tetris_core PkgConfig::ALLEGRO
    PRIVATE tetris_warnings
)

# ---------------------------------------------------------------------------
# tetris_states: Person C's logic with no window or event-loop code: the
# app state machine (State and Observer patterns), input handling (Command
# pattern, DAS/ARR), the high-score table, game-event detection and the
# sound synthesizer. Tested by state_machine_tests, input_tests,
# high_score_tests and audio_tests.
# ---------------------------------------------------------------------------
add_library(tetris_states STATIC
    AppStates.cpp
    StateMachine.cpp
    KeyBindings.cpp
    InputHandler.cpp
    HighScores.cpp
    GameEvents.cpp
    SoundSynth.cpp
)
target_link_libraries(tetris_states
    PUBLIC  tetris_core
    PRIVATE tetris_warnings
)

# ---------------------------------------------------------------------------
# tetris: the game itself (loop, input, audio).
# Built once main.cpp exists. Add C's .cpp files to TETRIS_APP_SOURCES.
# ---------------------------------------------------------------------------
set(TETRIS_APP_SOURCES
    main.cpp
    App.cpp
    AudioPlayer.cpp
)

if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/main.cpp)
    add_executable(tetris ${TETRIS_APP_SOURCES})
    target_link_libraries(tetris PRIVATE tetris_states tetris_render tetris_warnings)

    # Copy assets/ (fonts, sounds, images) next to the executable so the game
    # can load them with relative paths.
    if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/assets)
        add_custom_command(TARGET tetris POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory
                    ${CMAKE_CURRENT_SOURCE_DIR}/assets
                    $<TARGET_FILE_DIR:tetris>/assets
            COMMENT "Copying assets next to the executable"
        )
    endif()
else()
    message(STATUS "main.cpp not found yet: skipping the 'tetris' executable")
endif()

# ---------------------------------------------------------------------------
# build_check: confirms the toolchain, Allegro and every addon link and
# initialise on this machine. Run it after setting up a new computer.
# ---------------------------------------------------------------------------
add_executable(build_check tools/build_check.cpp)
target_link_libraries(build_check PRIVATE tetris_core PkgConfig::ALLEGRO tetris_warnings)

# ---------------------------------------------------------------------------
# render_preview: Person B's harness. Opens the window and draws the stub
# Game so rendering can be checked before main.cpp exists.
# ---------------------------------------------------------------------------
add_executable(render_preview tools/render_preview.cpp)
target_link_libraries(render_preview PRIVATE tetris_render tetris_warnings)
if(EXISTS ${CMAKE_CURRENT_SOURCE_DIR}/assets)
    add_custom_command(TARGET render_preview POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory
                ${CMAKE_CURRENT_SOURCE_DIR}/assets
                $<TARGET_FILE_DIR:render_preview>/assets
        COMMENT "Copying assets next to render_preview"
    )
endif()

# ---------------------------------------------------------------------------
# Tests (run with: ctest --test-dir build)
# Person A: put unit tests in tests/ and add them here, for example:
#   add_executable(game_tests tests/game_tests.cpp)
#   target_link_libraries(game_tests PRIVATE tetris_core tetris_warnings)
#   add_test(NAME game_tests COMMAND game_tests)
# ---------------------------------------------------------------------------
enable_testing()
add_test(NAME build_check COMMAND build_check)

add_executable(game_tests tests/game_tests.cpp)
target_link_libraries(game_tests PRIVATE tetris_core tetris_warnings)
# Headless test: on macOS allegro.h renames main() for allegro_main unless
# told not to, and this target does not link allegro_main.
target_compile_definitions(game_tests PRIVATE ALLEGRO_NO_MAGIC_MAIN)

# Person B: renderer logic that needs no window (line-clear detection).
add_executable(render_tests tests/render_tests.cpp src/LineClearDetection.cpp)
target_include_directories(render_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_link_libraries(render_tests PRIVATE tetris_core tetris_warnings)
target_compile_definitions(render_tests PRIVATE ALLEGRO_NO_MAGIC_MAIN)
add_test(NAME render_tests COMMAND render_tests)
add_test(NAME game_tests COMMAND game_tests)

# Person C: every state transition, without opening a window.
add_executable(state_machine_tests tests/state_machine_tests.cpp)
target_link_libraries(state_machine_tests PRIVATE tetris_states tetris_warnings)
target_compile_definitions(state_machine_tests PRIVATE ALLEGRO_NO_MAGIC_MAIN)
add_test(NAME state_machine_tests COMMAND state_machine_tests)

# Person C: key bindings and held-key timing (DAS/ARR), without a window.
add_executable(input_tests tests/input_tests.cpp)
target_link_libraries(input_tests PRIVATE tetris_states tetris_warnings)
target_compile_definitions(input_tests PRIVATE ALLEGRO_NO_MAGIC_MAIN)
add_test(NAME input_tests COMMAND input_tests)

# Person C: high-score table, its stream operators and file saving.
add_executable(high_score_tests tests/high_score_tests.cpp)
target_link_libraries(high_score_tests PRIVATE tetris_states tetris_warnings)
add_test(NAME high_score_tests COMMAND high_score_tests)

# Person C: game-event detection and the sound synthesizer (no sound device).
add_executable(audio_tests tests/audio_tests.cpp)
target_link_libraries(audio_tests PRIVATE tetris_states tetris_warnings)
target_compile_definitions(audio_tests PRIVATE ALLEGRO_NO_MAGIC_MAIN)
add_test(NAME audio_tests COMMAND audio_tests)
