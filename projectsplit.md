# Tetris Remake: Work Split

The cleanest way to split Tetris three ways is by layer. One person owns the game rules, one owns what's on screen, and one owns input, the game loop and the build. These pieces only touch at a few well-defined points, so you can work in parallel without constantly blocking each other.

## Before anyone codes: agree on the interfaces together (about 1 session)

Spend your first meeting writing the shared header files as a group. Together, define:

- **The `Game`/`Board` class's public API.** For example `moveLeft()`, `moveRight()`, `rotateCW()`, `softDrop()`, `hardDrop()`, `hold()` and `tick()`, plus read-only getters the renderer can call: the grid, the active piece, the ghost piece position, the next queue, the held piece, score, level and lines.
- **A `GameState` enum:** Menu, Playing, Paused, GameOver.
- **Constants:** board size (10×20 visible), cell size and the color for each piece type.

When the headers are settled, each person can build against them using stubs, and integrating everything later is painless.

## Person A: Game logic (pure C++, no Allegro)

- Tetromino representation: the 7 pieces and their rotation states
- Board grid, collision detection, locking pieces, clearing lines
- Rotation with wall kicks (the SRS system if you want it to feel like modern Tetris)
- 7-bag randomizer, next-piece queue, hold
- Scoring, levels, gravity speed curve, game-over detection
- Unit tests for all of the above. This is easy because none of it depends on graphics.

This is the most algorithm-heavy part, but it's also the most self-contained.

## Person B: Rendering and UI

- Allegro display setup, plus loading fonts and images (`allegro_primitives`, `allegro_font`/`ttf`, `allegro_image`)
- Drawing the board, locked blocks, active piece and ghost piece
- Sidebar panels: next queue, hold box, score/level/lines
- Screens for the main menu, pause overlay and game over/high scores
- Visual polish: line-clear flash animation, colors, maybe a simple theme

## Person C: Game loop, input, audio and infrastructure

- Build system (CMake) so the project compiles the same way on all three machines. Do this first, because everyone needs it.
- Allegro event queue and timers, with a fixed-timestep game loop that calls `tick()`
- Input handling, including DAS/ARR. This is the "hold left and the piece slides after a delay" behavior, and it matters a lot for how the game feels.
- State machine transitions between menu, play, pause and game over
- Sound effects and music (`allegro_audio`/`acodec`)
- Saving and loading high scores to a file
- Owns integration: making sure A's and B's pieces connect

## Things that keep it fair and keep you out of trouble

- **Everyone reviews someone else's code.** Use Git with branches and pull requests, and rotate reviewers (A reviews B, B reviews C, C reviews A). Everyone ends up understanding the whole codebase, which helps if you have a demo or individual questions.
- **Spread the C++ features around.** This is a C++ Essentials course, so each person's module should show real C++: classes and inheritance or polymorphism, STL containers, RAII and smart pointers for Allegro resources, `const`-correctness. Don't let one person write all the "interesting" C++ while another just calls library functions.
- **Plan integration checkpoints.** For example:
  1. Week 1: a piece falls and you can move it on screen, with stubs allowed.
  2. Week 2: the game is fully playable.
  3. Final stretch: polish, menus, audio and bug fixing.
- **Mind the AI rule.** Your instructor says a classic-game remake is fine *if you write the code yourselves*, and suggests designing an original game if you'll mainly use AI. Either way, you have to acknowledge any AI use and record your key prompts. Have each person keep a short log for their own module so the statement is easy to put together at the end.

## Stretch goals

If you want each person to have a "signature" feature for the demo, give each one a stretch goal in their own area:

- **A:** T-spin detection
- **B:** particle effects on line clears
- **C:** a 2-player split-screen mode or a settings menu for remapping keys
