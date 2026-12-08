#include "Game.h"
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string>

namespace tetris {

// Test fixtures let us set up specific board situations without adding
// board-editing methods to the public interface of Game.
struct GameTestAccess {
    static void clearBoard(Game& game) {
        for (int y = 0; y < BoardTotalHeight; y++) {
            for (int x = 0; x < BoardWidth; x++) {
                game.grid_[y][x] = PieceType::Empty;
            }
        }
    }

    static void setCell(Game& game, int x, int y, PieceType type) {
        game.grid_[y][x] = type;
    }

    static void setPiece(Game& game, PieceType type, int rotation, int x, int y) {
        game.activePiece_ = ActivePiece{type, rotation, GridPos{x, y}};
        game.gravityAccumulator_ = 0.0;
        game.lockAccumulator_ = 0.0;
        game.lockResets_ = 0;
    }

    static void setLines(Game& game, int lines) {
        game.linesCleared_ = lines;
        game.level_ = lines / LinesPerLevel;
    }
};

} // namespace tetris

using namespace tetris;

void expect(bool condition, const std::string& message) {
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int countBlocks(const Game& game) {
    int count = 0;
    for (int y = 0; y < BoardTotalHeight; y++) {
        for (int x = 0; x < BoardWidth; x++) {
            if (game.getGrid()[y][x] != PieceType::Empty) count++;
        }
    }
    return count;
}

void testReset() {
    Game game;
    expect(game.getState() == GameState::Menu, "New game starts at menu");
    expect(countBlocks(game) == 0, "New board empty");
    expect(game.getNextQueue().size() == NextQueueSize, "Queue has five pieces");
    expect(!game.getHeldPiece().has_value(), "Hold initially empty");
    game.setState(GameState::Playing);
    game.hold();
    game.hardDrop();
    game.reset();
    expect(countBlocks(game) == 0, "Reset clears all cells");
    expect(game.getScore() == 0 && game.getLevel() == 0 && game.getLinesCleared() == 0,
           "Reset clears progression");
    expect(!game.getHeldPiece().has_value() && !game.isGameOver(), "Reset clears flags");
    expect(game.getActivePiece().rotationState == 0, "Spawn rotation reset");
    expect(game.getNextQueue().size() == NextQueueSize, "Reset refills queue");
    expect(game.getState() == GameState::Playing, "Reset preserves application state");
}

void testShapes() {
    for (int type = 1; type < static_cast<int>(PieceType::Count); type++) {
        PieceType piece = static_cast<PieceType>(type);
        for (int r = 0; r < 4; r++) {
            const RotationShape& shape = getShape(piece, r);
            for (int i = 0; i < 4; i++) {
                expect(shape[i].x >= 0 && shape[i].x < 4 && shape[i].y >= 0 && shape[i].y < 4,
                       "Cell inside rotation box");
                for (int j = i + 1; j < 4; j++) {
                    expect(shape[i] != shape[j], "Four distinct cells");
                }
                // The next rotation must contain the clockwise-rotated cell.
                GridPos rotated = shape[i];
                if (piece == PieceType::I) rotated = GridPos{3 - shape[i].y, shape[i].x};
                else if (piece != PieceType::O) rotated = GridPos{2 - shape[i].y, shape[i].x};
                const RotationShape& next = getShape(piece, (r + 1) % 4);
                bool found = false;
                for (int j = 0; j < 4; j++) {
                    if (next[j] == rotated) found = true;
                }
                expect(found, "Rotation geometry is consistent");
            }
        }
    }
}

void testMovement() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::T, 0, 3, 5);
    for (int i = 0; i < 20; i++) game.moveLeft();
    expect(game.getActivePiece().position.x == 0, "Left wall blocks movement");
    for (int i = 0; i < 20; i++) game.moveRight();
    expect(game.getActivePiece().position.x == 7, "Right wall blocks movement");
    GameTestAccess::setCell(game, 6, 6, PieceType::J);
    game.moveLeft();
    expect(game.getActivePiece().position.x == 7, "Locked cell blocks movement");
    expect(countBlocks(game) == 1, "Moving does not write to board");
}

void testRotations() {
    Game game;
    game.setState(GameState::Playing);
    for (int type = 1; type < static_cast<int>(PieceType::Count); type++) {
        GameTestAccess::setPiece(game, static_cast<PieceType>(type), 0, 3, 5);
        for (int r = 1; r <= 4; r++) {
            game.rotateCW();
            expect(game.getActivePiece().rotationState == r % 4, "CW rotation");
            expect(game.getActivePiece().position == GridPos{3,5}, "No kick in open space");
        }
        game.rotateCCW();
        expect(game.getActivePiece().rotationState == 3, "CCW wraps around");
    }
}

