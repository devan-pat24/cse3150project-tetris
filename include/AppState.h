// AppState.h
// State pattern (GoF, behavioral): the abstract State and the interface a
// state uses to talk to its Context.
//
//   Context        -> StateMachine (implements StateContext)
//   State          -> AppState (this file)
//   ConcreteStates -> MenuState, PlayingState, PausedState, GameOverState
//
// Each screen's key handling lives in its own class instead of one big
// switch over GameState. Calls go through virtual functions, so which
// onKeyDown() runs is decided at run time (dynamic binding).
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#ifndef TETRIS_APP_STATE_H
#define TETRIS_APP_STATE_H

#include "GameState.h"

namespace tetris {

class Game;
class KeyBindings;

// What a state may do to the app around it. States depend on this
// interface, not on the concrete StateMachine ("program to an interface"),
// so they can be tested with any implementation of it.
class StateContext {
public:
    virtual ~StateContext() = default;

    virtual Game& game() = 0;

    // Which key runs which game command. Lives outside the states so a
    // remapping survives pausing and restarting.
    virtual const KeyBindings& keyBindings() const = 0;

    // Ask to switch to another state. The switch happens after the current
    // handler returns, so a state never destroys itself mid-call.
    virtual void requestState(GameState next) = 0;

    // Ask the main loop to exit.
    virtual void requestQuit() = 0;
};

// One application state (one screen). Abstract: every concrete state must
// override the pure virtual functions.
class AppState {
public:
    AppState() = default;
    virtual ~AppState() = default;

    // States are used through base-class pointers; copying one would slice it.
    AppState(const AppState&) = delete;
    AppState& operator=(const AppState&) = delete;

    // Which GameState this object represents. Kept in Game so Person B's
    // renderer can tell which screen to draw.
    virtual GameState id() const = 0;

    // Called once, right after the machine switches to this state.
    virtual void onEnter(StateContext& /*ctx*/) {}

    // Called for every key press (Allegro keycode, e.g. ALLEGRO_KEY_ENTER).
    virtual void onKeyDown(StateContext& ctx, int keycode) = 0;

    // Called for every key release.
    virtual void onKeyUp(StateContext& /*ctx*/, int /*keycode*/) {}

    // Called when the window loses keyboard focus. Key releases that happen
    // while another window has focus never arrive.
    virtual void onFocusLost(StateContext& /*ctx*/) {}

    // Called once per fixed timestep (1 / TickRateHz seconds).
    virtual void onTick(StateContext& /*ctx*/, double /*deltaSeconds*/) {}
};

} // namespace tetris

#endif // TETRIS_APP_STATE_H
