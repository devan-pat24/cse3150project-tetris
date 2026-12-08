// InputHandler.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#include "InputHandler.h"

#include <algorithm>

#include "Constants.h"
#include "Game.h"

namespace tetris {

namespace {

// Safety cap on repeats in one update. Even an interval of 0 ("instant")
// then crosses the whole board at most once instead of looping forever.
constexpr int MaxRepeatsPerUpdate = BoardTotalHeight;

} // namespace

InputHandler::InputHandler(InputTiming timing) : timing_(timing) {}

bool InputHandler::keyDown(int keycode, const KeyBindings& bindings, Game& game) {
    const KeyBinding* binding = bindings.find(keycode);
    if (binding == nullptr || !binding->command) {
        return false;
    }
    if (isHeld(keycode)) {
        return true; // a repeated key-down without a key-up: ignore it
    }

    binding->command->execute(game); // every key acts once immediately

    if (binding->repeat != RepeatMode::Once) {
        held_.push_back(HeldKey{keycode, *binding, 0.0, false});
    }
    return true;
}

void InputHandler::keyUp(int keycode) {
    const auto it = std::find_if(held_.begin(), held_.end(),
                                 [keycode](const HeldKey& k) { return k.keycode == keycode; });
    if (it == held_.end()) {
        return;
    }

    const bool wasActiveShift = (&*it == activeAutoShift());
    held_.erase(it);

    // Hand sliding back to the other direction, if it is still held,
    // with a fresh DAS delay.
    if (wasActiveShift) {
        if (HeldKey* next = activeAutoShift()) {
            next->timer = 0.0;
            next->repeating = false;
        }
    }
}

void InputHandler::update(double deltaSeconds, Game& game) {
    if (HeldKey* shift = activeAutoShift()) {
        shift->timer += deltaSeconds;
        if (!shift->repeating && shift->timer >= timing_.autoShiftDelay) {
            shift->timer -= timing_.autoShiftDelay;
            shift->repeating = true;
            shift->binding.command->execute(game);
        }
        if (shift->repeating) {
            runRepeats(*shift, timing_.autoRepeatRate, game);
        }
    }

    for (HeldKey& key : held_) {
        if (key.binding.repeat == RepeatMode::Continuous) {
            key.timer += deltaSeconds;
            runRepeats(key, timing_.softDropRepeat, game);
        }
    }
}

void InputHandler::releaseAll() {
    held_.clear();
}

bool InputHandler::isHeld(int keycode) const {
    return std::any_of(held_.begin(), held_.end(),
                       [keycode](const HeldKey& k) { return k.keycode == keycode; });
}

InputHandler::HeldKey* InputHandler::activeAutoShift() {
    for (auto it = held_.rbegin(); it != held_.rend(); ++it) {
        if (it->binding.repeat == RepeatMode::AutoShift) {
            return &*it;
        }
    }
    return nullptr;
}

void InputHandler::runRepeats(HeldKey& key, double interval, Game& game) {
    int count = 0;
    while (key.timer >= interval && count < MaxRepeatsPerUpdate) {
        key.timer -= interval;
        key.binding.command->execute(game);
        ++count;
    }
    if (count == MaxRepeatsPerUpdate) {
        key.timer = 0.0; // hit the cap: drop the leftover time
    }
}

} // namespace tetris
