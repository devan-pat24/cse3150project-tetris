// input_tests.cpp
// Checks key bindings and held-key timing (DAS/ARR) without a window.
// Time steps are powers of two (0.0625, 0.125, ...) so the sums are exact
// in floating point and the checks can't fail by rounding.
// Run with: ctest --test-dir build --output-on-failure
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 2: input).
// Reviewed by the team.

#include <cstdio>
#include <memory>

#include <allegro5/keycodes.h>

#include "Game.h"
#include "GameCommand.h"
#include "InputHandler.h"
#include "KeyBindings.h"
#include "StateMachine.h"

using namespace tetris;

namespace {

int failures = 0;

#define CHECK(cond)                                                       \
    do {                                                                  \
        if (!(cond)) {                                                    \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);   \
            ++failures;                                                   \
        }                                                                 \
    } while (0)

// A command that only counts how often it ran, so timing can be checked
// without walls or gravity getting in the way.
class CountingCommand final : public GameCommand {
public:
    int count = 0;
    void execute(Game& /*game*/) override { ++count; }
};

// DAS 0.25 s, ARR 0.0625 s, soft drop every 0.125 s.
const InputTiming TestTiming{0.25, 0.0625, 0.125};

constexpr int KeyA = ALLEGRO_KEY_F5;
constexpr int KeyB = ALLEGRO_KEY_F6;

// ---------------------------------------------------------------------------
// Bindings
// ---------------------------------------------------------------------------

void defaultsMatchTheReadme() {
    const KeyBindings keys = KeyBindings::defaults();

    struct Expected { int keycode; RepeatMode repeat; };
    const Expected expected[] = {
        {ALLEGRO_KEY_LEFT,  RepeatMode::AutoShift},
        {ALLEGRO_KEY_RIGHT, RepeatMode::AutoShift},
        {ALLEGRO_KEY_UP,    RepeatMode::Once},
        {ALLEGRO_KEY_X,     RepeatMode::Once},
        {ALLEGRO_KEY_Z,     RepeatMode::Once},
        {ALLEGRO_KEY_DOWN,  RepeatMode::Continuous},
        {ALLEGRO_KEY_SPACE, RepeatMode::Once},
        {ALLEGRO_KEY_C,     RepeatMode::Once},
    };
    for (const Expected& e : expected) {
        const KeyBinding* b = keys.find(e.keycode);
        CHECK(b != nullptr && b->command != nullptr && b->repeat == e.repeat);
    }

    // Up and X share one rotate command.
    CHECK(keys.find(ALLEGRO_KEY_UP)->command == keys.find(ALLEGRO_KEY_X)->command);

    // Pause and menu keys are handled by the states, not bound to commands.
    CHECK(keys.find(ALLEGRO_KEY_P) == nullptr);
    CHECK(keys.find(ALLEGRO_KEY_ESCAPE) == nullptr);
    CHECK(keys.find(ALLEGRO_KEY_ENTER) == nullptr);
}

void rebindAndUnbind() {
    KeyBindings keys = KeyBindings::defaults();
    auto counter = std::make_shared<CountingCommand>();
    keys.bind(ALLEGRO_KEY_LEFT, counter, RepeatMode::Once);
    CHECK(keys.find(ALLEGRO_KEY_LEFT)->command == counter);
    keys.unbind(ALLEGRO_KEY_LEFT);
    CHECK(keys.find(ALLEGRO_KEY_LEFT) == nullptr);
}

// ---------------------------------------------------------------------------
// Timing
// ---------------------------------------------------------------------------

void unboundKeyIsIgnored() {
    Game game;
    KeyBindings keys;
    InputHandler input(TestTiming);
    CHECK(!input.keyDown(KeyA, keys, game));
}

