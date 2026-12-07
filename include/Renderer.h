// Renderer.h
// Person B's public interface: everything Person C's game loop needs from
// the rendering side. Person C only ever calls these three things:
//   - construct one Renderer after al_init()
//   - register display() with the event queue (for the close button)
//   - call draw(game) once per frame
// Everything else (RAII resource wrappers, screens, board drawing, effects)
// lives behind this interface and can change without touching C's code.
//
// AI-ASSISTANCE NOTE: Public interface, file skeleton and private members
// written with AI assistance.

#ifndef TETRIS_RENDERER_H
#define TETRIS_RENDERER_H

#include <allegro5/allegro.h>

#include "AllegroResources.h"
#include "Game.h"

namespace tetris {

class Renderer {
public:
    // Creates the window and loads fonts/images. Requires al_init() to have
    // been called first. Throws std::runtime_error if anything fails to load.
    Renderer();
    ~Renderer();

    // Owns the window, so copying makes no sense.
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Raw handle for al_register_event_source(queue,
    // al_get_display_event_source(renderer.display())). Renderer keeps
    // ownership: the caller must not destroy it.
    ALLEGRO_DISPLAY* display() const;

    // Draws one complete frame for the game's current state and flips it
    // to the screen.
    void draw(const Game& game);

private:
    // Members are destroyed in reverse declaration order: the display is
    // declared first so it is destroyed last, after everything that
    // belongs to it.
    DisplayPtr display_;
    FontPtr font_; // built-in placeholder until the real font file (step 6)
};

} // namespace tetris

#endif // TETRIS_RENDERER_H
