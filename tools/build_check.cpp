// build_check.cpp
// Build/toolchain sanity check, not part of the game.
// Confirms that the compiler, Allegro and every addon the project uses are
// installed, link correctly and initialise on this machine, and that
// tetris_core (Game.cpp) links. It opens no window.
//
// Run after setting up a new computer:  ./build/build_check
// Exit code 0 means the machine is ready to build the game.
//
// AI-ASSISTANCE NOTE: Written with AI assistance as build infrastructure only.

#include <cstdint>
#include <cstdio>

#include <allegro5/allegro.h>
#include <allegro5/allegro_acodec.h>
#include <allegro5/allegro_audio.h>
#include <allegro5/allegro_font.h>
#include <allegro5/allegro_image.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>

#include "Game.h"

namespace {

int failures = 0;

void check(const char* what, bool ok, bool required = true) {
    const char* status = ok ? "ok" : (required ? "FAILED" : "unavailable (optional)");
    std::printf("  %-28s %s\n", what, status);
    if (!ok && required) {
        ++failures;
    }
}

} // namespace

// main must take (argc, argv): on macOS Allegro renames main to an extern "C"
// _al_mangled_main(int, char**), and a parameterless main() would not match it.
int main(int /*argc*/, char** /*argv*/) {
    const std::uint32_t v = al_get_allegro_version();
    std::printf("Allegro %u.%u.%u\n",
                static_cast<unsigned>(v >> 24),
                static_cast<unsigned>((v >> 16) & 0xFF),
                static_cast<unsigned>((v >> 8) & 0xFF));

    check("al_init", al_init());
    check("keyboard", al_install_keyboard());
    check("primitives addon", al_init_primitives_addon());
    check("font addon", al_init_font_addon());
    check("ttf addon", al_init_ttf_addon());
    check("image addon", al_init_image_addon());

    // Audio can fail on machines with no sound device (e.g. some CI
    // runners), so it is reported but does not fail the check.
    check("audio", al_install_audio(), false);
    check("audio codecs", al_init_acodec_addon(), false);

    // Proves tetris_core links and the shared headers compile together.
    tetris::Game game;
    check("tetris_core (Game)", game.getState() == tetris::GameState::Menu);

    if (failures == 0) {
        std::printf("Build check passed.\n");
        return 0;
    }
    std::printf("Build check failed: %d required item(s).\n", failures);
    return 1;
}
