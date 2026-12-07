// Tetromino.h
// Shared data types describing a piece on the board: its type, rotation,
// and position. Person A owns the .cpp with real rotation-table data
// (SRS offsets etc.); this header just fixes the shapes everyone codes against.
//
// AI-ASSISTANCE NOTE: Original shared header drafted with AI assistance.
// Person A additions were also AI-assisted; see AI_USAGE_A.md.

#ifndef TETRIS_TETROMINO_H
#define TETRIS_TETROMINO_H

#include <array>
#include "Constants.h"

namespace tetris {

// Simple integer grid coordinate. Used for board cells, piece offsets,
// and the ghost-piece position.
struct GridPos {
    int x = 0;
    int y = 0;

    bool operator==(const GridPos& other) const {
        return x == other.x && y == other.y;
    }
    bool operator!=(const GridPos& other) const {
        return !(*this == other);
    }
};

// Each tetromino has 4 rotation states; each state is 4 cells, given as
// offsets from the piece's origin. Person A fills in the real SRS data
// (e.g. in Tetromino.cpp); this is just the shape of the data everyone
// else's code assumes.
inline constexpr int kCellsPerPiece = 4;
inline constexpr int kRotationStates = 4;

using RotationShape = std::array<GridPos, kCellsPerPiece>;
using RotationTable = std::array<RotationShape, kRotationStates>;

// A piece instance as it exists on the board: what it is, which rotation
// state it's in, and where its origin sits in board-grid coordinates.
struct ActivePiece {
    PieceType type = PieceType::Empty;
    int rotationState = 0;     // 0..kRotationStates-1
    GridPos position{0, 0};    // origin cell on the board grid
};

// Offsets from a piece origin, with x increasing right and y increasing down.
// The renderer can use this for active, ghost, hold and next pieces.
const RotationShape& getShape(PieceType type, int rotationState);

// Five SRS kick attempts in order (including the unshifted rotation).
using KickTable = std::array<GridPos, 5>;
KickTable getWallKicks(PieceType type, int from, int to);

} // namespace tetris

#endif // TETRIS_TETROMINO_H
