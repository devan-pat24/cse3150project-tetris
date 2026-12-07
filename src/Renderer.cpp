// Renderer.cpp
// Person B: rendering and UI.
//
// AI-ASSISTANCE NOTE: Constructor, display() and draw() (steps 2-3) written
// with AI assistance at Person B's request.

#include "Renderer.h"

#include <stdexcept>

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>

namespace tetris {

Renderer::Renderer() {
    if (!al_init_primitives_addon()) {
        throw std::runtime_error("failed to initialise the primitives addon");
    }
    if (!al_init_font_addon()) {
        throw std::runtime_error("failed to initialise the font addon");
    }

    display_.reset(al_create_display(WindowWidthPx, WindowHeightPx));
    if (!display_) {
        throw std::runtime_error("failed to create the display");
    }
    al_set_window_title(display_.get(), "Tetris");

    font_.reset(al_create_builtin_font());
    if (!font_) {
        throw std::runtime_error("failed to create the built-in font");
    }
}

Renderer::~Renderer() = default;

ALLEGRO_DISPLAY* Renderer::display() const {
    return display_.get();
}

void Renderer::draw(const Game& /*game*/) {
    al_clear_to_color(al_map_rgb(18, 18, 28));

    al_draw_text(font_.get(), al_map_rgb(230, 230, 240),
                 WindowWidthPx / 2.0f, WindowHeightPx / 2.0f,
                 ALLEGRO_ALIGN_CENTRE, "Renderer is working - press Esc to quit");

    al_flip_display();
}

} // namespace tetris
