// render_preview.cpp
// Development harness for Person B, not part of the game. Opens the window
// through Renderer and draws the stub Game at 60 FPS, so rendering can be
// built and checked before Person C's real main.cpp and input exist.
//
// Keys:
//   1 Menu   2 Playing   3 Paused   4 GameOver   (jump straight to a screen)
//   Left/Right/Up/Z/Down/Space/C  call the matching Game action
//   R reset   Esc quit
//
// Run:  ./build/render_preview
//
// AI-ASSISTANCE NOTE: Written with AI assistance as a development tool only.

#include <cstdio>
#include <exception>
#include <memory>

#include <allegro5/allegro.h>

#include "Game.h"
#include "Renderer.h"

namespace {

void handleKey(tetris::Game& game, int keycode) {
    using tetris::GameState;
    switch (keycode) {
        case ALLEGRO_KEY_1:     game.setState(GameState::Menu);     break;
        case ALLEGRO_KEY_2:     game.setState(GameState::Playing);  break;
        case ALLEGRO_KEY_3:     game.setState(GameState::Paused);   break;
        case ALLEGRO_KEY_4:     game.setState(GameState::GameOver); break;
        case ALLEGRO_KEY_LEFT:  game.moveLeft();  break;
        case ALLEGRO_KEY_RIGHT: game.moveRight(); break;
        case ALLEGRO_KEY_UP:    game.rotateCW();  break;
        case ALLEGRO_KEY_Z:     game.rotateCCW(); break;
        case ALLEGRO_KEY_DOWN:  game.softDrop();  break;
        case ALLEGRO_KEY_SPACE: game.hardDrop();  break;
        case ALLEGRO_KEY_C:     game.hold();      break;
        case ALLEGRO_KEY_R:     game.reset();     break;
        default: break;
    }
}

} // namespace

// main must take (argc, argv): see the note in tools/build_check.cpp.
int main(int /*argc*/, char** /*argv*/) {
    if (!al_init() || !al_install_keyboard()) {
        std::fprintf(stderr, "Allegro failed to initialise\n");
        return 1;
    }

    try {
        tetris::Renderer renderer;
        if (renderer.display() == nullptr) {
            std::fprintf(stderr, "Renderer::display() returned null: finish Step 1.\n");
            return 1;
        }

        // Sample scores so the menu and game-over screens have something to
        // show. The real list comes from Person C's high-score file.
        renderer.setHighScores({12000, 8400, 5100, 2300, 900});

        tetris::Game game;

        // Event queue and timer are plain Allegro handles here; this tool is
        // small and short-lived. The real game loop is Person C's.
        const std::unique_ptr<ALLEGRO_TIMER, decltype(&al_destroy_timer)> timer(
            al_create_timer(1.0 / tetris::TickRateHz), &al_destroy_timer);
        const std::unique_ptr<ALLEGRO_EVENT_QUEUE, decltype(&al_destroy_event_queue)> queue(
            al_create_event_queue(), &al_destroy_event_queue);

        al_register_event_source(queue.get(), al_get_keyboard_event_source());
        al_register_event_source(queue.get(), al_get_display_event_source(renderer.display()));
        al_register_event_source(queue.get(), al_get_timer_event_source(timer.get()));
        al_start_timer(timer.get());

        bool running = true;
        bool redraw = true;
        while (running) {
            ALLEGRO_EVENT event;
            al_wait_for_event(queue.get(), &event);

            switch (event.type) {
                case ALLEGRO_EVENT_DISPLAY_CLOSE:
                    running = false;
                    break;
                case ALLEGRO_EVENT_KEY_DOWN:
                    if (event.keyboard.keycode == ALLEGRO_KEY_ESCAPE) {
                        running = false;
                    } else {
                        handleKey(game, event.keyboard.keycode);
                    }
                    break;
                case ALLEGRO_EVENT_TIMER:
                    if (game.getState() == tetris::GameState::Playing) {
                        game.tick(1.0 / tetris::TickRateHz);
                    }
                    redraw = true;
                    break;
                default:
                    break;
            }

            // Only draw when the queue is empty, so a slow frame can't make
            // timer events pile up.
            if (redraw && al_is_event_queue_empty(queue.get())) {
                renderer.draw(game);
                redraw = false;
            }
        }
    } catch (const std::exception& e) {
        std::fprintf(stderr, "render_preview: %s\n", e.what());
        return 1;
    }
    return 0;
}
