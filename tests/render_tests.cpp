// render_tests.cpp
// Person B: tests for the renderer logic that needs no window
// (LineClearDetection). Run with: ctest --test-dir build -R render_tests
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

#include "LineClearDetection.h"

using namespace tetris;

namespace {

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

BoardGrid emptyGrid() {
    BoardGrid grid{};
    for (BoardRow& row : grid) {
        row.fill(PieceType::Empty);
    }
    return grid;
}

// Fills `row` except for the listed columns.
void fillRowExcept(BoardGrid& grid, int row, const std::vector<int>& gaps) {
    for (int x = 0; x < BoardWidth; ++x) {
        grid[row][x] = PieceType::J;
    }
    for (const int x : gaps) {
        grid[row][x] = PieceType::Empty;
    }
}

int filledCells(const BoardGrid& grid) {
    int count = 0;
    for (const BoardRow& row : grid) {
        for (const PieceType cell : row) {
            if (cell != PieceType::Empty) {
                ++count;
            }
        }
    }
    return count;
}

// Column x of the vertical I piece (rotation 1) within its 4x4 box.
int verticalIColumn() {
    return getShape(PieceType::I, 1)[0].x;
}

void testEmptyBoardHasNoFullRows() {
    expect(findFullRows(emptyGrid()).empty(), "Empty board has no full rows");
}

void testFindsFullRowsInOrder() {
    BoardGrid grid = emptyGrid();
    fillRowExcept(grid, 21, {});
    fillRowExcept(grid, 19, {});
    fillRowExcept(grid, 20, {4});
    const std::vector<int> rows = findFullRows(grid);
    expect(rows == std::vector<int>{19, 21}, "Full rows found top to bottom, gaps ignored");
}

void testLockAddsFourCellsAndKeepsOriginal() {
    const BoardGrid grid = emptyGrid();
    const ActivePiece piece{PieceType::T, 0, GridPos{3, 10}};
    const BoardGrid locked = withPieceLocked(grid, piece, GridPos{3, 18});
    expect(filledCells(locked) == CellsPerPiece, "Locking adds exactly four cells");
    expect(filledCells(grid) == 0, "Original grid untouched");
    for (const GridPos& offset : getShape(PieceType::T, 0)) {
        expect(locked[18 + offset.y][3 + offset.x] == PieceType::T,
               "Cells placed at the landing origin, not the piece's own position");
    }
}

void testVerticalIClearsFourRows() {
    // Classic Tetris setup: four rows full except one column (the well).
    BoardGrid grid = emptyGrid();
    const int well = 9;
    for (int row = 18; row < BoardTotalHeight; ++row) {
        fillRowExcept(grid, row, {well});
    }
    const ActivePiece piece{PieceType::I, 1, GridPos{0, 0}};
    const int lowestOffset = getShape(PieceType::I, 1)[3].y;
    const GridPos landing{well - verticalIColumn(), BoardTotalHeight - 1 - lowestOffset};

    const std::vector<int> rows = findFullRows(withPieceLocked(grid, piece, landing));
    expect(rows == std::vector<int>{18, 19, 20, 21}, "Vertical I in a well clears four rows");
}

void testPartialLockClearsOnlyCompletedRows() {
    BoardGrid grid = emptyGrid();
    fillRowExcept(grid, 21, {0, 1});
    fillRowExcept(grid, 20, {0});
    // O piece cells are at offsets (1,0),(2,0),(1,1),(2,1); origin x = -1
    // puts them in columns 0 and 1.
    const ActivePiece piece{PieceType::O, 0, GridPos{0, 0}};
    const std::vector<int> rows = findFullRows(withPieceLocked(grid, piece, GridPos{-1, 20}));
    expect(rows == std::vector<int>{20, 21}, "O piece completes both rows it touches");

    BoardGrid other = emptyGrid();
    fillRowExcept(other, 21, {0, 1});
    fillRowExcept(other, 20, {0, 5});
    const std::vector<int> oneRow = findFullRows(withPieceLocked(other, piece, GridPos{-1, 20}));
    expect(oneRow == std::vector<int>{21}, "Row with another gap stays");
}

void testOutOfBoundsCellsIgnored() {
    const ActivePiece piece{PieceType::I, 0, GridPos{0, 0}};
    const BoardGrid locked = withPieceLocked(emptyGrid(), piece, GridPos{8, 5});
    expect(filledCells(locked) == 2, "Cells past the right wall are dropped, not wrapped");
}

void testEmptyPieceDoesNothing() {
    const ActivePiece piece{PieceType::Empty, 0, GridPos{0, 0}};
    expect(filledCells(withPieceLocked(emptyGrid(), piece, GridPos{3, 3})) == 0,
           "Empty piece type adds nothing");
}

struct TestCase {
    const char* name;
    void (*run)();
};

} // namespace

int main() {
    const TestCase tests[] = {
        {"empty board", testEmptyBoardHasNoFullRows},
        {"full rows in order", testFindsFullRowsInOrder},
        {"lock places four cells", testLockAddsFourCellsAndKeepsOriginal},
        {"vertical I tetris", testVerticalIClearsFourRows},
        {"partial lock", testPartialLockClearsOnlyCompletedRows},
        {"out of bounds", testOutOfBoundsCellsIgnored},
        {"empty piece", testEmptyPieceDoesNothing},
    };

    int failures = 0;
    for (const TestCase& test : tests) {
        try {
            test.run();
            std::cout << "PASS " << test.name << "\n";
        } catch (const std::exception& e) {
            std::cout << "FAIL " << test.name << ": " << e.what() << "\n";
            ++failures;
        }
    }
    std::cout << (failures == 0 ? "All render tests passed\n" : "Some render tests failed\n");
    return failures == 0 ? 0 : 1;
}
