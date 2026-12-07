// LineClearDetection.cpp
// Person B: see LineClearDetection.h.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#include "LineClearDetection.h"

#include <algorithm>

namespace tetris {

BoardGrid withPieceLocked(const BoardGrid& grid, const ActivePiece& piece, GridPos landing) {
    BoardGrid result = grid;
    if (piece.type == PieceType::Empty || piece.type == PieceType::Count) {
        return result;
    }

    for (const GridPos& offset : getShape(piece.type, piece.rotationState)) {
        const int x = landing.x + offset.x;
        const int y = landing.y + offset.y;
        if (x >= 0 && x < BoardWidth && y >= 0 && y < BoardTotalHeight) {
            result[y][x] = piece.type;
        }
    }
    return result;
}

std::vector<int> findFullRows(const BoardGrid& grid) {
    std::vector<int> rows;
    for (int y = 0; y < BoardTotalHeight; ++y) {
        const BoardRow& row = grid[y];
        const bool full = std::none_of(row.begin(), row.end(), [](PieceType cell) {
            return cell == PieceType::Empty;
        });
        if (full) {
            rows.push_back(y);
        }
    }
    return rows;
}

} // namespace tetris
