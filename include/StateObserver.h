// StateObserver.h
// Observer pattern (GoF, behavioral): objects that want to react when the
// app changes screen (save the high score on game over, play a sound, ...)
// implement this interface and register with the StateMachine (the
// Subject). The StateMachine only knows this interface, not what the
// observers do, so new reactions need no change to the state machine.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 3: high
// scores). Reviewed by the team.

#ifndef TETRIS_STATE_OBSERVER_H
#define TETRIS_STATE_OBSERVER_H

#include "GameState.h"

namespace tetris {

class StateObserver {
public:
    virtual ~StateObserver() = default;

    // Called after the machine has switched from `from` to `to` and the new
    // state's onEnter() has run.
    virtual void onStateChanged(GameState from, GameState to) = 0;
};

} // namespace tetris

#endif // TETRIS_STATE_OBSERVER_H
