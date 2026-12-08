# cse3150project-tetris

This is a code repository of our final project for the CSE3150: C++ Essentials. In this project, we are recreating the hit classic game, Tetris, using the C++ library allegro.

## Controls

| Key | Action |
|---|---|
| Enter | Start a game (menu) / play again (game over) |
| ← / → | Move left / right (hold to slide) |
| ↑ or X | Rotate clockwise |
| Z | Rotate counter-clockwise |
| ↓ | Soft drop |
| Space | Hard drop |
| C | Hold piece |
| P or Esc | Pause / resume |
| M | Mute / unmute sound and music |

The same list is shown on the main menu (`Controls` in `src/Renderer.cpp`). If a key binding changes in the input code (`KeyBindings::defaults()` in `KeyBindings.cpp`), update both.

Holding ← or → moves once, waits 0.17 s, then slides one cell every 0.05 s (DAS/ARR). Holding ↓ soft-drops one row every 0.05 s. Switching to another window pauses the game. The timings are in `InputTiming` in `include/InputHandler.h`.

### Scoring and speed

| Clear | Points (× level + 1) |
|---|---|
| Single / double / triple / Tetris | 100 / 300 / 500 / 800 |
| T-spin with no lines / single / double / triple | 400 / 800 / 1200 / 1600 |
| Soft drop / hard drop | 1 / 2 per row |

A **T-spin** is a T piece whose last move was a rotation and that has at least 3 of the 4 cells diagonal to its center filled (walls and floor count). A **back-to-back** bonus of 1.5× applies to a Tetris or line-clearing T-spin that directly follows another one, with no ordinary line clear in between.

You level up every 10 lines. Each level makes pieces fall 30% faster: 1 row per second at level 0, about 0.7 s per row at level 1, up to 20 rows per second at level 9 and beyond.

### Sound

Sound effects (move, rotate, hold, lock, line clear, four lines, level up, pause, game over) and the background music are generated in code by `SoundSynth.cpp`, so no sound files are needed and the music is an original tune. To replace one with a recording, put `assets/sounds/<name>.ogg` or `.wav` in the repo, using the names in `soundFileName()` (for the music: `music.ogg`). Only add files you are allowed to share, with their license, like the font in `assets/fonts/`. Without a sound device the game runs silently.

### High scores

The top 5 scores are saved to `highscores.txt` in your user data folder (on Windows `%APPDATA%\CSE3150\Tetris\highscores.txt`); the game prints the exact path when it starts. The file is plain text, one score per line. Delete it to reset the scores.

The `render_preview` development tool uses its own simpler keys: **2** to play, **3** to pause, **1** / **4** to jump to the menu / game-over screen, **R** to reset and **Esc** to quit. Movement, rotation, drops and hold use the keys above, except that X does nothing and holding an arrow moves only one cell.

## Building

The project uses CMake (3.16 or newer), a C++17 compiler and Allegro 5. Allegro is found through `pkg-config`.

### 1. Install the tools (once per computer)

**Windows (MSYS2):** install [MSYS2](https://www.msys2.org/), then in the *MSYS2 UCRT64* shell run:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-allegro mingw-w64-ucrt-x86_64-pkgconf
```

Add `C:\msys64\ucrt64\bin` to your Windows `Path` so the compiler is found and the Allegro DLLs load when you run the game outside the MSYS2 shell.

**macOS (Homebrew):**

```sh
brew install cmake ninja pkg-config allegro
```

**Linux (Ubuntu/Debian):**

```sh
sudo apt install build-essential cmake ninja-build pkg-config liballegro5-dev
```

### 2. Configure and build

From the repository root:

```sh
cmake -S . -B build -G Ninja
cmake --build build
```

### 3. Check that your machine is set up

```sh
ctest --test-dir build --output-on-failure
```

This runs `build_check`, which initialises Allegro and every addon we use and links `Game.cpp`. If it passes, your machine can build the game. Once `main.cpp` exists, the game builds as `build/tetris` (`build/tetris.exe` on Windows).

### Project layout and build targets

| Target | What it contains | Who adds files to it |
|---|---|---|
| `tetris_core` | Game rules: `Game.cpp` and the files behind it. No window, input or audio code, so it can be unit tested. | Person A |
| `tetris_states` | The app state machine (State and Observer patterns: `AppStates.cpp`, `StateMachine.cpp`), input (Command pattern and DAS/ARR timing: `KeyBindings.cpp`, `InputHandler.cpp`) the high-score table (`HighScores.cpp`), game-event detection (`GameEvents.cpp`) and the sound synthesizer (`SoundSynth.cpp`). No window code. | Person C |
| `tetris` | The game: `main.cpp`, `App.cpp` (Allegro setup and the fixed-timestep main loop) and `AudioPlayer.cpp` (Allegro audio), linked with the libraries above. | Person C |
| `build_check` | Toolchain check in `tools/build_check.cpp`. Not part of the game. | Person C |
| `tetris_render` | Rendering and UI: `Renderer` (window, fonts, screens), board/sidebar drawing, line-clear effects. Code in `src/`. | Person B |
| `render_preview` | Person B's harness in `tools/render_preview.cpp`: opens the window and draws a real `Game` before `main.cpp` exists. Keys 1-4 switch screens, arrows/Z/Space/C play, R resets. | Person B |
| `game_tests`, `render_tests` | Headless unit tests for the game rules and the renderer's line-clear detection. Run with `ctest`. | Person A, B |
| `state_machine_tests`, `input_tests`, `high_score_tests`, `audio_tests` | Headless unit tests for the screen transitions, key bindings, held-key timing, high-score saving, game-event detection and the sound synthesizer. Run with `ctest`. | Person C |

To add a source file, list it in the matching target in `CMakeLists.txt`. Put fonts, sounds and images in `assets/`; the build copies that folder next to the executable.

The UI font is [Press Start 2P](https://fonts.google.com/specimen/Press+Start+2P) by CodeMan38, under the SIL Open Font License (`assets/fonts/PressStart2P-OFL.txt`). If it can't be found, the game falls back to Allegro's built-in font.