void testWallKicks() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::T, 1, -1, 5);
    game.rotateCCW();
    expect(game.getActivePiece().rotationState == 0 && game.getActivePiece().position.x == 0,
           "T kicks right from left wall");
    GameTestAccess::setPiece(game, PieceType::I, 1, -2, 5);
    game.rotateCCW();
    expect(game.getActivePiece().rotationState == 0 && game.getActivePiece().position.x == 0,
           "I uses two-cell kick");
    GameTestAccess::setPiece(game, PieceType::T, 0, 3, BoardTotalHeight - 2);
    game.rotateCW();
    expect(game.getActivePiece().rotationState == 1 &&
           game.getActivePiece().position == GridPos{2,BoardTotalHeight-3}, "T floor kick");
}

void testBlockedRotation() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::T, 0, 3, 5);
    // Fill the area around the active piece, leaving its four cells free.
    for (int y = 2; y < 11; y++) {
        for (int x = 0; x < BoardWidth; x++) {
            GameTestAccess::setCell(game, x, y, PieceType::J);
        }
    }
    for (GridPos offset : getShape(PieceType::T, 0)) {
        GameTestAccess::setCell(game, 3 + offset.x, 5 + offset.y, PieceType::Empty);
    }
    game.rotateCW();
    expect(game.getActivePiece().rotationState == 0 && game.getActivePiece().position == GridPos{3,5},
           "Rotation fails when all kicks blocked");
}

void testDropsAndGhost() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::O, 0, 3, 4);
    GameTestAccess::setCell(game, 4, 17, PieceType::J);
    GridPos ghost = game.getGhostPosition();
    expect(ghost == GridPos{3,15}, "Ghost stops above stack");
    expect(countBlocks(game) == 1 && game.getActivePiece().position.y == 4, "Ghost does not mutate game");
    game.softDrop();
    expect(game.getActivePiece().position.y == 5 && game.getScore() == 1, "Soft drop scores one");
    PieceType next = game.getNextQueue().front();
    game.hardDrop();
    expect(game.getScore() == 21, "Hard drop scores two per cell");
    expect(countBlocks(game) == 5, "Hard drop locks four cells");
    expect(game.getGrid()[15][4] == PieceType::O && game.getGrid()[16][5] == PieceType::O,
           "Hard drop lands at ghost");
    expect(game.getActivePiece().type == next, "Hard drop spawns queue front");
}

void testBag() {
    Game game;
    game.setState(GameState::Playing);
    for (int bag = 0; bag < 10; bag++) {
        int counts[8] = {};
        for (int i = 0; i < 7; i++) {
            PieceType type = game.getActivePiece().type;
            expect(type != PieceType::Empty && type != PieceType::Count, "Valid bag piece");
            counts[static_cast<int>(type)]++;
            PieceType next = game.getNextQueue().front();
            game.hardDrop();
            expect(game.getActivePiece().type == next, "Queue order preserved");
            expect(game.getNextQueue().size() == NextQueueSize, "Queue size maintained");
            GameTestAccess::clearBoard(game);
        }
        for (int i = 1; i <= 7; i++) expect(counts[i] == 1, "Each bag contains all seven once");
    }
}

void testHold() {
    Game game;
    game.setState(GameState::Playing);
    PieceType first = game.getActivePiece().type;
    PieceType next = game.getNextQueue().front();
    game.rotateCW();
    game.hold();
    expect(game.getHeldPiece() == first && game.getActivePiece().type == next, "First hold pulls queue");
    expect(game.getActivePiece().rotationState == 0, "First hold resets rotation");
    std::vector<PieceType> queue = game.getNextQueue();
    game.hold();
    expect(game.getHeldPiece() == first && game.getNextQueue() == queue, "Second hold ignored");
    game.hardDrop();
    PieceType current = game.getActivePiece().type;
    queue = game.getNextQueue();
    game.rotateCW();
    game.softDrop();
    game.hold();
    expect(game.getHeldPiece() == current && game.getActivePiece().type == first, "Hold swaps after lock");
    expect(game.getNextQueue() == queue, "Swap does not consume queue");
    expect(game.getActivePiece().rotationState == 0 && game.getActivePiece().position == GridPos{3,0},
           "Held piece respawns normally");
}

