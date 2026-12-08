// AppStates.cpp
// Behavior of each ConcreteState. See AppState.h for the pattern overview.
//
// AI-ASSISTANCE NOTE: Written with AI assistance (Person C, step 1: main loop
// and state machine). Reviewed by the team.

#include "AppStates.h"

#include <allegro5/keycodes.h>

#include "Game.h"

namespace tetris {

namespace {

bool isEnter(int keycode) {
    return keycode == ALLEGRO_KEY_ENTER || keycode == ALLEGRO_KEY_PAD_ENTER;
}

bool isPauseToggle(int keycode) {
    return keycode == ALLEGRO_KEY_P || keycode == ALLEGRO_KEY_ESCAPE;
}

// Clears the board and goes to Playing. Used by the menu and by "play
// again" on the game-over screen.
void startNewGame(StateContext& ctx) {
    ctx.game().reset();
    ctx.requestState(GameState::Playing);
}

} // namespace

// ---------------------------------------------------------------------------
// MenuState
// ---------------------------------------------------------------------------

void MenuState::onKeyDown(StateContext& ctx, int keycode) {
    if (isEnter(keycode)) {
        startNewGame(ctx);
    }
}

// ---------------------------------------------------------------------------
// PlayingState
// ---------------------------------------------------------------------------

void PlayingState::onKeyDown(StateContext& ctx, int keycode) {
    if (isPauseToggle(keycode)) {
        ctx.requestState(GameState::Paused);
        return;
    }
    input_.keyDown(keycode, ctx.keyBindings(), ctx.game());
    // A hard drop can end the game, so check straight away rather than
    // waiting for the next tick.
    checkGameOver(ctx);
}

void PlayingState::onKeyUp(StateContext& /*ctx*/, int keycode) {
    input_.keyUp(keycode);
}

void PlayingState::onFocusLost(StateContext& ctx) {
    // Releases of keys held now would go to the other window and never
    // reach us, so pause instead of letting a piece slide on its own.
    ctx.requestState(GameState::Paused);
}

void PlayingState::onTick(StateContext& ctx, double deltaSeconds) {
    Game& game = ctx.game();
    input_.update(deltaSeconds, game); // held-key repeats first, then gravity
    game.tick(deltaSeconds);
    checkGameOver(ctx);
}

void PlayingState::checkGameOver(StateContext& ctx) {
    if (ctx.game().isGameOver()) {
        ctx.requestState(GameState::GameOver);
    }
}

// ---------------------------------------------------------------------------
// PausedState
// ---------------------------------------------------------------------------

void PausedState::onKeyDown(StateContext& ctx, int keycode) {
    if (isPauseToggle(keycode)) {
        ctx.requestState(GameState::Playing);
    }
}

// No onTick override: the base class version does nothing, so the game
// does not advance while paused.

// ---------------------------------------------------------------------------
// GameOverState
// ---------------------------------------------------------------------------

void GameOverState::onKeyDown(StateContext& ctx, int keycode) {
    if (isEnter(keycode)) {
        startNewGame(ctx);
    }
}

// ---------------------------------------------------------------------------
// Factory
// ---------------------------------------------------------------------------

std::unique_ptr<AppState> makeState(GameState id) {
    switch (id) {
        case GameState::Menu:     return std::make_unique<MenuState>();
        case GameState::Playing:  return std::make_unique<PlayingState>();
        case GameState::Paused:   return std::make_unique<PausedState>();
        case GameState::GameOver: return std::make_unique<GameOverState>();
    }
    return std::make_unique<MenuState>(); // unreachable; keeps compilers quiet
}

} // namespace tetris
