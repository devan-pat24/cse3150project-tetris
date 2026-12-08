// Renderer.cpp
// Person B: rendering and UI.
//
// Frame outline (see draw()):
//   1. observe()  compare the game with last frame to spot line clears,
//                 level-ups and restarts, and start effects for them
//   2. update     advance effects with real elapsed time (frozen while paused)
//   3. draw       the screen for the current GameState, then flip
//
// Screen layout (540 x 640 window):
//   x 0..320    playfield, 10 x 20 cells of 32px
//   x 320..540  sidebar: HOLD box, NEXT queue (5), SCORE / LEVEL / LINES

#include "Renderer.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <functional>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

#include <allegro5/allegro_font.h>
#include <allegro5/allegro_primitives.h>
#include <allegro5/allegro_ttf.h>

#include "DrawUtils.h"
#include "Effects.h"
#include "LineClearDetection.h"

namespace tetris {

namespace {

// ---------------------------------------------------------------------------
// Theme
// ---------------------------------------------------------------------------

// Builds a color without calling Allegro, so these can be namespace-scope
// constants that exist before al_init() runs.
ALLEGRO_COLOR rgb(int r, int g, int b) {
    return ALLEGRO_COLOR{r / 255.0f, g / 255.0f, b / 255.0f, 1.0f};
}

const ALLEGRO_COLOR BackgroundColor = rgb(18, 18, 30);
const ALLEGRO_COLOR BoardColor = rgb(10, 10, 18);
const ALLEGRO_COLOR GridLineColor = rgb(28, 28, 44);
const ALLEGRO_COLOR PanelColor = rgb(10, 10, 18);
const ALLEGRO_COLOR PanelBorderColor = rgb(64, 64, 96);
const ALLEGRO_COLOR LabelColor = rgb(140, 140, 175);
const ALLEGRO_COLOR TextColor = rgb(240, 240, 250);
const ALLEGRO_COLOR AccentColor = rgb(255, 210, 80);
const ALLEGRO_COLOR DangerColor = rgb(240, 80, 80);
const ALLEGRO_COLOR LevelUpColor = rgb(0, 240, 240);

// ---------------------------------------------------------------------------
// Fonts
// ---------------------------------------------------------------------------

// Press Start 2P (SIL Open Font License, see assets/fonts/). It is a pixel
// font drawn on an 8px grid, so sizes stay at multiples of 8 to stay sharp.
const char* const FontFile = "assets/fonts/PressStart2P-Regular.ttf";
const int TitleFontSize = 40;
const int LargeFontSize = 24;
const int MediumFontSize = 16;
const int SmallFontSize = 8;

// ---------------------------------------------------------------------------
// Sidebar layout
// ---------------------------------------------------------------------------

const float SidebarLeft = static_cast<float>(BoardPixelWidth);
const float PanelLeft = SidebarLeft + 20.0f;
const float PanelRight = static_cast<float>(WindowWidthPx) - 20.0f;
const float PanelCenterX = (PanelLeft + PanelRight) / 2.0f;

const float HoldLabelY = 16.0f;
const float HoldTop = 38.0f;
const float HoldBottom = 118.0f;

const float NextLabelY = 134.0f;
const float NextTop = 156.0f;
const float NextFirstSlotHeight = 80.0f; // the next piece, drawn larger
const float NextSlotHeight = 45.0f;      // the four after it
const float NextBottom = NextTop + NextFirstSlotHeight + 4 * NextSlotHeight;

const float StatsTop = 432.0f;
const float StatsBottom = 620.0f;
const float StatsRowHeight = 60.0f;

const float PreviewCellLarge = 24.0f;
const float PreviewCellSmall = 16.0f;

// ---------------------------------------------------------------------------
// Text shown to the player. Key names must match Person C's input mapping:
// if C changes a binding, change it here too.
// ---------------------------------------------------------------------------

struct ControlHint {
    const char* key;
    const char* action;
};

const ControlHint Controls[] = {
    {"LEFT/RIGHT", "MOVE"},
    {"UP / X", "ROTATE"},
    {"Z", "ROTATE CCW"},
    {"DOWN", "SOFT DROP"},
    {"SPACE", "HARD DROP"},
    {"C", "HOLD"},
    {"P / ESC", "PAUSE"},
    {"M", "MUTE"}, // added by Person C with the audio
};

const char* const StartPrompt = "PRESS ENTER";
const char* const ResumePrompt = "PRESS P TO RESUME";
const char* const RestartPrompt = "PRESS ENTER TO PLAY AGAIN";

const std::size_t MaxHighScoresShown = 5;

// ---------------------------------------------------------------------------
// Effects tuning
// ---------------------------------------------------------------------------

const double MaxFrameSeconds = 0.1; // clamp after a stall so effects don't jump
const double ShakeSeconds = 0.3;    // screen shake after a Tetris
const float ShakePixels = 6.0f;
const int ParticlesPerCell = 4;

// ---------------------------------------------------------------------------
// Helpers
// ---------------------------------------------------------------------------

// Finds an asset next to the executable first (the build copies assets/
// there), then relative to the working directory (running from the repo
// root). Returns an empty string if neither exists.
std::string findAsset(const char* relativePath) {
    const PathPtr exeDir(al_get_standard_path(ALLEGRO_RESOURCES_PATH));
    if (exeDir) {
        const std::string besideExe =
            std::string(al_path_cstr(exeDir.get(), ALLEGRO_NATIVE_PATH_SEP)) + relativePath;
        if (al_filename_exists(besideExe.c_str())) {
            return besideExe;
        }
    }
    if (al_filename_exists(relativePath)) {
        return relativePath;
    }
    return "";
}

FontPtr makeBuiltinFont() {
    FontPtr font(al_create_builtin_font());
    if (!font) {
        throw std::runtime_error("failed to create the built-in font");
    }
    return font;
}

// Steady on/off blink for "press a key" prompts.
bool blinkOn(double now) {
    return std::fmod(now, 1.0) < 0.65;
}

float lineHeight(const ALLEGRO_FONT* font) {
    return static_cast<float>(al_get_font_line_height(font));
}

void drawPanel(float left, float top, float right, float bottom) {
    al_draw_filled_rectangle(left, top, right, bottom, PanelColor);
    al_draw_rectangle(left + 0.5f, top + 0.5f, right - 0.5f, bottom - 0.5f,
                      PanelBorderColor, 1.0f);
}

void drawDim(float alpha) {
    al_draw_filled_rectangle(0.0f, 0.0f, static_cast<float>(WindowWidthPx),
                             static_cast<float>(WindowHeightPx),
                             withAlpha(al_map_rgb(0, 0, 0), alpha));
}

} // namespace

// ===========================================================================
// Setup
// ===========================================================================

Renderer::Renderer() : random_(std::random_device{}()) {
    if (!al_init_primitives_addon()) {
        throw std::runtime_error("failed to initialise the primitives addon");
    }
    if (!al_init_font_addon()) {
        throw std::runtime_error("failed to initialise the font addon");
    }
    if (!al_init_ttf_addon()) {
        throw std::runtime_error("failed to initialise the ttf addon");
    }

    display_.reset(al_create_display(WindowWidthPx, WindowHeightPx));
    if (!display_) {
        throw std::runtime_error("failed to create the display");
    }
    al_set_window_title(display_.get(), "Tetris");

    loadFonts();
    lastFrameTime_ = al_get_time();
}

Renderer::~Renderer() = default;

void Renderer::loadFonts() {
    const std::string path = findAsset(FontFile);
    if (!path.empty()) {
        titleFont_.reset(al_load_ttf_font(path.c_str(), TitleFontSize, 0));
        largeFont_.reset(al_load_ttf_font(path.c_str(), LargeFontSize, 0));
        mediumFont_.reset(al_load_ttf_font(path.c_str(), MediumFontSize, 0));
        smallFont_.reset(al_load_ttf_font(path.c_str(), SmallFontSize, 0));
    }

    if (!titleFont_ || !largeFont_ || !mediumFont_ || !smallFont_) {
        std::fprintf(stderr,
                     "Renderer: could not load %s, using the built-in font instead\n",
                     FontFile);
        titleFont_ = makeBuiltinFont();
        largeFont_ = makeBuiltinFont();
        mediumFont_ = makeBuiltinFont();
        smallFont_ = makeBuiltinFont();
    }
}

ALLEGRO_DISPLAY* Renderer::display() const {
    return display_.get();
}

void Renderer::setHighScores(std::vector<int> scores) {
    std::sort(scores.begin(), scores.end(), std::greater<int>());
    if (scores.size() > MaxHighScoresShown) {
        scores.resize(MaxHighScoresShown);
    }
    highScores_ = std::move(scores);
}

// ===========================================================================
// Per frame
// ===========================================================================

void Renderer::draw(const Game& game) {
    const double now = al_get_time();
    const double deltaSeconds = std::clamp(now - lastFrameTime_, 0.0, MaxFrameSeconds);
    lastFrameTime_ = now;

    observe(game);

    const GameState state = game.getState();
    if (state != GameState::Paused) {
        updateEffects(deltaSeconds);
    }

    al_clear_to_color(BackgroundColor);

    switch (state) {
        case GameState::Menu:
            drawMenu(now);
            break;
        case GameState::Playing:
            drawPlayScreen(game, !game.isGameOver(), false);
            break;
        case GameState::Paused:
            drawPlayScreen(game, true, false);
            drawPauseOverlay(now);
            break;
        case GameState::GameOver:
            drawPlayScreen(game, false, true);
            drawGameOverOverlay(game, now);
            break;
    }

    al_flip_display();
}

void Renderer::observe(const Game& game) {
    const int score = game.getScore();
    const int level = game.getLevel();
    const int lines = game.getLinesCleared();

    const bool restarted = previous_.valid &&
                           (lines < previous_.lines || score < previous_.score);

    if (!previous_.valid || restarted) {
        effects_.clear();
        shakeSeconds_ = 0.0;
    } else {
        // A single lock clears at most four lines; anything else means the
        // numbers were changed some other way, so don't celebrate it.
        const int newLines = lines - previous_.lines;
        if (newLines >= 1 && newLines <= 4) {
            // The piece from last frame locked where its ghost was. If the
            // rebuilt board doesn't show the right number of full rows (the
            // piece moved and locked within one frame), skip the row-based
            // effects but still show the text.
            const BoardGrid locked =
                withPieceLocked(previous_.grid, previous_.piece, previous_.ghost);
            std::vector<int> rows = findFullRows(locked);
            if (static_cast<int>(rows.size()) != newLines) {
                rows.clear();
            }
            spawnLineClearEffects(rows, locked, newLines, score - previous_.score);
        }
        if (level > previous_.level) {
            spawnLevelUpEffect(level);
        }
    }

    previous_.valid = true;
    previous_.grid = game.getGrid();
    previous_.piece = game.getActivePiece();
    previous_.ghost = game.getGhostPosition();
    previous_.score = score;
    previous_.level = level;
    previous_.lines = lines;
}

void Renderer::spawnLineClearEffects(const std::vector<int>& rows, const BoardGrid& lockedGrid,
                                     int linesCleared, int points) {
    std::uniform_real_distribution<float> jitter(-6.0f, 6.0f);
    std::uniform_real_distribution<float> speedX(-180.0f, 180.0f);
    std::uniform_real_distribution<float> speedY(-320.0f, -60.0f);
    std::uniform_real_distribution<float> size(3.0f, 7.0f);

    std::vector<float> rowTops;
    std::vector<ParticleBurst::Particle> particles;
    const float half = static_cast<float>(CellSizePx) / 2.0f;

    for (const int row : rows) {
        if (!isVisibleRow(row)) {
            continue;
        }
        rowTops.push_back(cellTop(row));

        for (int column = 0; column < BoardWidth; ++column) {
            const ALLEGRO_COLOR color = pieceColor(lockedGrid[row][column]);
            for (int i = 0; i < ParticlesPerCell; ++i) {
                ParticleBurst::Particle p;
                p.x = cellLeft(column) + half + jitter(random_);
                p.y = cellTop(row) + half + jitter(random_);
                p.vx = speedX(random_);
                p.vy = speedY(random_);
                p.size = size(random_);
                p.color = color;
                particles.push_back(p);
            }
        }
    }

    // Text goes just above the highest cleared row (rows are listed top to
    // bottom), or mid-board if we don't know the rows.
    float textY = static_cast<float>(BoardPixelHeight) / 2.0f;
    if (!rowTops.empty()) {
        textY = rowTops.front() - 40.0f;
    }
    textY = std::clamp(textY, 80.0f, static_cast<float>(BoardPixelHeight) - 80.0f);
    const float textX = BoardOriginX + static_cast<float>(BoardPixelWidth) / 2.0f;

    if (!rowTops.empty()) {
        effects_.push_back(std::make_unique<RowFlash>(std::move(rowTops)));
        effects_.push_back(std::make_unique<ParticleBurst>(std::move(particles)));
    }

    const char* label = "SINGLE";
    if (linesCleared == 2) {
        label = "DOUBLE";
    } else if (linesCleared == 3) {
        label = "TRIPLE";
    } else if (linesCleared >= 4) {
        label = "TETRIS!";
        shakeSeconds_ = ShakeSeconds;
    }

    const ALLEGRO_COLOR labelColor = linesCleared >= 4 ? AccentColor : TextColor;
    effects_.push_back(std::make_unique<FloatingText>(largeFont_.get(), label, textX,
                                                      textY - 14.0f, labelColor, 1.1));
    if (points > 0) {
        effects_.push_back(std::make_unique<FloatingText>(
            mediumFont_.get(), "+" + std::to_string(points), textX, textY + 18.0f,
            AccentColor, 1.1));
    }
}

void Renderer::spawnLevelUpEffect(int newLevel) {
    const float x = BoardOriginX + static_cast<float>(BoardPixelWidth) / 2.0f;
    const float y = static_cast<float>(BoardPixelHeight) * 0.3f;
    effects_.push_back(std::make_unique<FloatingText>(largeFont_.get(), "LEVEL UP", x, y,
                                                      LevelUpColor, 1.5));
    effects_.push_back(std::make_unique<FloatingText>(mediumFont_.get(),
                                                      "LEVEL " + std::to_string(newLevel),
                                                      x, y + 32.0f, TextColor, 1.5));
}

void Renderer::updateEffects(double deltaSeconds) {
    for (const std::unique_ptr<Effect>& effect : effects_) {
        effect->update(deltaSeconds);
    }
    effects_.erase(std::remove_if(effects_.begin(), effects_.end(),
                                  [](const std::unique_ptr<Effect>& effect) {
                                      return effect->isFinished();
                                  }),
                   effects_.end());

    shakeSeconds_ = std::max(0.0, shakeSeconds_ - deltaSeconds);
}

// ===========================================================================
// Screens
// ===========================================================================

void Renderer::drawMenu(double now) const {
    // Background: a few pieces drifting down the screen.
    struct DriftingPiece {
        PieceType type;
        float x;
        float speed; // pixels per second
        float phase; // pixels
    };
    const DriftingPiece drifting[] = {
        {PieceType::I, 60.0f, 38.0f, 0.0f},   {PieceType::T, 470.0f, 30.0f, 120.0f},
        {PieceType::S, 150.0f, 24.0f, 420.0f}, {PieceType::L, 400.0f, 44.0f, 560.0f},
        {PieceType::O, 500.0f, 34.0f, 300.0f}, {PieceType::Z, 40.0f, 28.0f, 680.0f},
        {PieceType::J, 300.0f, 20.0f, 220.0f}, {PieceType::T, 230.0f, 36.0f, 640.0f},
    };
    const float travel = static_cast<float>(WindowHeightPx) + 160.0f;
    for (const DriftingPiece& piece : drifting) {
        const float y = std::fmod(piece.phase + static_cast<float>(now) * piece.speed, travel)
                        - 80.0f;
        drawPieceCentered(piece.type, piece.x, y, 24.0f, 0.16f);
    }

    const float centerX = static_cast<float>(WindowWidthPx) / 2.0f;

    // Title: each letter in a piece color.
    const char* const title = "TETRIS";
    const PieceType letterColors[] = {PieceType::Z, PieceType::L, PieceType::O,
                                      PieceType::S, PieceType::I, PieceType::T};
    const ALLEGRO_FONT* font = titleFont_.get();
    const float titleWidth = static_cast<float>(al_get_text_width(font, title));
    float x = centerX - titleWidth / 2.0f;
    const float titleY = 100.0f;
    for (int i = 0; title[i] != '\0'; ++i) {
        const char letter[2] = {title[i], '\0'};
        al_draw_text(font, al_map_rgb(0, 0, 0), x + 4.0f, titleY + 4.0f, 0, letter);
        al_draw_text(font, pieceColor(letterColors[i]), x, titleY, 0, letter);
        x += static_cast<float>(al_get_text_width(font, letter));
    }

    if (blinkOn(now)) {
        al_draw_text(mediumFont_.get(), AccentColor, centerX, 210.0f, ALLEGRO_ALIGN_CENTRE,
                     StartPrompt);
    }

    if (!highScores_.empty()) {
        const std::string best = "BEST " + std::to_string(highScores_.front());
        al_draw_text(mediumFont_.get(), TextColor, centerX, 252.0f, ALLEGRO_ALIGN_CENTRE,
                     best.c_str());
    }

    // Controls, keys right-aligned against the actions.
    const float controlsTop = 320.0f;
    // Bottom edge fits 8 control rows (26 px each); it was 560 for 7 rows.
    drawPanel(70.0f, controlsTop, static_cast<float>(WindowWidthPx) - 70.0f, 586.0f);
    al_draw_text(mediumFont_.get(), LabelColor, centerX, controlsTop + 16.0f,
                 ALLEGRO_ALIGN_CENTRE, "CONTROLS");
    float rowY = controlsTop + 52.0f;
    for (const ControlHint& hint : Controls) {
        al_draw_text(mediumFont_.get(), TextColor, centerX - 12.0f, rowY, ALLEGRO_ALIGN_RIGHT,
                     hint.key);
        al_draw_text(mediumFont_.get(), LabelColor, centerX + 12.0f, rowY, ALLEGRO_ALIGN_LEFT,
                     hint.action);
        rowY += 26.0f;
    }

    al_draw_text(smallFont_.get(), LabelColor, centerX,
                 static_cast<float>(WindowHeightPx) - 30.0f, ALLEGRO_ALIGN_CENTRE,
                 "CSE3150 FINAL PROJECT");
}

void Renderer::drawPlayScreen(const Game& game, bool showPiece, bool grayedOut) const {
    // Shake only moves the board and effects; the sidebar stays still.
    float shakeX = 0.0f;
    float shakeY = 0.0f;
    if (game.getState() == GameState::Playing && shakeSeconds_ > 0.0) {
        // Deterministic wobble (no random numbers in a const function).
        const float strength = ShakePixels * static_cast<float>(shakeSeconds_ / ShakeSeconds);
        const float t = static_cast<float>(lastFrameTime_);
        shakeX = std::sin(t * 90.0f) * strength;
        shakeY = std::cos(t * 70.0f) * strength * 0.6f;
    }

    ALLEGRO_TRANSFORM shake;
    al_identity_transform(&shake);
    al_translate_transform(&shake, shakeX, shakeY);
    al_use_transform(&shake);

    drawBoard(game, showPiece, grayedOut);
    drawEffects();

    ALLEGRO_TRANSFORM identity;
    al_identity_transform(&identity);
    al_use_transform(&identity);

    drawSidebar(game);
}

void Renderer::drawPauseOverlay(double now) const {
    drawDim(0.8f);

    const float centerX = static_cast<float>(WindowWidthPx) / 2.0f;
    const float centerY = static_cast<float>(WindowHeightPx) / 2.0f;
    al_draw_text(titleFont_.get(), TextColor, centerX, centerY - 50.0f, ALLEGRO_ALIGN_CENTRE,
                 "PAUSED");
    if (blinkOn(now)) {
        al_draw_text(mediumFont_.get(), AccentColor, centerX, centerY + 20.0f,
                     ALLEGRO_ALIGN_CENTRE, ResumePrompt);
    }
}

void Renderer::drawGameOverOverlay(const Game& game, double now) const {
    drawDim(0.6f);
    drawPanel(40.0f, 50.0f, static_cast<float>(WindowWidthPx) - 40.0f, 600.0f);

    const float centerX = static_cast<float>(WindowWidthPx) / 2.0f;
    const int score = game.getScore();

    al_draw_text(titleFont_.get(), DangerColor, centerX, 70.0f, ALLEGRO_ALIGN_CENTRE,
                 "GAME OVER");

    al_draw_text(mediumFont_.get(), LabelColor, centerX, 146.0f, ALLEGRO_ALIGN_CENTRE,
                 "SCORE");
    al_draw_text(largeFont_.get(), TextColor, centerX, 170.0f, ALLEGRO_ALIGN_CENTRE,
                 std::to_string(score).c_str());

    const bool newBest = score > 0 && (highScores_.empty() || score >= highScores_.front());
    if (newBest && blinkOn(now)) {
        al_draw_text(mediumFont_.get(), AccentColor, centerX, 206.0f, ALLEGRO_ALIGN_CENTRE,
                     "NEW HIGH SCORE!");
    }

    const std::string details = "LEVEL " + std::to_string(game.getLevel()) + "   LINES " +
                                std::to_string(game.getLinesCleared());
    al_draw_text(mediumFont_.get(), TextColor, centerX, 244.0f, ALLEGRO_ALIGN_CENTRE,
                 details.c_str());

    if (!highScores_.empty()) {
        const float top = 290.0f;
        const float rowHeight = 28.0f;
        drawPanel(130.0f, top, static_cast<float>(WindowWidthPx) - 130.0f,
                  top + 52.0f + rowHeight * static_cast<float>(highScores_.size()));
        al_draw_text(mediumFont_.get(), LabelColor, centerX, top + 16.0f, ALLEGRO_ALIGN_CENTRE,
                     "HIGH SCORES");

        // Highlight this game's score the first time it appears in the list.
        bool highlighted = false;
        for (std::size_t i = 0; i < highScores_.size(); ++i) {
            const bool isThisGame = !highlighted && score > 0 && highScores_[i] == score;
            highlighted = highlighted || isThisGame;
            const ALLEGRO_COLOR color = isThisGame ? AccentColor : TextColor;
            const float y = top + 48.0f + rowHeight * static_cast<float>(i);
            const std::string rank = std::to_string(i + 1) + ".";
            al_draw_text(mediumFont_.get(), color, 170.0f, y, ALLEGRO_ALIGN_LEFT, rank.c_str());
            al_draw_text(mediumFont_.get(), color, static_cast<float>(WindowWidthPx) - 170.0f, y,
                         ALLEGRO_ALIGN_RIGHT, std::to_string(highScores_[i]).c_str());
        }
    }

    if (blinkOn(now)) {
        al_draw_text(mediumFont_.get(), AccentColor, centerX, 560.0f, ALLEGRO_ALIGN_CENTRE,
                     RestartPrompt);
    }
}

// ===========================================================================
// Play screen parts
// ===========================================================================

void Renderer::drawBoard(const Game& game, bool showPiece, bool grayedOut) const {
    const float left = BoardOriginX;
    const float top = BoardOriginY;
    const float right = left + static_cast<float>(BoardPixelWidth);
    const float bottom = top + static_cast<float>(BoardPixelHeight);
    const float cell = static_cast<float>(CellSizePx);

    al_draw_filled_rectangle(left, top, right, bottom, BoardColor);
    for (int column = 1; column < BoardWidth; ++column) {
        const float x = left + static_cast<float>(column) * cell + 0.5f;
        al_draw_line(x, top, x, bottom, GridLineColor, 1.0f);
    }
    for (int row = 1; row < BoardHeight; ++row) {
        const float y = top + static_cast<float>(row) * cell + 0.5f;
        al_draw_line(left, y, right, y, GridLineColor, 1.0f);
    }

    // Locked cells. Hidden rows are skipped.
    const BoardGrid& grid = game.getGrid();
    for (int row = BoardHiddenRows; row < BoardTotalHeight; ++row) {
        for (int column = 0; column < BoardWidth; ++column) {
            const PieceType type = grid[row][column];
            if (type == PieceType::Empty) {
                continue;
            }
            const ALLEGRO_COLOR color =
                grayedOut ? mix(grayscale(pieceColor(type)), BoardColor, 0.35f) : pieceColor(type);
            drawBlock(cellLeft(column), cellTop(row), cell, color);
        }
    }

    if (!showPiece) {
        return;
    }

    const ActivePiece& piece = game.getActivePiece();
    if (piece.type == PieceType::Empty || piece.type == PieceType::Count) {
        return;
    }
    const RotationShape& shape = getShape(piece.type, piece.rotationState);
    const ALLEGRO_COLOR color = pieceColor(piece.type);

    // Ghost first so the real piece covers it when they overlap.
    const GridPos ghost = game.getGhostPosition();
    for (const GridPos& offset : shape) {
        const int column = ghost.x + offset.x;
        const int row = ghost.y + offset.y;
        if (!isVisibleRow(row)) {
            continue;
        }
        const float x = cellLeft(column);
        const float y = cellTop(row);
        al_draw_filled_rectangle(x, y, x + cell, y + cell, withAlpha(color, 0.12f));
        al_draw_rectangle(x + 2.0f, y + 2.0f, x + cell - 2.0f, y + cell - 2.0f,
                          withAlpha(color, 0.6f), 2.0f);
    }

    for (const GridPos& offset : shape) {
        const int column = piece.position.x + offset.x;
        const int row = piece.position.y + offset.y;
        if (!isVisibleRow(row)) {
            continue;
        }
        drawBlock(cellLeft(column), cellTop(row), cell, color);
    }
}

void Renderer::drawSidebar(const Game& game) const {
    const ALLEGRO_FONT* font = mediumFont_.get();

    // Divider between the playfield and the sidebar.
    al_draw_line(SidebarLeft + 0.5f, 0.0f, SidebarLeft + 0.5f,
                 static_cast<float>(WindowHeightPx), PanelBorderColor, 1.0f);

    // Hold.
    al_draw_text(font, LabelColor, PanelLeft, HoldLabelY, 0, "HOLD");
    drawPanel(PanelLeft, HoldTop, PanelRight, HoldBottom);
    if (const std::optional<PieceType> held = game.getHeldPiece()) {
        drawPieceCentered(*held, PanelCenterX, (HoldTop + HoldBottom) / 2.0f, PreviewCellLarge);
    }

    // Next queue: the first piece large, the rest smaller.
    al_draw_text(font, LabelColor, PanelLeft, NextLabelY, 0, "NEXT");
    drawPanel(PanelLeft, NextTop, PanelRight, NextBottom);
    const std::vector<PieceType>& queue = game.getNextQueue();
    const std::size_t shown = std::min(queue.size(), static_cast<std::size_t>(NextQueueSize));
    for (std::size_t i = 0; i < shown; ++i) {
        if (i == 0) {
            drawPieceCentered(queue[i], PanelCenterX, NextTop + NextFirstSlotHeight / 2.0f,
                              PreviewCellLarge);
        } else {
            const float slotTop = NextTop + NextFirstSlotHeight +
                                  NextSlotHeight * static_cast<float>(i - 1);
            drawPieceCentered(queue[i], PanelCenterX, slotTop + NextSlotHeight / 2.0f,
                              PreviewCellSmall);
        }
    }

    // Score, level, lines.
    drawPanel(PanelLeft, StatsTop, PanelRight, StatsBottom);
    const struct {
        const char* name;
        int amount;
    } stats[] = {
        {"SCORE", game.getScore()},
        {"LEVEL", game.getLevel()},
        {"LINES", game.getLinesCleared()},
    };
    float y = StatsTop + 14.0f;
    for (const auto& stat : stats) {
        al_draw_text(font, LabelColor, PanelLeft + 12.0f, y, 0, stat.name);
        al_draw_text(font, TextColor, PanelRight - 12.0f, y + lineHeight(font) + 6.0f,
                     ALLEGRO_ALIGN_RIGHT, std::to_string(stat.amount).c_str());
        y += StatsRowHeight;
    }
}

void Renderer::drawEffects() const {
    for (const std::unique_ptr<Effect>& effect : effects_) {
        effect->draw();
    }
}

} // namespace tetris
