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
#include "InputHandler.h"

namespace tetris {

// Title screen. Enter starts a new game.
class MenuState final : public AppState {
public:
    GameState id() const override { return GameState::Menu; }
    void onKeyDown(StateContext& ctx, int keycode) override;
};

// A game in progress. Game keys go through the InputHandler; P or Esc
// pauses, and so does switching to another window.
class PlayingState final : public AppState {
public:
    GameState id() const override { return GameState::Playing; }
    void onKeyDown(StateContext& ctx, int keycode) override;
    void onKeyUp(StateContext& ctx, int keycode) override;
    void onFocusLost(StateContext& ctx) override;
    void onTick(StateContext& ctx, double deltaSeconds) override;

private:
    // Moves to GameOver once the game has topped out.
    static void checkGameOver(StateContext& ctx);

    // Held keys belong to this state: leaving Playing (pausing) drops them,
    // so nothing keeps sliding after the game resumes.
    InputHandler input_;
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
