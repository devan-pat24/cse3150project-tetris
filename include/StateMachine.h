// StateMachine.h
// The Context of the State pattern. Holds the current AppState, forwards
// key presses and ticks to it, and performs the state switches it asks for.
//
// Has no window or event-loop code, so it can be tested without opening a
// display (see tests/state_machine_tests.cpp).
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#ifndef TETRIS_STATE_MACHINE_H
#define TETRIS_STATE_MACHINE_H

#include <memory>
#include <optional>
#include <vector>

#include "AppState.h"
#include "GameState.h"
#include "KeyBindings.h"
#include "StateObserver.h"

namespace tetris {

class Game;

class StateMachine final : public StateContext {
public:
    // Starts in `initial` and keeps game.getState() in step with it.
    // Uses the default key layout from README.md.
    explicit StateMachine(Game& game, GameState initial = GameState::Menu);

    // Called by the main loop.
    void handleKeyDown(int keycode);
    void handleKeyUp(int keycode);
    void handleFocusLost();
    void tick(double deltaSeconds);

    GameState currentState() const;
    const AppState& current() const;
    bool quitRequested() const;

    // Observer pattern: `observer` is told about every state change from
    // now on. Not owned: it must outlive this machine or be removed first.
    void addObserver(StateObserver& observer);
    void removeObserver(StateObserver& observer);

    // StateContext
    Game& game() override;
    const KeyBindings& keyBindings() const override;
    void requestState(GameState next) override;
    void requestQuit() override;

private:
    // Performs any switch requested during the last handler call.
    void applyPendingTransition();

    Game& game_;
    KeyBindings keyBindings_ = KeyBindings::defaults();
    std::unique_ptr<AppState> current_;
    std::optional<GameState> pending_;
    bool quit_ = false;
    std::vector<StateObserver*> observers_; // non-owning
};

} // namespace tetris

#endif // TETRIS_STATE_MACHINE_H
