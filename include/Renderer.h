// Renderer.h
// Person B's public interface: everything Person C's game loop needs from
// the rendering side:
//   - construct one Renderer after al_init()
//   - register display() with the event queue (for the close button)
//   - call draw(game) once per frame
//   - optionally pass the saved high scores to setHighScores()
// Everything else (RAII resource wrappers, screens, board drawing, effects)
// lives behind this interface and can change without touching C's code.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#ifndef TETRIS_RENDERER_H
#define TETRIS_RENDERER_H

#include <memory>
#include <random>
#include <vector>

#include <allegro5/allegro.h>

#include "AllegroResources.h"
#include "Game.h"

namespace tetris {

class Effect;

class Renderer {
public:
    // Creates the window and loads fonts. Requires al_init() to have been
    // called first. Throws std::runtime_error if the window can't be made.
    // A missing font file is not fatal: it falls back to Allegro's
    // built-in font and prints a warning.
    Renderer();
    ~Renderer();

    // Owns the window, so copying makes no sense.
    Renderer(const Renderer&) = delete;
    Renderer& operator=(const Renderer&) = delete;

    // Raw handle for al_register_event_source(queue,
    // al_get_display_event_source(renderer.display())). Renderer keeps
    // ownership: the caller must not destroy it.
    ALLEGRO_DISPLAY* display() const;

    // Scores shown on the menu (best) and the game-over screen (top 5).
    // Any order; the renderer sorts its own copy. Person C calls this after
    // loading the high-score file and again after saving a new score.
    void setHighScores(std::vector<int> scores);

    // Draws one complete frame for the game's current state and flips it
    // to the screen. Animations use real time (al_get_time()), so call this
    // once per frame, not once per tick.
    void draw(const Game& game);

private:
    // What the game looked like on the previous frame, used to spot line
    // clears, level-ups and restarts (Game doesn't report them as events).
    struct Snapshot {
        bool valid = false;
        BoardGrid grid{};
        ActivePiece piece{};
        GridPos ghost{};
        int score = 0;
        int level = 0;
        int lines = 0;
    };

    void loadFonts();

    // Per-frame bookkeeping.
    void observe(const Game& game);
    void spawnLineClearEffects(const std::vector<int>& rows, const BoardGrid& lockedGrid,
                               int linesCleared, int points);
    void spawnLevelUpEffect(int newLevel);
    void updateEffects(double deltaSeconds);

    // Screens.
    void drawMenu(double now) const;
    void drawPlayScreen(const Game& game, bool showPiece, bool grayedOut) const;
    void drawPauseOverlay(double now) const;
    void drawGameOverOverlay(const Game& game, double now) const;

    // Pieces of the play screen.
    void drawBoard(const Game& game, bool showPiece, bool grayedOut) const;
    void drawSidebar(const Game& game) const;
    void drawEffects() const;

    // Members are destroyed in reverse declaration order: the display is
    // declared first so it is destroyed last, after everything that
    // belongs to it.
    DisplayPtr display_;
    FontPtr titleFont_;  // 40px: menu title
    FontPtr largeFont_;  // 24px: headings, score on game over
    FontPtr mediumFont_; // 16px: labels, values, menu text
    FontPtr smallFont_;  // 8px: hints

    std::vector<int> highScores_; // sorted, best first, at most 5
    std::vector<std::unique_ptr<Effect>> effects_;
    Snapshot previous_;
    std::mt19937 random_;
    double lastFrameTime_ = 0.0;
    double shakeSeconds_ = 0.0;
};

} // namespace tetris

#endif // TETRIS_RENDERER_H
