// LineClearDetection.h
// Person B: works out which rows a line clear removed, so the renderer can
// flash them and throw particles from them.
//
// Game removes full rows as soon as a piece locks, so by the time the next
// frame is drawn they are already gone. The renderer keeps the grid, piece
// and ghost from the previous frame; a piece always locks where its ghost
// was, so re-locking it on the old grid shows which rows were full.
//
// No drawing here, so tests/render_tests.cpp can check it without a window.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#ifndef TETRIS_LINE_CLEAR_DETECTION_H
#define TETRIS_LINE_CLEAR_DETECTION_H

#include <vector>

#include "Game.h"

namespace tetris {

// Copy of grid with piece's cells filled in at origin `landing`. Cells that
// fall outside the board are ignored.
BoardGrid withPieceLocked(const BoardGrid& grid, const ActivePiece& piece, GridPos landing);

// Grid row indices (0 = top hidden row) with no empty cell, top to bottom.
std::vector<int> findFullRows(const BoardGrid& grid);

} // namespace tetris

#endif // TETRIS_LINE_CLEAR_DETECTION_H
