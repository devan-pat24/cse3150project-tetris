// AllegroResources.h
// Smart-pointer aliases that free each Allegro object automatically when
// they go out of scope (std::unique_ptr with a custom deleter).

#ifndef TETRIS_ALLEGRO_RESOURCES_H
#define TETRIS_ALLEGRO_RESOURCES_H

#include <memory>

#include <allegro5/allegro.h>
#include <allegro5/allegro_font.h>

namespace tetris {

struct DisplayCloser {
    void operator()(ALLEGRO_DISPLAY* d) const { al_destroy_display(d); }
};

struct FontCloser {
    void operator()(ALLEGRO_FONT* f) const { al_destroy_font(f); }
};

struct BitmapCloser {
    void operator()(ALLEGRO_BITMAP* b) const { al_destroy_bitmap(b); }
};

struct PathCloser {
    void operator()(ALLEGRO_PATH* p) const { al_destroy_path(p); }
};

// Added by Person C for the main loop (App).
struct TimerCloser {
    void operator()(ALLEGRO_TIMER* t) const { al_destroy_timer(t); }
};

struct EventQueueCloser {
    void operator()(ALLEGRO_EVENT_QUEUE* q) const { al_destroy_event_queue(q); }
};

using DisplayPtr = std::unique_ptr<ALLEGRO_DISPLAY, DisplayCloser>;
using FontPtr = std::unique_ptr<ALLEGRO_FONT, FontCloser>;
using BitmapPtr = std::unique_ptr<ALLEGRO_BITMAP, BitmapCloser>;
using PathPtr = std::unique_ptr<ALLEGRO_PATH, PathCloser>;
using TimerPtr = std::unique_ptr<ALLEGRO_TIMER, TimerCloser>;
using EventQueuePtr = std::unique_ptr<ALLEGRO_EVENT_QUEUE, EventQueueCloser>;

} // namespace tetris

#endif // TETRIS_ALLEGRO_RESOURCES_H
