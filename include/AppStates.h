// AppStates.h
// The four ConcreteStates of the State pattern, plus a small factory that
// turns a GameState value into the matching state object.
//
// Keys follow the controls table in README.md, which Person B's renderer
// also shows on the menu and the pause and game-over screens.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#ifndef TETRIS_APP_STATES_H
#define TETRIS_APP_STATES_H

#include <memory>

#include "AppState.h"

namespace tetris {

// Title screen. Enter starts a new game.
class MenuState final : public AppState {
public:
    GameState id() const override { return GameState::Menu; }
    void onKeyDown(StateContext& ctx, int keycode) override;
};

// A game in progress. Advances the game every tick; P or Esc pauses.
// Movement keys are added in step 2 (input with DAS/ARR).
class PlayingState final : public AppState {
public:
    GameState id() const override { return GameState::Playing; }
    void onKeyDown(StateContext& ctx, int keycode) override;
    void onTick(StateContext& ctx, double deltaSeconds) override;

private:
    // Moves to GameOver once the game has topped out.
    static void checkGameOver(StateContext& ctx);
};

// Game frozen. P or Esc resumes.
class PausedState final : public AppState {
public:
    GameState id() const override { return GameState::Paused; }
    void onKeyDown(StateContext& ctx, int keycode) override;
};

// The stack topped out. Enter starts a new game.
// (Saving the high score is added in step 3.)
class GameOverState final : public AppState {
public:
    GameState id() const override { return GameState::GameOver; }
    void onKeyDown(StateContext& ctx, int keycode) override;
};

// Creates the state object for a GameState value. This is the only place
// that lists every concrete state, so adding a state means changing here
// and nowhere else.
std::unique_ptr<AppState> makeState(GameState id);

} // namespace tetris

#endif // TETRIS_APP_STATES_H
