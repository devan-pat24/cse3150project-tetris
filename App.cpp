// App.cpp
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#include "App.h"

#include <cstdio>
#include <stdexcept>
#include <string>

#include <allegro5/allegro.h>

#include "Constants.h"

namespace tetris {

namespace {

// Length of one fixed timestep, in seconds.
constexpr double TickSeconds = 1.0 / TickRateHz;

const char* const HighScoreFileName = "highscores.txt";

void require(bool ok, const char* what) {
    if (!ok) {
        throw std::runtime_error(std::string("Could not initialise ") + what);
    }
}

// Where the high-score file lives: the per-user data folder Allegro picks
// for this app (on Windows %APPDATA%\CSE3150\Tetris). That folder is always
// writable and keeps the file out of the git repository. Falls back to the
// current folder if Allegro can't provide one.
std::string highScoreFilePath() {
    const PathPtr dir(al_get_standard_path(ALLEGRO_USER_DATA_PATH));
    if (!dir) {
        return HighScoreFileName;
    }
    al_make_directory(al_path_cstr(dir.get(), ALLEGRO_NATIVE_PATH_SEP));
    al_set_path_filename(dir.get(), HighScoreFileName);
    return al_path_cstr(dir.get(), ALLEGRO_NATIVE_PATH_SEP);
}

} // namespace

App::AllegroSystem::AllegroSystem() {
    // Names the per-user data folder (see highScoreFilePath).
    al_set_org_name("CSE3150");
    al_set_app_name("Tetris");

    require(al_init(), "Allegro");
    require(al_install_keyboard(), "the keyboard");
}

App::App() : machine_(game_) {
    // The timer fires TickRateHz times a second; each firing is one tick.
    timer_.reset(al_create_timer(TickSeconds));
    require(timer_ != nullptr, "the timer");

    queue_.reset(al_create_event_queue());
    require(queue_ != nullptr, "the event queue");

    al_register_event_source(queue_.get(), al_get_display_event_source(renderer_.display()));
    al_register_event_source(queue_.get(), al_get_keyboard_event_source());
    al_register_event_source(queue_.get(), al_get_timer_event_source(timer_.get()));

    // High scores: a missing file just means nobody has played yet.
    highScorePath_ = highScoreFilePath();
    loadHighScores(highScorePath_, highScores_);
    renderer_.setHighScores(highScores_.scores());
    std::printf("High scores file: %s\n", highScorePath_.c_str());

    machine_.addObserver(*this);
}

void App::onStateChanged(GameState from, GameState to) {
    switch (to) {
        case GameState::Playing:
            if (from == GameState::Paused) {
                audio_.resumeMusic();
            } else {
                // A new game: compare future snapshots with this fresh board.
                events_.reset(GameSnapshot::of(game_));
                audio_.startMusic();
            }
            break;

        case GameState::Paused:
            audio_.pauseMusic();
            audio_.play(SoundId::Pause);
            break;

        case GameState::GameOver:
            audio_.stopMusic();
            audio_.play(SoundId::GameOver);
            recordFinalScore();
            break;

        case GameState::Menu:
            audio_.stopMusic();
            break;
    }
}

void App::playGameEventSounds() {
    for (const GameEvent event : events_.update(GameSnapshot::of(game_))) {
        switch (event) {
            case GameEvent::Moved:     audio_.play(SoundId::Move);      break;
            case GameEvent::Rotated:   audio_.play(SoundId::Rotate);    break;
            case GameEvent::Held:      audio_.play(SoundId::Hold);      break;
            case GameEvent::Locked:    audio_.play(SoundId::Lock);      break;
            case GameEvent::LineClear: audio_.play(SoundId::LineClear); break;
            case GameEvent::FourLines: audio_.play(SoundId::FourLines); break;
            case GameEvent::LevelUp:   audio_.play(SoundId::LevelUp);   break;
        }
    }
}

void App::recordFinalScore() {
    if (!highScores_.add(game_.getScore())) {
        return; // didn't make the table: nothing to save
    }
    if (!saveHighScores(highScorePath_, highScores_)) {
        std::fprintf(stderr, "Warning: could not save high scores to %s\n",
                     highScorePath_.c_str());
    }
    renderer_.setHighScores(highScores_.scores());
}

void App::run() {
    bool redraw = true;
    al_start_timer(timer_.get());

    while (!machine_.quitRequested()) {
        ALLEGRO_EVENT event;
        al_wait_for_event(queue_.get(), &event);

        switch (event.type) {
            case ALLEGRO_EVENT_TIMER:
                // One fixed step of game time per timer event, however fast
                // or slow drawing is.
                machine_.tick(TickSeconds);
                playGameEventSounds();
                redraw = true;
                break;

            case ALLEGRO_EVENT_KEY_DOWN:
                if (event.keyboard.keycode == ALLEGRO_KEY_M) {
                    audio_.toggleMute(); // works on every screen
                }
                machine_.handleKeyDown(event.keyboard.keycode);
                playGameEventSounds();
                redraw = true;
                break;

            case ALLEGRO_EVENT_KEY_UP:
                machine_.handleKeyUp(event.keyboard.keycode);
                break;

            case ALLEGRO_EVENT_DISPLAY_SWITCH_OUT:
                machine_.handleFocusLost();
                redraw = true;
                break;

            case ALLEGRO_EVENT_DISPLAY_CLOSE:
                machine_.requestQuit();
                break;

            default:
                break;
        }

        // Draw only once the queue is empty. If the computer falls behind,
        // pending ticks are processed first and frames are skipped, so the
        // game keeps real-time speed instead of slowing down.
        if (redraw && al_is_event_queue_empty(queue_.get())) {
            renderer_.draw(game_); // also flips the display
            redraw = false;
        }
    }
}

} // namespace tetris
