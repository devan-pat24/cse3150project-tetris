// App.h
// Runs the game: owns the timer and event queue, the Game, the state machine
// and Person B's Renderer (which owns the window). Every key press and tick
// is handed to the StateMachine, which passes it on to the current state.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#ifndef TETRIS_APP_H
#define TETRIS_APP_H

#include <string>

#include "AllegroResources.h"
#include "AudioPlayer.h"
#include "Game.h"
#include "GameEvents.h"
#include "HighScores.h"
#include "Renderer.h"
#include "StateMachine.h"
#include "StateObserver.h"

namespace tetris {

// App observes its own state machine (Observer pattern) to record the
// final score when a game ends and to start, pause and stop the music.
class App final : public StateObserver {
public:
    // Initialises Allegro and creates the window. Throws std::runtime_error
    // if anything fails; resources created so far are freed automatically.
    App();

    // Owns one window and one game: copying makes no sense.
    App(const App&) = delete;
    App& operator=(const App&) = delete;

    // Runs until the window is closed or a state asks to quit.
    void run();

    // StateObserver: plays the screen-change sounds and music, and on
    // GameOver records the score, saves the file and updates the renderer.
    void onStateChanged(GameState from, GameState to) override;

private:
    // Plays a sound for everything that happened in the game since the
    // last call (moves, locks, line clears, ...).
    void playGameEventSounds();

    void recordFinalScore();

    // Calls al_init() and installs the keyboard. It is the first member, so
    // this happens before the Renderer below is constructed.
    struct AllegroSystem {
        AllegroSystem();
    };

    // Members are constructed top to bottom and destroyed bottom to top.
    AllegroSystem system_;
    Renderer renderer_;   // Person B: creates the window and draws each frame
    AudioPlayer audio_;
    GameEventDetector events_;
    TimerPtr timer_;
    EventQueuePtr queue_;
    Game game_;
    StateMachine machine_; // must come after game_: it holds a reference to it

    std::string highScorePath_;
    HighScoreTable highScores_;
};

} // namespace tetris

#endif // TETRIS_APP_H
