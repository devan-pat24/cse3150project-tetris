// Game logic: the board, pieces, movement, and scoring.
#include "Game.h"
#include <cmath>

namespace tetris {

namespace {
    constexpr double lockDelay = 0.5;
    constexpr int maxLockResets = 15;
}

Game::Game() {
    reset();
}

Game::~Game() = default;

void Game::reset() {
    for (int y = 0; y < BoardTotalHeight; y++) {
        for (int x = 0; x < BoardWidth; x++) {
            grid_[y][x] = PieceType::Empty;
        }
    }

    nextQueue_.clear();
    bag_.clear();
    heldPiece_.reset();
    holdUsedThisTurn_ = false;
    score_ = 0;
    level_ = 0;
    linesCleared_ = 0;
    gameOver_ = false;
    backToBackReady_ = false;
    spawnNext();
    // Person C controls when the game enters Playing.
}

bool Game::canPlay() const {
    return state_ == GameState::Playing && !gameOver_;
}

bool Game::canPlace(const ActivePiece& piece) const {
    const RotationShape& shape = getShape(piece.type, piece.rotationState);
    for (int i = 0; i < CellsPerPiece; i++) {
        int x = piece.position.x + shape[i].x;
        int y = piece.position.y + shape[i].y;
        if (x < 0 || x >= BoardWidth || y < 0 || y >= BoardTotalHeight) {
            return false;
        }
        if (grid_[y][x] != PieceType::Empty) {
            return false;
        }
    }
    return true;
}

bool Game::isGrounded() const {
    ActivePiece below = activePiece_;
    below.position.y++;
    return !canPlace(below);
}

bool Game::tryMove(int dx, int dy) {
    ActivePiece moved = activePiece_;
    moved.position.x += dx;
    moved.position.y += dy;
    if (canPlace(moved)) {
        activePiece_ = moved;
        lastMoveWasRotation_ = false; // any shift or drop ends a T-spin setup
        return true;
    }
    return false;
}

void Game::resetLockAfterMove() {
    if (lockResets_ < maxLockResets) {
        lockAccumulator_ = 0.0;
        lockResets_++;
    }
}

void Game::moveLeft() {
    if (!canPlay()) return;
    bool wasGrounded = isGrounded();
    if (tryMove(-1, 0) && wasGrounded) {
        resetLockAfterMove();
    }
}

void Game::moveRight() {
    if (!canPlay()) return;
    bool wasGrounded = isGrounded();
    if (tryMove(1, 0) && wasGrounded) {
        resetLockAfterMove();
    }
}

void Game::rotate(int direction) {
    if (!canPlay()) return;
    int oldRotation = activePiece_.rotationState;
    int newRotation = (oldRotation + direction + RotationStates) % RotationStates;
    KickTable kicks = getWallKicks(activePiece_.type, oldRotation, newRotation);
    bool wasGrounded = isGrounded();

    for (int i = 0; i < 5; i++) {
        ActivePiece rotated = activePiece_;
        rotated.rotationState = newRotation;
        rotated.position.x += kicks[i].x;
        rotated.position.y += kicks[i].y;
        if (canPlace(rotated)) {
            activePiece_ = rotated;
            lastMoveWasRotation_ = true;
            if (wasGrounded && activePiece_.type != PieceType::O) {
                resetLockAfterMove();
            }
            return;
        }
    }
}

void Game::rotateCW() {
    rotate(1);
}

void Game::rotateCCW() {
    rotate(-1);
}

void Game::softDrop() {
    if (!canPlay()) return;
    if (tryMove(0, 1)) {
        score_++;
        gravityAccumulator_ = 0.0;
    }
}

void Game::hardDrop() {
    if (!canPlay()) return;
    while (tryMove(0, 1)) {
        score_ += 2;
    }
    lockPiece();
}

void Game::fillQueue() {
    while (nextQueue_.size() < static_cast<std::size_t>(NextQueueSize)) {
        if (bag_.empty()) {
            bag_.push_back(PieceType::I);
            bag_.push_back(PieceType::O);
            bag_.push_back(PieceType::T);
            bag_.push_back(PieceType::S);
            bag_.push_back(PieceType::Z);
            bag_.push_back(PieceType::J);
            bag_.push_back(PieceType::L);
        }

        // Choose one random piece from the remaining bag and remove it.
        // A new bag is only made after all seven pieces have been chosen.
        std::uniform_int_distribution<int> pick(0, static_cast<int>(bag_.size()) - 1);
        int index = pick(randomEngine_);
        nextQueue_.push_back(bag_[index]);
        bag_.erase(bag_.begin() + index);
    }
}

void Game::spawnNext() {
    fillQueue();
    PieceType next = nextQueue_.front();
    nextQueue_.erase(nextQueue_.begin());
    fillQueue();
    spawnPiece(next);
}

void Game::spawnPiece(PieceType type) {
    activePiece_.type = type;
    activePiece_.rotationState = 0;
    activePiece_.position = GridPos{(BoardWidth - 4) / 2, 0};
    lastMoveWasRotation_ = false;
    gravityAccumulator_ = 0.0;
    lockAccumulator_ = 0.0;
    lockResets_ = 0;

    if (!canPlace(activePiece_)) {
        gameOver_ = true;
        state_ = GameState::GameOver;
    }
}

void Game::hold() {
    if (!canPlay() || holdUsedThisTurn_) return;

    PieceType current = activePiece_.type;
    if (heldPiece_.has_value()) {
        PieceType previous = heldPiece_.value();
        heldPiece_ = current;
        spawnPiece(previous);
    } else {
        heldPiece_ = current;
        spawnNext();
    }
    holdUsedThisTurn_ = true;
}

int Game::clearLines() {
    int cleared = 0;
    int y = BoardTotalHeight - 1;
    while (y >= 0) {
        bool full = true;
        for (int x = 0; x < BoardWidth; x++) {
            if (grid_[y][x] == PieceType::Empty) {
                full = false;
            }
        }

        if (full) {
            cleared++;
            // Shift every row above the completed row down one space.
            for (int row = y; row > 0; row--) {
                for (int x = 0; x < BoardWidth; x++) {
                    grid_[row][x] = grid_[row - 1][x];
                }
            }
            for (int x = 0; x < BoardWidth; x++) {
                grid_[0][x] = PieceType::Empty;
            }
            // Check the same row again because another row moved into it.
        } else {
            y--;
        }
    }
    return cleared;
}

// T-spin (added by Person C), using the common "3-corner" rule:
//   - the piece is a T,
//   - its last successful move was a rotation (not a shift or a drop), and
//   - at least 3 of the 4 cells diagonal to the T's center are filled
//     (walls and the floor count as filled).
// The T's center is cell (1,1) of its 3x3 box in every rotation, so the
// corners are (0,0), (2,0), (0,2) and (2,2) from the piece's position.
// Must be checked before the piece is written into the grid.
bool Game::isTSpin() const {
    if (activePiece_.type != PieceType::T || !lastMoveWasRotation_) {
        return false;
    }
    const GridPos corners[4] = {{0, 0}, {2, 0}, {0, 2}, {2, 2}};
    int filled = 0;
    for (const GridPos& corner : corners) {
        const int x = activePiece_.position.x + corner.x;
        const int y = activePiece_.position.y + corner.y;
        const bool outside = x < 0 || x >= BoardWidth || y < 0 || y >= BoardTotalHeight;
        if (outside || grid_[y][x] != PieceType::Empty) {
            filled++;
        }
    }
    return filled >= 3;
}

void Game::lockPiece() {
    const bool tSpin = isTSpin();

    const RotationShape& shape = getShape(activePiece_.type, activePiece_.rotationState);
    for (int i = 0; i < CellsPerPiece; i++) {
        int x = activePiece_.position.x + shape[i].x;
        int y = activePiece_.position.y + shape[i].y;
        grid_[y][x] = activePiece_.type;
    }

    int cleared = clearLines();
    int points = 0;
    if (tSpin) {
        // T-spins score more than the same number of ordinary lines, and
        // even a T-spin that clears nothing earns points.
        const int tSpinPoints[4] = {400, 800, 1200, 1600};
        points = tSpinPoints[cleared < 3 ? cleared : 3];
    } else if (cleared == 1) points = 100;
    else if (cleared == 2) points = 300;
    else if (cleared == 3) points = 500;
    else if (cleared == 4) points = 800;

    // Back-to-back (added by Person C): a "difficult" clear (a Tetris or a
    // T-spin that clears lines) right after another difficult clear, with no
    // ordinary clear in between, scores 1.5x. Locks that clear nothing
    // don't break the chain.
    if (cleared > 0) {
        const bool difficult = cleared == 4 || tSpin;
        if (difficult && backToBackReady_) {
            points = points * 3 / 2;
        }
        backToBackReady_ = difficult;
    }

    score_ += points * (level_ + 1);
    linesCleared_ += cleared;
    level_ = linesCleared_ / LinesPerLevel;
    holdUsedThisTurn_ = false;
    spawnNext();
}

double Game::gravityInterval() const {
    // Each level makes the piece fall 30% faster (Person C changed this from
    // 20% so the speed-up is easier to feel), down to 20 rows per second.
    double interval = 1.0;
    for (int i = 0; i < level_; i++) {
        interval *= 0.7;
        if (interval < 0.05) return 0.05;
    }
    return interval;
}

void Game::tick(double deltaSeconds) {
    if (!canPlay() || deltaSeconds <= 0.0 || !std::isfinite(deltaSeconds)) return;

    // Use small time slices so the lock timer only advances while grounded.
    // The normal loop calls this at 60 Hz, but larger time steps work too.
    while (deltaSeconds > 0.0 && canPlay()) {
        double step = deltaSeconds;
        if (step > 1.0 / TickRateHz) {
            step = 1.0 / TickRateHz;
        }
        deltaSeconds -= step;

        if (isGrounded()) {
            gravityAccumulator_ = 0.0;
            lockAccumulator_ += step;
            if (lockAccumulator_ + 0.000000001 >= lockDelay) {
                lockPiece();
            }
        } else {
            gravityAccumulator_ += step;
            if (gravityAccumulator_ + 0.000000001 >= gravityInterval()) {
                gravityAccumulator_ -= gravityInterval();
                if (gravityAccumulator_ < 0.0) gravityAccumulator_ = 0.0;
                tryMove(0, 1);
            }
        }
    }
}

GameState Game::getState() const { return state_; }
void Game::setState(GameState newState) { state_ = newState; }
const BoardGrid& Game::getGrid() const { return grid_; }
const ActivePiece& Game::getActivePiece() const { return activePiece_; }

GridPos Game::getGhostPosition() const {
    if (gameOver_) return activePiece_.position;
    ActivePiece ghost = activePiece_;
    ActivePiece below = ghost;
    below.position.y++;
    while (canPlace(below)) {
        ghost = below;
        below.position.y++;
    }
    return ghost.position;
}

const std::vector<PieceType>& Game::getNextQueue() const { return nextQueue_; }
std::optional<PieceType> Game::getHeldPiece() const { return heldPiece_; }
int Game::getScore() const { return score_; }
int Game::getLevel() const { return level_; }
int Game::getLinesCleared() const { return linesCleared_; }
bool Game::isGameOver() const { return gameOver_; }

} // namespace tetris
