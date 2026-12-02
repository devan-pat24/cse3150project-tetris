// Game.cpp (STUB)
// Minimal placeholder implementation so Person B and Person C can compile
// and link against Game.h immediately. No real game rules live here —
// Person A replaces this file entirely with the real logic.
//
// Behavior intentionally fake/fixed:
//   - reset() just clears the board and queues a few placeholder pieces.
//   - tick() does nothing.
//   - Movement/rotation methods are no-ops.
//   - hardDrop() flips gameOver_ to true after a few calls, just so C's
//     state-machine wiring has something to react to during integration.
//
// AI-ASSISTANCE NOTE: Drafted with AI assistance per professor's approval,
// as a non-functional placeholder only. Person A's real implementation
// replaces all of this.

#include "Game.h"

namespace tetris {

Game::Game() {
    reset();
}

Game::~Game() = default;

void Game::reset() {
    for (auto& row : grid_) {
        row.fill(PieceType::Empty);
    }

    activePiece_ = ActivePiece{PieceType::T, 0, GridPos{kBoardWidth / 2, 0}};

    nextQueue_.clear();
    nextQueue_.assign(kNextQueueSize, PieceType::I); // placeholder: all "I"

    heldPiece_.reset();
    holdUsedThisTurn_ = false;

    score_ = 0;
    level_ = 0;
    linesCleared_ = 0;
    gameOver_ = false;
    gravityAccumulator_ = 0.0;
}

void Game::tick(double /*deltaSeconds*/) {
    // Stub: no gravity, no locking, no line clears yet.
}

void Game::moveLeft()  { /* stub: no-op */ }
void Game::moveRight() { /* stub: no-op */ }
void Game::rotateCW()  { /* stub: no-op */ }
void Game::rotateCCW() { /* stub: no-op */ }
void Game::softDrop()  { /* stub: no-op */ }

void Game::hardDrop() {
    // Stub: pretend the piece locked and bump score so UI wiring has
    // something visible to show during integration testing.
    score_ += 10;
}

void Game::hold() {
    if (holdUsedThisTurn_) {
        return;
    }
    std::optional<PieceType> previous = heldPiece_;
    heldPiece_ = activePiece_.type;
    if (previous.has_value()) {
        activePiece_.type = *previous;
    }
    holdUsedThisTurn_ = true;
}

GameState Game::getState() const {
    return state_;
}

void Game::setState(GameState newState) {
    state_ = newState;
}

const BoardGrid& Game::getGrid() const {
    return grid_;
}

const ActivePiece& Game::getActivePiece() const {
    return activePiece_;
}

GridPos Game::getGhostPosition() const {
    // Stub: ghost piece just sits at the bottom row directly below spawn.
    return GridPos{activePiece_.position.x, kBoardTotalHeight - 1};
}

const std::vector<PieceType>& Game::getNextQueue() const {
    return nextQueue_;
}

std::optional<PieceType> Game::getHeldPiece() const {
    return heldPiece_;
}

int Game::getScore() const {
    return score_;
}

int Game::getLevel() const {
    return level_;
}

int Game::getLinesCleared() const {
    return linesCleared_;
}

bool Game::isGameOver() const {
    return gameOver_;
}

} // namespace tetris