void testLineClears() {
    int points[5] = {0,100,300,500,800};
    for (int rows = 1; rows <= 4; rows++) {
        Game game;
        game.setState(GameState::Playing);
        for (int y = BoardTotalHeight - rows; y < BoardTotalHeight; y++) {
            for (int x = 0; x < BoardWidth; x++) {
                if (x != 4) GameTestAccess::setCell(game, x, y, PieceType::J);
            }
        }
        // A marker above the cleared rows should fall exactly 'rows' spaces.
        GameTestAccess::setCell(game, 0, 5, PieceType::L);
        GameTestAccess::setPiece(game, PieceType::I, 1, 2, BoardTotalHeight - 4);
        game.hardDrop();
        expect(game.getLinesCleared() == rows, "Correct number of rows cleared");
        expect(game.getScore() == points[rows], "Correct line-clear score");
        expect(countBlocks(game) == 5 - rows, "Only non-cleared cells remain");
        expect(game.getGrid()[5 + rows][0] == PieceType::L, "Rows above shift down");
    }
}

void testSeparatedLines() {
    Game game;
    game.setState(GameState::Playing);
    for (int x = 0; x < BoardWidth; x++) {
        if (x != 4) {
            GameTestAccess::setCell(game, x, 19, PieceType::T);
            GameTestAccess::setCell(game, x, 21, PieceType::T);
        }
    }
    GameTestAccess::setCell(game, 0, 20, PieceType::L);
    GameTestAccess::setPiece(game, PieceType::I, 1, 2, 18);
    game.hardDrop();
    expect(game.getLinesCleared() == 2 && game.getScore() == 300, "Separated lines clear together");
    expect(game.getGrid()[21][0] == PieceType::L, "Row between completed lines shifts once");
    expect(countBlocks(game) == 3, "Other blocks preserved");
}

void testLevelsAndGravity() {
    Game game;
    game.setState(GameState::Playing);
    game.tick(0.9);
    expect(game.getActivePiece().position.y == 0, "Level 0 waits one second");
    game.tick(0.1);
    expect(game.getActivePiece().position.y == 1 && game.getScore() == 0, "Gravity moves without scoring");
    GameTestAccess::setLines(game, 9);
    for (int x = 0; x < BoardWidth; x++) {
        if (x < 3 || x > 6) GameTestAccess::setCell(game, x, 21, PieceType::L);
    }
    GameTestAccess::setPiece(game, PieceType::I, 0, 3, 20);
    game.hardDrop();
    expect(game.getLinesCleared() == 10 && game.getLevel() == 1 && game.getScore() == 100,
           "Tenth line levels up after scoring");
    game.tick(0.6);
    expect(game.getActivePiece().position.y == 0, "Level 1 waits 0.7 seconds");
    game.tick(0.1);
    expect(game.getActivePiece().position.y == 1, "Level 1 gravity faster");
    for (int x = 0; x < BoardWidth; x++) {
        if (x < 3 || x > 6) GameTestAccess::setCell(game, x, 21, PieceType::L);
    }
    GameTestAccess::setPiece(game, PieceType::I, 0, 3, 20);
    game.hardDrop();
    expect(game.getScore() == 300, "Level 1 line clear scores twice as much");
}

// ---------------------------------------------------------------------------
// Added by Person C: gravity curve, T-spins and back-to-back.
// ---------------------------------------------------------------------------

// Counts how many seconds of ticks it takes for gravity to move the piece
// one row, measured to the nearest 1/60 s.
double secondsPerRow(int lines) {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setLines(game, lines);
    GameTestAccess::setPiece(game, PieceType::O, 0, 3, 0);
    int ticks = 0;
    while (game.getActivePiece().position.y == 0 && ticks < 120) {
        game.tick(1.0 / 60.0);
        ticks++;
    }
    return ticks / 60.0;
}

void testGravityCurve() {
    expect(std::abs(secondsPerRow(0) - 1.0) < 0.02, "Level 0: one row per second");
    expect(std::abs(secondsPerRow(10) - 0.7) < 0.02, "Level 1: 30% faster");
    expect(std::abs(secondsPerRow(20) - 0.49) < 0.02, "Level 2: 30% faster again");
    expect(secondsPerRow(30) < secondsPerRow(20), "Every level is faster");
    expect(std::abs(secondsPerRow(200) - 0.05) < 0.02, "Speed is capped at 20 rows per second");
}

