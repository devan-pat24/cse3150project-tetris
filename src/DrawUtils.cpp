// DrawUtils.cpp
// Person B: see DrawUtils.h.
//
// AI-ASSISTANCE NOTE: Written with AI assistance at Person B's request.

#include "DrawUtils.h"

#include <algorithm>

#include <allegro5/allegro_primitives.h>

#include "Tetromino.h"

namespace tetris {

ALLEGRO_COLOR withAlpha(ALLEGRO_COLOR color, float alpha) {
    const float a = std::clamp(alpha, 0.0f, 1.0f);
    return al_map_rgba_f(color.r * a, color.g * a, color.b * a, color.a * a);
}

ALLEGRO_COLOR mix(ALLEGRO_COLOR a, ALLEGRO_COLOR b, float t) {
    return al_map_rgba_f(a.r + (b.r - a.r) * t,
                         a.g + (b.g - a.g) * t,
                         a.b + (b.b - a.b) * t,
                         a.a + (b.a - a.a) * t);
}

ALLEGRO_COLOR grayscale(ALLEGRO_COLOR color) {
    // Standard luma weights: green looks brightest to the eye, blue darkest.
    const float luma = 0.299f * color.r + 0.587f * color.g + 0.114f * color.b;
    return al_map_rgba_f(luma, luma, luma, color.a);
}

ALLEGRO_COLOR pieceColor(PieceType type) {
    return PieceColors()[static_cast<std::size_t>(type)];
}

float cellLeft(int column) {
    return BoardOriginX + static_cast<float>(column * CellSizePx);
}

float cellTop(int gridRow) {
    return BoardOriginY + static_cast<float>((gridRow - BoardHiddenRows) * CellSizePx);
}

bool isVisibleRow(int gridRow) {
    return gridRow >= BoardHiddenRows && gridRow < BoardTotalHeight;
}

void drawBlock(float x, float y, float size, ALLEGRO_COLOR color, float alpha) {
    const ALLEGRO_COLOR white = al_map_rgb(255, 255, 255);
    const ALLEGRO_COLOR black = al_map_rgb(0, 0, 0);
    const ALLEGRO_COLOR body = withAlpha(color, alpha);
    const ALLEGRO_COLOR light = withAlpha(mix(color, white, 0.45f), alpha);
    const ALLEGRO_COLOR dark = withAlpha(mix(color, black, 0.45f), alpha);
    const float bevel = std::max(2.0f, size / 8.0f);

    al_draw_filled_rectangle(x, y, x + size, y + size, body);
    // Shadow first, then highlight, so the top-right and bottom-left
    // corners split evenly between them.
    al_draw_filled_rectangle(x, y + size - bevel, x + size, y + size, dark);
    al_draw_filled_rectangle(x + size - bevel, y, x + size, y + size, dark);
    al_draw_filled_rectangle(x, y, x + size - bevel, y + bevel, light);
    al_draw_filled_rectangle(x, y, x + bevel, y + size - bevel, light);
}

void drawPieceCentered(PieceType type, float centerX, float centerY, float cellSize,
                       float alpha) {
    if (type == PieceType::Empty || type == PieceType::Count) {
        return;
    }

    const RotationShape& shape = getShape(type, 0);

    // Center on the occupied cells, not on the 4x4 rotation box, so an
    // O piece and an I piece both sit in the middle of their slot.
    int minX = shape[0].x;
    int maxX = shape[0].x;
    int minY = shape[0].y;
    int maxY = shape[0].y;
    for (const GridPos& cell : shape) {
        minX = std::min(minX, cell.x);
        maxX = std::max(maxX, cell.x);
        minY = std::min(minY, cell.y);
        maxY = std::max(maxY, cell.y);
    }

    const float width = static_cast<float>(maxX - minX + 1) * cellSize;
    const float height = static_cast<float>(maxY - minY + 1) * cellSize;
    const float left = centerX - width / 2.0f;
    const float top = centerY - height / 2.0f;

    for (const GridPos& cell : shape) {
        drawBlock(left + static_cast<float>(cell.x - minX) * cellSize,
                  top + static_cast<float>(cell.y - minY) * cellSize,
                  cellSize, pieceColor(type), alpha);
    }
}

} // namespace tetris
