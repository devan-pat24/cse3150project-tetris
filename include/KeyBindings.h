// KeyBindings.h
// Which key runs which GameCommand, and how the key repeats while held.
// The defaults match the controls table in README.md, which Person B's
// renderer also shows on the menu. If you change a default here, update both.
//
// P and Esc are not in this table: they always pause (see PlayingState).
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#ifndef TETRIS_KEY_BINDINGS_H
#define TETRIS_KEY_BINDINGS_H

#include <memory>
#include <unordered_map>

#include "GameCommand.h"

namespace tetris {

// What happens while a key stays held down.
enum class RepeatMode {
    Once,       // runs on press only (rotate, hard drop, hold)
    AutoShift,  // DAS/ARR: runs on press, waits, then repeats (left/right)
    Continuous  // runs on press, then repeats at a steady rate (soft drop)
};

struct KeyBinding {
    // shared_ptr: one command object can serve several keys (Up and X both
    // rotate clockwise).
    std::shared_ptr<GameCommand> command;
    RepeatMode repeat = RepeatMode::Once;
};

class KeyBindings {
public:
    // The default layout from README.md.
    static KeyBindings defaults();

    // Binds (or rebinds) an Allegro keycode, e.g. ALLEGRO_KEY_LEFT.
    void bind(int keycode, std::shared_ptr<GameCommand> command, RepeatMode repeat);
    void unbind(int keycode);

    // The binding for a key, or nullptr if the key is unbound.
    const KeyBinding* find(int keycode) const;

private:
    std::unordered_map<int, KeyBinding> bindings_;
};

} // namespace tetris

#endif // TETRIS_KEY_BINDINGS_H
