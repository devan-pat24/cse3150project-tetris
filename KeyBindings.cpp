// KeyBindings.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#include "KeyBindings.h"

#include <utility>

#include <allegro5/keycodes.h>

namespace tetris {

KeyBindings KeyBindings::defaults() {
    auto rotateCW = std::make_shared<RotateCWCommand>(); // shared by Up and X

    KeyBindings keys;
    keys.bind(ALLEGRO_KEY_LEFT,  std::make_shared<MoveLeftCommand>(),  RepeatMode::AutoShift);
    keys.bind(ALLEGRO_KEY_RIGHT, std::make_shared<MoveRightCommand>(), RepeatMode::AutoShift);
    keys.bind(ALLEGRO_KEY_UP,    rotateCW,                             RepeatMode::Once);
    keys.bind(ALLEGRO_KEY_X,     rotateCW,                             RepeatMode::Once);
    keys.bind(ALLEGRO_KEY_Z,     std::make_shared<RotateCCWCommand>(), RepeatMode::Once);
    keys.bind(ALLEGRO_KEY_DOWN,  std::make_shared<SoftDropCommand>(),  RepeatMode::Continuous);
    keys.bind(ALLEGRO_KEY_SPACE, std::make_shared<HardDropCommand>(),  RepeatMode::Once);
    keys.bind(ALLEGRO_KEY_C,     std::make_shared<HoldCommand>(),      RepeatMode::Once);
    return keys;
}

void KeyBindings::bind(int keycode, std::shared_ptr<GameCommand> command, RepeatMode repeat) {
    bindings_[keycode] = KeyBinding{std::move(command), repeat};
}

void KeyBindings::unbind(int keycode) {
    bindings_.erase(keycode);
}

const KeyBinding* KeyBindings::find(int keycode) const {
    const auto it = bindings_.find(keycode);
    return it == bindings_.end() ? nullptr : &it->second;
}

} // namespace tetris