void onceKeyRunsOncePerPress() {
    Game game;
    KeyBindings keys;
    auto cmd = std::make_shared<CountingCommand>();
    keys.bind(KeyA, cmd, RepeatMode::Once);
    InputHandler input(TestTiming);

    CHECK(input.keyDown(KeyA, keys, game));
    CHECK(cmd->count == 1);
    input.update(1.0, game); // held for a second: no repeats
    CHECK(cmd->count == 1);
    input.keyUp(KeyA);
    input.keyDown(KeyA, keys, game);
    CHECK(cmd->count == 2);
}

void autoShiftWaitsThenRepeats() {
    Game game;
    KeyBindings keys;
    auto cmd = std::make_shared<CountingCommand>();
    keys.bind(KeyA, cmd, RepeatMode::AutoShift);
    InputHandler input(TestTiming);

    input.keyDown(KeyA, keys, game);
    CHECK(cmd->count == 1);     // moves on press
    input.update(0.125, game);
    CHECK(cmd->count == 1);     // still inside the DAS delay
    input.update(0.125, game);
    CHECK(cmd->count == 2);     // DAS reached (0.25 s): first auto move
    input.update(0.0625, game);
    CHECK(cmd->count == 3);     // one ARR interval
    input.update(0.125, game);
    CHECK(cmd->count == 5);     // two ARR intervals in one long tick

    input.keyUp(KeyA);
    input.update(1.0, game);
    CHECK(cmd->count == 5);     // released: stops
}

void newestDirectionWins() {
    Game game;
    KeyBindings keys;
    auto left = std::make_shared<CountingCommand>();
    auto right = std::make_shared<CountingCommand>();
    keys.bind(KeyA, left, RepeatMode::AutoShift);
    keys.bind(KeyB, right, RepeatMode::AutoShift);
    InputHandler input(TestTiming);

    input.keyDown(KeyA, keys, game);
    input.update(0.25, game);
    CHECK(left->count == 2);

    input.keyDown(KeyB, keys, game); // press the other way while holding
    CHECK(right->count == 1);
    input.update(0.25, game);
    CHECK(right->count == 2);
    CHECK(left->count == 2);         // the older key is paused
    input.update(0.0625, game);
    CHECK(right->count == 3);
    CHECK(left->count == 2);

    input.keyUp(KeyB);               // back to the first key, fresh DAS
    input.update(0.125, game);
    CHECK(left->count == 2);
    input.update(0.125, game);
    CHECK(left->count == 3);
}

void continuousRepeatsWithoutDelay() {
    Game game;
    KeyBindings keys;
    auto cmd = std::make_shared<CountingCommand>();
    keys.bind(KeyA, cmd, RepeatMode::Continuous);
    InputHandler input(TestTiming);

    input.keyDown(KeyA, keys, game);
    CHECK(cmd->count == 1);
    input.update(0.125, game);
    CHECK(cmd->count == 2);
    input.update(0.25, game);
    CHECK(cmd->count == 4);
    input.keyUp(KeyA);
    input.update(1.0, game);
    CHECK(cmd->count == 4);
}

void repeatedKeyDownIsIgnored() {
    Game game;
    KeyBindings keys;
    auto cmd = std::make_shared<CountingCommand>();
    keys.bind(KeyA, cmd, RepeatMode::AutoShift);
    InputHandler input(TestTiming);

    input.keyDown(KeyA, keys, game);
    input.keyDown(KeyA, keys, game); // no key-up in between
    CHECK(cmd->count == 1);
}

void releaseAllStopsEverything() {
    Game game;
    KeyBindings keys;
    auto shift = std::make_shared<CountingCommand>();
    auto drop = std::make_shared<CountingCommand>();
    keys.bind(KeyA, shift, RepeatMode::AutoShift);
    keys.bind(KeyB, drop, RepeatMode::Continuous);
    InputHandler input(TestTiming);

    input.keyDown(KeyA, keys, game);
    input.keyDown(KeyB, keys, game);
    input.releaseAll();
    input.update(1.0, game);
    CHECK(shift->count == 1);
    CHECK(drop->count == 1);
}

