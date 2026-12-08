// GameEvents.h
// Works out what just happened in the game (a move, a lock, a line clear,
// ...) so the audio can react. Game does not report events itself, so this
// compares a snapshot of it with the snapshot from the previous update, the
// same approach Person B's renderer uses for its effects.
//
// Plain C++ with no Allegro: tests build snapshots by hand.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#ifndef TETRIS_GAME_EVENTS_H
#define TETRIS_GAME_EVENTS_H

#include <optional>
#include <vector>

#include "Game.h"

namespace tetris {

enum class GameEvent {
    Moved,      // the active piece moved sideways
    Rotated,    // the active piece rotated
    Held,       // the hold slot changed
    Locked,     // a piece locked without clearing a line
    LineClear,  // 1 to 3 lines cleared
    FourLines,  // 4 lines cleared at once
    LevelUp
};

// The parts of a Game the detector compares.
struct GameSnapshot {
    BoardGrid grid{};
    PieceType pieceType = PieceType::Empty;
    int rotation = 0;
    int x = 0;
    std::optional<PieceType> held;
    int score = 0;
    int level = 0;
    int lines = 0;
    bool gameOver = false;

    static GameSnapshot of(const Game& game);
};

class GameEventDetector {
public:
    // Remembers `now` without reporting anything. Call when a new game starts.
    void reset(const GameSnapshot& now);

    // Events between the last snapshot and `now`, in the order sounds
    // should play. The first call only records `now`.
    std::vector<GameEvent> update(const GameSnapshot& now);

private:
    std::optional<GameSnapshot> previous_;
};

} // namespace tetris

#endif // TETRIS_GAME_EVENTS_H