// The classic T-spin double slot at the bottom of the board:
//
//   row 19:  . . . X . . . . . .     X = the overhang that makes the 3rd corner
//   row 20:  X X X . . . X X X X
//   row 21:  X X X X . X X X X X
//
// The T is placed pointing right (rotation 1) above the gap and rotated
// clockwise so it points down into the slot.
void buildTSpinSlot(Game& game, bool overhang, bool rowsFull) {
    GameTestAccess::clearBoard(game);
    for (int x = 0; x < BoardWidth; x++) {
        if (x != 4) GameTestAccess::setCell(game, x, 21, PieceType::J);
        if (x < 3 || x > 5) GameTestAccess::setCell(game, x, 20, PieceType::J);
    }
    if (overhang) GameTestAccess::setCell(game, 3, 19, PieceType::L);
    if (!rowsFull) {
        GameTestAccess::setCell(game, 9, 20, PieceType::Empty);
        GameTestAccess::setCell(game, 9, 21, PieceType::Empty);
    }
    GameTestAccess::setPiece(game, PieceType::T, 1, 3, 19);
}

void testTSpins() {
    {
        Game game;
        game.setState(GameState::Playing);
        buildTSpinSlot(game, true, true);
        game.rotateCW();
        expect(game.getActivePiece().rotationState == 2, "T rotates into the slot");
        game.hardDrop();
        expect(game.getLinesCleared() == 2, "T-spin double clears two rows");
        expect(game.getScore() == 1200, "T-spin double scores 1200");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        buildTSpinSlot(game, true, false);
        game.rotateCW();
        game.hardDrop();
        expect(game.getLinesCleared() == 0 && game.getScore() == 400,
               "T-spin with no lines scores 400");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        buildTSpinSlot(game, false, true); // only 2 corners filled
        game.rotateCW();
        game.hardDrop();
        expect(game.getLinesCleared() == 2 && game.getScore() == 300,
               "Without a third corner it is an ordinary double");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        buildTSpinSlot(game, true, true);
        GameTestAccess::setPiece(game, PieceType::T, 2, 3, 19); // placed, not rotated
        game.hardDrop();
        expect(game.getLinesCleared() == 2 && game.getScore() == 300,
               "A T that did not rotate in is an ordinary double");
    }
}

// Four nearly full rows at the bottom and a vertical I to finish them.
void setUpTetris(Game& game) {
    for (int y = BoardTotalHeight - 4; y < BoardTotalHeight; y++) {
        for (int x = 0; x < BoardWidth; x++) {
            GameTestAccess::setCell(game, x, y, x == 4 ? PieceType::Empty : PieceType::J);
        }
    }
    GameTestAccess::setPiece(game, PieceType::I, 1, 2, BoardTotalHeight - 4);
}

// One nearly full bottom row and a vertical I that fills its gap.
void setUpSingle(Game& game) {
    GameTestAccess::clearBoard(game);
    for (int x = 0; x < BoardWidth; x++) {
        if (x != 4) GameTestAccess::setCell(game, x, 21, PieceType::J);
    }
    GameTestAccess::setPiece(game, PieceType::I, 1, 2, BoardTotalHeight - 4);
}

void testBackToBack() {
    {
        Game game;
        game.setState(GameState::Playing);
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 800, "First Tetris scores 800");
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 800 + 1200, "Back-to-back Tetris scores 1.5x");
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 800 + 1200 + 1200, "The chain keeps going");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        setUpTetris(game);
        game.hardDrop();
        setUpSingle(game);
        game.hardDrop();
        expect(game.getScore() == 800 + 100, "A single scores normally");
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 800 + 100 + 800, "A single breaks the chain");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        buildTSpinSlot(game, true, true);
        game.rotateCW();
        game.hardDrop();
        expect(game.getScore() == 1200, "T-spin double");
        GameTestAccess::clearBoard(game);
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 1200 + 1200, "T-spin then Tetris is back-to-back");
    }
    {
        Game game;
        game.setState(GameState::Playing);
        setUpTetris(game);
        game.hardDrop();
        game.reset();
        game.setState(GameState::Playing);
        setUpTetris(game);
        game.hardDrop();
        expect(game.getScore() == 800, "A new game starts without a chain");
    }
}

void testLockDelay() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::O, 0, 3, 20);
    game.softDrop();
    expect(game.getScore() == 0 && countBlocks(game) == 0, "Blocked soft drop does not score or instantly lock");
    game.tick(0.4);
    expect(countBlocks(game) == 0, "Lock delay lets player move");
    game.moveLeft();
    game.tick(0.4);
    expect(countBlocks(game) == 0, "Ground movement resets delay");
    game.tick(0.1);
    expect(countBlocks(game) == 4, "Grounded piece locks after delay");
}