void zeroRepeatRateCannotHang() {
    Game game;
    KeyBindings keys;
    auto cmd = std::make_shared<CountingCommand>();
    keys.bind(KeyA, cmd, RepeatMode::AutoShift);
    InputHandler input(InputTiming{0.0, 0.0, 0.0}); // "instant" settings

    input.keyDown(KeyA, keys, game);
    input.update(0.0625, game);  // must return, not loop forever
    CHECK(cmd->count > 1);
    CHECK(cmd->count <= 2 + BoardTotalHeight);
}

// ---------------------------------------------------------------------------
// With Person A's real Game
// ---------------------------------------------------------------------------

void holdingRightSlidesToTheWall() {
    Game game;
    game.setState(GameState::Playing);
    const KeyBindings keys = KeyBindings::defaults();
    InputHandler input; // real timing

    const int startX = game.getActivePiece().position.x;
    input.keyDown(ALLEGRO_KEY_RIGHT, keys, game);
    CHECK(game.getActivePiece().position.x == startX + 1); // one step on press

    for (int i = 0; i < 60; ++i) {   // hold for one second
        input.update(1.0 / 60.0, game);
    }
    const int wallX = game.getActivePiece().position.x;
    CHECK(wallX > startX + 1);

    input.update(1.0, game);          // against the wall: no further movement
    CHECK(game.getActivePiece().position.x == wallX);
}

void spaceHardDrops() {
    Game game;
    game.setState(GameState::Playing);
    const KeyBindings keys = KeyBindings::defaults();
    InputHandler input;

    input.keyDown(ALLEGRO_KEY_SPACE, keys, game);
    CHECK(game.getScore() > 0); // hard drop scores 2 points per row
}

// ---------------------------------------------------------------------------
// Through the state machine
// ---------------------------------------------------------------------------

void pausingDropsHeldKeys() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);

    m.handleKeyDown(ALLEGRO_KEY_LEFT);   // held: no key-up follows
    m.handleKeyDown(ALLEGRO_KEY_P);      // pause
    m.handleKeyDown(ALLEGRO_KEY_P);      // resume
    const int x = game.getActivePiece().position.x;
    for (int i = 0; i < 60; ++i) {
        m.tick(1.0 / 60.0);
    }
    CHECK(game.getActivePiece().position.x == x); // nothing kept sliding
}

void losingFocusPauses() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);
    m.handleFocusLost();
    CHECK(m.currentState() == GameState::Paused);
    CHECK(game.getState() == GameState::Paused);

    m.handleFocusLost(); // already paused: stays paused
    CHECK(m.currentState() == GameState::Paused);
}

void keyUpReachesTheInputHandler() {
    Game game;
    StateMachine m(game);
    m.handleKeyDown(ALLEGRO_KEY_ENTER);

    m.handleKeyDown(ALLEGRO_KEY_LEFT);
    m.handleKeyUp(ALLEGRO_KEY_LEFT);
    const int x = game.getActivePiece().position.x;
    for (int i = 0; i < 60; ++i) {
        m.tick(1.0 / 60.0);
    }
    CHECK(game.getActivePiece().position.x == x); // released: no sliding
}

} // namespace

int main(int /*argc*/, char** /*argv*/) {
    defaultsMatchTheReadme();
    rebindAndUnbind();
    unboundKeyIsIgnored();
    onceKeyRunsOncePerPress();
    autoShiftWaitsThenRepeats();
    newestDirectionWins();
    continuousRepeatsWithoutDelay();
    repeatedKeyDownIsIgnored();
    releaseAllStopsEverything();
    zeroRepeatRateCannotHang();
    holdingRightSlidesToTheWall();
    spaceHardDrops();
    pausingDropsHeldKeys();
    losingFocusPauses();
    keyUpReachesTheInputHandler();

    if (failures == 0) {
        std::printf("All input tests passed.\n");
        return 0;
    }
    std::printf("%d check(s) failed.\n", failures);
    return 1;
}
