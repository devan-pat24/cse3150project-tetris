// GameState.h
// Top-level application states. Owned/consumed primarily by Person C's
// state machine, but referenced by B (which screen to draw) and A
// (e.g. to know when to stop ticking).
//
// AI-ASSISTANCE NOTE: Drafted with AI assistance per professor's approval, for
// boilerplate constants/enums only. Reviewed and adopted by the team.

#ifndef TETRIS_GAME_STATE_H
#define TETRIS_GAME_STATE_H

namespace tetris {

enum class GameState {
    Menu,
    Playing,
    Paused,
    GameOver
};

} // namespace tetris

#endif // TETRIS_GAME_STATE_H
