// state_machine_tests.cpp
// Checks every state transition against Person A's real Game, without
// opening a window.
// Run with: ctest --test-dir build --output-on-failure
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#include <cstdio>
#include <utility>
#include <vector>

#include <allegro5/keycodes.h>

#include "Game.h"
#include "StateMachine.h"
#include "StateObserver.h"

using tetris::Game;
using tetris::GameState;
using tetris::StateMachine;

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            ++failures;                                                   \
        }                                                                 \
    } while (0)

constexpr double Tick = 1.0 / 60.0;

// The machine's state and the copy kept in Game must always agree.
bool inState(const StateMachine& m, const Game& g, GameState s) {
    return m.currentState() == s && g.getState() == s;
}

// Hard-drops pieces without moving them until the stack reaches the top.
// Returns false if the game never ended (which would be a bug).
bool topOut(Game& game) {
    for (int i = 0; i < 500 && !game.isGameOver(); ++i) {
        game.hardDrop();
    }
    return game.isGameOver();
}

void startsInMenu() {
    Game game;
    StateMachine m(game);
    CHECK(inState(m, game, GameState::Menu));
    CHECK(!m.quitRequested());
}

void menuEnterStartsPlaying() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(inState(m, game, GameState::Playing));
    CHECK(!game.isGameOver());
}

void keypadEnterAlsoWorks() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_PAD_ENTER);
    CHECK(inState(m, game, GameState::Playing));
}

void menuIgnoresOtherKeys() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ESCAPE);
    m.handleKeyDown(ALLEGRO_KEY_P);
    m.handleKeyDown(ALLEGRO_KEY_A);
    CHECK(inState(m, game, GameState::Menu));
    CHECK(!m.quitRequested());
}

void pauseAndResume() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);

    m.handleKeyDown(ALLEGRO_KEY_P);
    CHECK(inState(m, game, GameState::Paused));
    m.handleKeyDown(ALLEGRO_KEY_P);
    CHECK(inState(m, game, GameState::Playing));

    m.handleKeyDown(ALLEGRO_KEY_ESCAPE);
    CHECK(inState(m, game, GameState::Paused));
    m.handleKeyDown(ALLEGRO_KEY_ESCAPE);
    CHECK(inState(m, game, GameState::Playing));
    CHECK(!m.quitRequested()); // Esc pauses; it never quits
}

void gravityRunsOnlyWhilePlaying() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);

    // Paused: five seconds of ticks must not move the piece.
    m.handleKeyDown(ALLEGRO_KEY_P);
    const int pausedY = game.getActivePiece().position.y;
    for (int i = 0; i < 300; ++i) {
        m.tick(Tick);
    }
    CHECK(game.getActivePiece().position.y == pausedY);

    // Playing: the same five seconds of ticks must make it fall.
    m.handleKeyDown(ALLEGRO_KEY_P);
    for (int i = 0; i < 300; ++i) {
        m.tick(Tick);
    }
    CHECK(game.getActivePiece().position.y > pausedY);
}

void topOutIsNoticedOnTheNextTick() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(topOut(game));
    m.tick(Tick);
    CHECK(inState(m, game, GameState::GameOver));
}

void topOutIsNoticedOnTheNextKey() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(topOut(game));
    m.handleKeyDown(ALLEGRO_KEY_A); // any key in Playing triggers the check
    CHECK(inState(m, game, GameState::GameOver));
}

void gameOverEnterPlaysAgain() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(topOut(game));
    m.tick(Tick);
    CHECK(game.getScore() > 0);

    m.handleKeyDown(ALLEGRO_KEY_P); // ignored on the game-over screen
    CHECK(inState(m, game, GameState::GameOver));

    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(inState(m, game, GameState::Playing));
    CHECK(!game.isGameOver());
    CHECK(game.getScore() == 0); // a fresh game
}

void requestQuitStopsTheLoop() {
    Game game;
    StateMachine m(game);
    m.requestQuit(); // what App does when the window's close button is clicked
    CHECK(m.quitRequested());
}

// ---------------------------------------------------------------------------
// Observer pattern
// ---------------------------------------------------------------------------

using Change = std::pair<GameState, GameState>;

class RecordingObserver final : public tetris::StateObserver {
public:
    std::vector<Change> changes;
    void onStateChanged(GameState from, GameState to) override {
        changes.emplace_back(from, to);
    }
};

void observerSeesEveryChange() {
    Game game;
    StateMachine m(game);
    RecordingObserver observer;
    m.addObserver(observer);

    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    m.handleKeyDown(ALLEGRO_KEY_P);
    m.handleKeyDown(ALLEGRO_KEY_P);
    CHECK(topOut(game));
    m.tick(Tick);

    const std::vector<Change> expected = {
        {GameState::Menu, GameState::Playing},
        {GameState::Playing, GameState::Paused},
        {GameState::Paused, GameState::Playing},
        {GameState::Playing, GameState::GameOver},
    };
    CHECK(observer.changes == expected);
}

void gameOverIsReportedOnce() {
    Game game;
    StateMachine m(game);
    RecordingObserver observer;
    m.addObserver(observer);

    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(topOut(game));
    for (int i = 0; i < 10; ++i) {
        m.tick(Tick);                    // still game over every tick
    }
    m.handleKeyDown(ALLEGRO_KEY_SPACE);  // ignored on the game-over screen

    int gameOvers = 0;
    for (const Change& c : observer.changes) {
        if (c.second == GameState::GameOver) {
            ++gameOvers;
        }
    }
    CHECK(gameOvers == 1); // so a score is saved exactly once per game
}

void addingTwiceNotifiesOnce() {
    Game game;
    StateMachine m(game);
    RecordingObserver observer;
    m.addObserver(observer);
    m.addObserver(observer);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(observer.changes.size() == 1);
}

void removedObserverHearsNothing() {
    Game game;
    StateMachine m(game);
    RecordingObserver observer;
    m.addObserver(observer);
    m.removeObserver(observer);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    CHECK(observer.changes.empty());
}

} // namespace

int main(int /*argc*/, char** /*argv*/) {
    startsInMenu();
    menuEnterStartsPlaying();
    keypadEnterAlsoWorks();
    menuIgnoresOtherKeys();
    pauseAndResume();
    gravityRunsOnlyWhilePlaying();
    topOutIsNoticedOnTheNextTick();
    topOutIsNoticedOnTheNextKey();
    gameOverEnterPlaysAgain();
    requestQuitStopsTheLoop();
    observerSeesEveryChange();
    gameOverIsReportedOnce();
    addingTwiceNotifiesOnce();
    removedObserverHearsNothing();

    if (failures == 0) {
        std::printf("All state machine tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", failures);
    return 1;
}
