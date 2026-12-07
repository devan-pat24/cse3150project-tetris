# Person A — game engine handoff

## Files
- `Game.cpp`: complete implementation of the existing game interface.
- `Game.h`: existing public methods and types unchanged; private helper methods,
  timing and randomizer state added.
- `Tetromino.cpp`: 28 rotation shapes and SRS kick tables.
- `Tetromino.h`: added `getShape(PieceType, int)` and `getWallKicks(...)`.
- `tests/game_tests.cpp`: 17 test groups using a small private friend fixture
  for reproducible board setups; no public board-editing API added.
- `CMakeLists.txt`: adds Tetromino.cpp to tetris_core and registers game_tests.
- `AI_USAGE_A.md`: factual AI assistance log for the project report.

No changes were made to Constants.h, GameState.h, README.md, projectsplit.md,
.gitignore or tools/build_check.cpp. Allegro remains a required dependency.

## Person B: rendering
All board coordinates are zero-based, x increasing right and y increasing down.
Grid rows 0 and 1 are hidden; rows 2 through 21 are visible. `getGrid()` contains
only locked cells. Use `getShape(piece.type, piece.rotationState)` to obtain
four offsets from `piece.position`; for ghost rendering use the same shape and
`getGhostPosition()` as the origin. Skip cells in the hidden rows and subtract
`kBoardHiddenRows` from board y before converting to pixels. Piece origins can
be negative at a wall while all occupied cells are in bounds. Do not pass
PieceType::Empty or PieceType::Count to getShape. For hold and queue previews,
use rotation 0 and center the occupied cells in the preview panel. Queue front
is the next piece; queue size is five. Do not draw active/ghost after game over
unless intentionally showing the final piece; the failed spawn can overlap grid cells.

## Person C: input and loop
The constructor initializes a fresh board but remains in Menu, as the existing
build_check expects. To start or restart: `game.reset();` then
`game.setState(GameState::Playing);`. `reset()` resets gameplay data but
preserves the existing application state. All actions and tick are ignored
unless the state is Playing and the game-over flag is false.
Call tick with seconds, e.g. `game.tick(1.0 / kTickRateHz);` at 60 Hz.
Pause/resume via setState; do not call reset to resume. A spawn collision sets
both isGameOver() and GameState::GameOver. Observe state transitions even if
Game sets GameOver inside a tick or action. No window, audio or input code is
added here; DAS/ARR, event handling, sound and persistence remain Person C's work.

## Gameplay choices
- 10 x 20 visible board, two hidden rows, spawn origin (3,0), rotation state 0.
- SRS rotations and ordered kicks, including distinct I kicks; O stays in the
  same occupied cells. The stored board bounds are the ceiling; no cells may
  occupy y < 0. Top-out is a blocked spawn (including a spawn from hold).
- Seven-bag random selection without replacement; five upcoming pieces.
- Hold once per locked piece, with a fresh spawn orientation and position.
- Score: soft drop +1/cell, hard drop +2/cell; single/double/triple/Tetris line
  clear = 100/300/500/800 multiplied by (current level + 1).
- Starts at level 0; level increases every 10 total lines. Base gravity is 1.0
  second per cell, multiplied by 0.8 each level, with a 0.05-second minimum.
- Grounded lock delay is 0.5 seconds, reset by successful grounded movement
  or non-O rotation at most 15 times per piece. Hard drop locks immediately.
- These are simple design choices, not a claim of full official Tetris Guideline
  compliance. Optional T-spin stretch goal, combos and back-to-back bonuses
  are not implemented.

## Build and tests on a machine with Allegro
From the repository root (on Windows, use the MSYS2 UCRT64 shell described
in the existing README):

```sh
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build -R '^game_tests$' --output-on-failure
ctest --test-dir build --output-on-failure
```

`game_tests` does not need a window or initialized audio. The existing
`build_check` tests actual Allegro addons and keyboard setup and should be run
on a suitable desktop machine. The uploaded snapshot has no main.cpp, so the
actual game executable is not yet built; B and C still need to integrate.

## Test results in the AI environment (December 6, 2026)
- GCC C++17 with -Wall -Wextra -Wpedantic -Werror: compiled successfully.
- 17/17 test groups passed (all 28 shapes, movement, CW/CCW, wall/floor kicks,
  blocked rotations, drops, ghost, bag/queue, hold, one to four lines,
  separated lines, levels/gravity, lock delay, lock reset limit, top-out/reset,
  inactive states, simulated play).
- 100 additional consecutive test suite runs passed.
- Separate GCC AddressSanitizer + UndefinedBehaviorSanitizer run: 17/17 passed,
  no sanitizer diagnostics observed.
- Full CMake configuration was attempted and failed at pkg-config because
  Allegro and its addons are absent. Package installation could not proceed
  due to DNS/network restrictions. Headless tests were compiled directly
  with an external temporary header declaring ALLEGRO_COLOR and al_map_rgb;
  no Allegro functions were called. This stand-in is not included in the repo.
  Actual Allegro compilation/linking and UI integration remain unverified.

## Git integration
Use the changes-only archive to copy the listed files into an up-to-date clone.
Create a branch first (`git switch -c person-a-game-logic`). If CMakeLists.txt
or either shared header changed since the original snapshot, merge the small
additions rather than overwriting your teammates' newer changes. Inspect
`git diff` and `git status`, run the tests, then stage the listed files, commit
and push the branch for review. Do not replace the entire remote repository
with this snapshot.
