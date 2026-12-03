# cse3150project-tetris

This is a code repository of our final project for the CSE3150: C++ Essentials. In this project, we are recreating the hit classic game, Tetris, using the C++ library allegro.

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
| `tetris` | The game: `main.cpp`, loop, input, audio, rendering. Built only once `main.cpp` exists. | Person B and C |
| `build_check` | Toolchain check in `tools/build_check.cpp`. Not part of the game. | Person C |

To add a source file, list it in the matching target in `CMakeLists.txt`. Put fonts, sounds and images in `assets/`; the build copies that folder next to the executable.
