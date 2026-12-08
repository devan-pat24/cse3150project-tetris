// Game.h
// Public interface for the Game/Board class: the single point of contact
// between Person A's logic, Person B's rendering, and Person C's loop/input.
//
// Design intent (agreed as a team):
//   - Person A implements Game.cpp with the real rules.
//   - Person B only ever calls the const getters below to draw a frame.
//   - Person C only ever calls the action methods + tick() from the loop,
//     and reads getState()/getGameOverFlag() to drive the state machine.
//   - Everyone else can build/link against this header with a stub .cpp
//     before A's real implementation lands.
//
// AI-ASSISTANCE NOTE: Original shared header drafted with AI assistance.
// Person A additions were also AI-assisted; see AI_USAGE_A.md.

#ifndef TETRIS_GAME_H
#define TETRIS_GAME_H

#include <array>
#include <vector>
#include <optional>
#include <random>

#include "Constants.h"
#include "GameState.h"
#include "Tetromino.h"

namespace tetris {

// One row of the board grid, one PieceType per cell.
using BoardRow = std::array<PieceType, BoardWidth>;

// Full board grid, including hidden rows above the visible area.
using BoardGrid = std::array<BoardRow, BoardTotalHeight>;

class Game {
public:
    Game();
    ~Game();

    // Not copyable: Game owns gameplay state (and, via composition, may own
    // RAII-wrapped Allegro resources through other classes). Moving is fine.
    Game(const Game&) = delete;
    Game& operator=(const Game&) = delete;
    Game(Game&&) noexcept = default;
    Game& operator=(Game&&) noexcept = default;

    // -----------------------------------------------------------------
    // Lifecycle
    // -----------------------------------------------------------------

    // Resets the board, score, level, queue, and spawns the first piece.
    // Call when entering Playing from Menu or after GameOver -> restart.
    void reset();

    // Advances game logic by one fixed timestep (gravity, lock delay, etc.).
    // Called once per tick by Person C's fixed-timestep loop while
    // getState() == GameState::Playing.
    void tick(double deltaSeconds);

    // -----------------------------------------------------------------
    // Player actions (Person C calls these from input handling)
    // -----------------------------------------------------------------

    void moveLeft();
    void moveRight();
    void rotateCW();
    void rotateCCW();
    void softDrop();   // hold-to-fall-faster; one "step" per call
    void hardDrop();   // instantly drop and lock
    void hold();       // swap active piece with the held piece

    // -----------------------------------------------------------------
    // State machine plumbing
    // -----------------------------------------------------------------

    GameState getState() const;
    void setState(GameState newState);

    // -----------------------------------------------------------------
    // Read-only getters for the renderer (Person B)
    // -----------------------------------------------------------------

    // Locked-in cells only; does not include the active/ghost piece.
    const BoardGrid& getGrid() const;

    const ActivePiece& getActivePiece() const;

    // Where the active piece would land if hard-dropped right now.
    GridPos getGhostPosition() const;

    // Upcoming pieces, front() is the next piece to spawn.
    const std::vector<PieceType>& getNextQueue() const;

    // Empty if nothing is held yet.
    std::optional<PieceType> getHeldPiece() const;

    int getScore() const;
    int getLevel() const;
    int getLinesCleared() const;

    // True once a spawned piece immediately collides (classic top-out).
    bool isGameOver() const;

private:
    friend struct GameTestAccess;

    bool canPlay() const;
    bool canPlace(const ActivePiece& piece) const;
    bool isGrounded() const;
    bool tryMove(int dx, int dy);
    void rotate(int direction);
    void resetLockAfterMove();
    void fillQueue();
    void spawnNext();
    void spawnPiece(PieceType type);
    void lockPiece();
    int clearLines();
    double gravityInterval() const;
    bool isTSpin() const; // added by Person C: checked just before locking

    GameState state_ = GameState::Menu;

    BoardGrid grid_{};
    ActivePiece activePiece_{};
    std::vector<PieceType> nextQueue_;
    std::optional<PieceType> heldPiece_;
    bool holdUsedThisTurn_ = false;

    int score_ = 0;
    int level_ = 0;
    int linesCleared_ = 0;
    bool gameOver_ = false;

    double gravityAccumulator_ = 0.0;
    double lockAccumulator_ = 0.0;
    int lockResets_ = 0;

    // Added by Person C for T-spin and back-to-back scoring.
    bool lastMoveWasRotation_ = false; // the piece's last successful move
    bool backToBackReady_ = false;     // the last line clear was "difficult"

    std::vector<PieceType> bag_;
    std::mt19937 randomEngine_{std::random_device{}()};
};

} // namespace tetris

#endif // TETRIS_GAME_H
