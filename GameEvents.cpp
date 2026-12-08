// GameEvents.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 4: audio).
// Reviewed by the team.

#include "GameEvents.h"

namespace tetris {

GameSnapshot GameSnapshot::of(const Game& game) {
    GameSnapshot s;
    s.grid = game.getGrid();
    const ActivePiece& piece = game.getActivePiece();
    s.pieceType = piece.type;
    s.rotation = piece.rotationState;
    s.x = piece.position.x;
    s.held = game.getHeldPiece();
    s.score = game.getScore();
    s.level = game.getLevel();
    s.lines = game.getLinesCleared();
    s.gameOver = game.isGameOver();
    return s;
}

void GameEventDetector::reset(const GameSnapshot& now) {
    previous_ = now;
}

std::vector<GameEvent> GameEventDetector::update(const GameSnapshot& now) {
    std::vector<GameEvent> events;
    if (!previous_) {
        previous_ = now;
        return events;
    }
    const GameSnapshot& prev = *previous_;

    // A restart (score or lines went down, or game over was cleared) is not
    // a gameplay event: just start comparing from here.
    const bool restarted = now.score < prev.score || now.lines < prev.lines ||
                           (prev.gameOver && !now.gameOver);
    if (restarted) {
        previous_ = now;
        return events;
    }

    const int linesCleared = now.lines - prev.lines;
    const bool locked = linesCleared > 0 || now.grid != prev.grid;
    const bool held = now.held != prev.held;

    if (linesCleared >= 4) {
        events.push_back(GameEvent::FourLines);
    } else if (linesCleared > 0) {
        events.push_back(GameEvent::LineClear);
    } else if (locked) {
        events.push_back(GameEvent::Locked);
    }

    if (now.level > prev.level) {
        events.push_back(GameEvent::LevelUp);
    }

    if (held) {
        events.push_back(GameEvent::Held);
    }

    // After a lock or a hold a different piece is active, so its position
    // and rotation can't be compared with the old piece's.
    if (!locked && !held && now.pieceType == prev.pieceType) {
        if (now.rotation != prev.rotation) {
            events.push_back(GameEvent::Rotated); // a wall kick may also shift x
        } else if (now.x != prev.x) {
            events.push_back(GameEvent::Moved);
        }
    }

    previous_ = now;
    return events;
}

} // namespace tetris
