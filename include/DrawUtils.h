// DrawUtils.h
// Person B: small drawing helpers shared by Renderer and the effects:
// color math, board-to-pixel conversion and the beveled block style.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#ifndef TETRIS_DRAW_UTILS_H
#define TETRIS_DRAW_UTILS_H

#include <allegro5/allegro.h>

#include "Constants.h"

namespace tetris {

// ---------------------------------------------------------------------------
// Colors
// ---------------------------------------------------------------------------

// Allegro's default blender expects premultiplied alpha, so a see-through
// color has to scale r, g and b by alpha too. Use this for any alpha < 1.
ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR color, float alpha);

// Linear blend: t = 0 gives a, t = 1 gives b.
ALLEGRO_COLOR mix(ALLEGRO_COLOR a, ALLEGRO_COLOR b, float t);

// Same brightness, no hue (used for the board after game over).
ALLEGRO_COLOR grayscale(ALLEGRO_COLOR color);

ALLEGRO_COLOR pieceColor(PieceType type);

// ---------------------------------------------------------------------------
// Board coordinates
// ---------------------------------------------------------------------------

// The playfield fills the left of the window; the sidebar sits to its right.
const float BoardOriginX = 0.0f;
const float BoardOriginY = 0.0f;

// Top-left pixel of a board cell. gridRow counts the hidden rows too, as
// Game's grid does; hidden rows map to negative y (off screen).
float cellLeft(int column);
float cellTop(int gridRow);

bool isVisibleRow(int gridRow);

// ---------------------------------------------------------------------------
// Blocks and pieces
// ---------------------------------------------------------------------------

// One beveled square: lighter top/left edges, darker bottom/right edges.
void drawBlock(float x, float y, float size, ALLEGRO_COLOR color, float alpha = 1.0f);

// A whole piece in spawn rotation, centered on (centerX, centerY). Used by
// the hold box, the next queue and the menu background.
void drawPieceCentered(PieceType type, float centerX, float centerY, float cellSize,
                       float alpha = 1.0f);

} // namespace tetris

#endif // TETRIS_DRAW_UTILS_H
