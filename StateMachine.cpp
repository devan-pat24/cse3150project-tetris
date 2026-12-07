// StateMachine.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#include "StateMachine.h"

#include "AppStates.h"
#include "Game.h"

namespace tetris {

StateMachine::StateMachine(Game& game, GameState initial)
    : game_(game), current_(makeState(initial)) {
    game_.setState(initial);
    current_->onEnter(*this);
    applyPendingTransition();
}

void StateMachine::handleKeyDown(int keycode) {
    current_->onKeyDown(*this, keycode); // dynamic binding picks the state
    applyPendingTransition();
}

void StateMachine::handleKeyUp(int keycode) {
    current_->onKeyUp(*this, keycode);
    applyPendingTransition();
}

void StateMachine::handleFocusLost() {
    current_->onFocusLost(*this);
    applyPendingTransition();
}

void StateMachine::tick(double deltaSeconds) {
    current_->onTick(*this, deltaSeconds);
    applyPendingTransition();
}

GameState StateMachine::currentState() const {
    return current_->id();
}

const AppState& StateMachine::current() const {
    return *current_;
}

bool StateMachine::quitRequested() const {
    return quit_;
}

Game& StateMachine::game() {
    return game_;
}

const KeyBindings& StateMachine::keyBindings() const {
    return keyBindings_;
}

void StateMachine::requestState(GameState next) {
    pending_ = next;
}

void StateMachine::requestQuit() {
    quit_ = true;
}

void StateMachine::applyPendingTransition() {
    // A loop rather than an if: a state's onEnter() may itself ask to move on.
    while (pending_.has_value()) {
        const GameState next = *pending_;
        pending_.reset();
        if (next == current_->id()) {
            continue; // already there
        }
        // The old state is destroyed here, after its handler has returned.
        current_ = makeState(next);
        game_.setState(next);
        current_->onEnter(*this);
    }
}

} // namespace tetris
