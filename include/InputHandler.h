// InputHandler.h
// Turns key presses and releases into GameCommands, including the timing
// for held keys:
//
//   DAS (delayed auto shift): after pressing left/right, the piece moves
//       once, then waits autoShiftDelay seconds before sliding.
//   ARR (auto repeat rate): once sliding, it moves again every
//       autoRepeatRate seconds until the key is released.
//
// If left and right are both held, the one pressed most recently wins.
// Releasing it hands control back to the other with a fresh DAS delay.
//
// Time comes in through update(), driven by the fixed-timestep loop, so the
// handler has no clock of its own and can be tested with exact time steps.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#ifndef TETRIS_INPUT_HANDLER_H
#define TETRIS_INPUT_HANDLER_H

#include <vector>

#include "KeyBindings.h"

namespace tetris {

class Game;

// Held-key timing, in seconds. Tune these for game feel.
struct InputTiming {
    double autoShiftDelay = 0.170; // DAS: about 10 frames at 60 Hz
    double autoRepeatRate = 0.050; // ARR: 20 cells per second
    double softDropRepeat = 0.050; // soft drop: 20 rows per second
};

class InputHandler {
public:
    explicit InputHandler(InputTiming timing = InputTiming{});

    // Runs the key's command once and starts tracking it if it repeats.
    // Returns false if the key is not bound to anything.
    bool keyDown(int keycode, const KeyBindings& bindings, Game& game);

    // Stops tracking a held key.
    void keyUp(int keycode);

    // Advances held-key timers by one tick and runs any repeats that are due.
    void update(double deltaSeconds, Game& game);

    // Forgets every held key (e.g. when the window loses focus).
    void releaseAll();

private:
    struct HeldKey {
        int keycode = 0;
        KeyBinding binding;
        double timer = 0.0;     // time since the last move (or since press)
        bool repeating = false; // AutoShift only: DAS delay has passed
    };

    bool isHeld(int keycode) const;

    // The AutoShift key that currently controls sliding: the newest one.
    HeldKey* activeAutoShift();

    // Runs the key's command once for every full interval in its timer.
    static void runRepeats(HeldKey& key, double interval, Game& game);

    InputTiming timing_;
    std::vector<HeldKey> held_; // in press order, oldest first
};

} // namespace tetris

#endif // TETRIS_INPUT_HANDLER_H