void testLockResetLimit() {
    Game game;
    game.setState(GameState::Playing);
    GameTestAccess::setPiece(game, PieceType::O, 0, 3, 20);
    for (int i = 0; i < 16; i++) {
        game.tick(0.25);
        if (i % 2 == 0) game.moveLeft();
        else game.moveRight();
        expect(countBlocks(game) == 0, "Piece has not locked yet");
    }
    game.tick(0.25);
    expect(countBlocks(game) == 4, "Lock resets limited to 15");
}

void testGameOver() {
    Game game;
    game.setState(GameState::Playing);
    PieceType next = game.getNextQueue().front();
    GridPos offset = getShape(next, 0)[0];
    GameTestAccess::setCell(game, 3 + offset.x, offset.y, PieceType::L);
    GameTestAccess::setPiece(game, PieceType::O, 0, 3, 20);
    game.hardDrop();
    expect(game.isGameOver() && game.getState() == GameState::GameOver, "Spawn collision ends game");
    int score = game.getScore();
    game.hardDrop();
    game.tick(10);
    expect(game.getScore() == score && countBlocks(game) == 5, "No changes after game over");
    game.reset();
    game.setState(GameState::Playing);
    expect(!game.isGameOver() && countBlocks(game) == 0, "Restart clears game over");
}

void testInactiveStates() {
    Game game;
    for (GameState state : {GameState::Menu, GameState::Paused, GameState::GameOver}) {
        game.setState(state);
        ActivePiece before = game.getActivePiece();
        game.moveLeft();
        game.moveRight();
        game.rotateCW();
        game.rotateCCW();
        game.hold();
        game.softDrop();
        game.hardDrop();
        game.tick(10);
        expect(game.getActivePiece().position == before.position &&
               game.getActivePiece().type == before.type &&
               game.getActivePiece().rotationState == before.rotationState, "Inactive state freezes piece");
        expect(countBlocks(game) == 0 && game.getScore() == 0 && !game.getHeldPiece().has_value(),
               "Inactive state freezes board and score");
    }
}

void testPlaySequence() {
    Game game;
    game.setState(GameState::Playing);
    for (int turn = 0; turn < 200 && !game.isGameOver(); turn++) {
        if (turn % 3 == 0) game.hold();
        for (int r = 0; r < turn % 4; r++) game.rotateCW();
        for (int x = 0; x < turn % 6; x++) game.moveLeft();
        for (int x = 0; x < turn % 4; x++) game.moveRight();
        game.tick(0.1);
        game.hardDrop();
        expect(game.getNextQueue().size() == NextQueueSize, "Queue remains full during play");
        expect(game.getScore() >= 0, "Score stays nonnegative");
    }
    expect(game.isGameOver(), "Stack eventually reaches spawn");
}

int main() {
    struct Test {
        const char* name;
        void (*run)();
    };
    Test tests[] = {
        {"Reset and initial state", testReset},
        {"All 28 shape rotations", testShapes},
        {"Movement and collision", testMovement},
        {"CW and CCW rotations", testRotations},
        {"SRS wall and floor kicks", testWallKicks},
        {"Blocked rotation", testBlockedRotation},
        {"Drops, scoring and ghost", testDropsAndGhost},
        {"Seven-bag and next queue", testBag},
        {"Hold and swap", testHold},
        {"One through four line clears", testLineClears},
        {"Separated line clears", testSeparatedLines},
        {"Levels and gravity", testLevelsAndGravity},
        {"Gravity curve (Person C)", testGravityCurve},
        {"T-spins (Person C)", testTSpins},
        {"Back-to-back bonus (Person C)", testBackToBack},
        {"Lock delay", testLockDelay},
        {"Lock reset limit", testLockResetLimit},
        {"Game over and restart", testGameOver},
        {"Inactive states", testInactiveStates},
        {"Play sequence", testPlaySequence}
    };
    int passed = 0;
    int total = 0;
    for (const Test& test : tests) {
        total++;
        try {
            test.run();
            std::cout << "PASS: " << test.name << '\n';
            passed++;
        } catch (const std::exception& error) {
            std::cout << "FAIL: " << test.name << " - " << error.what() << '\n';
        }
    }
    std::cout << passed << '/' << total << " tests passed\n";
    if (passed != total) return 1;
    return 0;
}
