// Constants.h
// Shared compile-time constants for the Tetris remake.
// Agreed by the team before individual work began (Person A/B/C all include this).
//
// AI-ASSISTANCE NOTE: Drafted with AI assistance per professor's approval, for
// boilerplate constants/enums only. Reviewed and adopted by the team.

#ifndef TETRIS_CONSTANTS_H
#define TETRIS_CONSTANTS_H

#include <allegro5/allegro.h>
#include <array>
#include <cstddef>

namespace tetris {

// ---------------------------------------------------------------------------
// Board dimensions
// ---------------------------------------------------------------------------

// Visible playfield is the classic 10 wide x 20 tall.
inline constexpr int kBoardWidth  = 10;
inline constexpr int kBoardHeight = 20;

// Most implementations keep a few hidden rows above row 0 so pieces can
// spawn and rotate near the top without clipping. Person A's Board can
// decide whether to use this; it's here so everyone agrees on the number.
inline constexpr int kBoardHiddenRows = 2;
inline constexpr int kBoardTotalHeight = kBoardHeight + kBoardHiddenRows;

// ---------------------------------------------------------------------------
// Rendering
// ---------------------------------------------------------------------------

inline constexpr int kCellSizePx = 32;

inline constexpr int kBoardPixelWidth  = kBoardWidth  * kCellSizePx;
inline constexpr int kBoardPixelHeight = kBoardHeight * kCellSizePx;

// Window size: playfield + a sidebar for next queue / hold / score.
inline constexpr int kSidebarWidthPx = 220;
inline constexpr int kWindowWidthPx  = kBoardPixelWidth + kSidebarWidthPx;
inline constexpr int kWindowHeightPx = kBoardPixelHeight;

// ---------------------------------------------------------------------------
// Gameplay / timing
// ---------------------------------------------------------------------------

inline constexpr double kTickRateHz = 60.0; // fixed-timestep loop target
inline constexpr int    kNextQueueSize = 5; // pieces visible in the "next" panel

// Lines cleared needed to advance a level (tune later; placeholder agreed value).
inline constexpr int kLinesPerLevel = 10;

// ---------------------------------------------------------------------------
// Piece types & colors
// ---------------------------------------------------------------------------

// The 7 standard tetrominoes, plus a sentinel for "empty cell".
enum class PieceType {
    Empty = 0,
    I,
    O,
    T,
    S,
    Z,
    J,
    L,
    Count // keep last; useful for array sizing / loops
};

inline constexpr std::size_t kPieceTypeCount =
    static_cast<std::size_t>(PieceType::Count);

// One color per piece type, indexed by static_cast<size_t>(PieceType).
// Index 0 (Empty) is unused for drawing but kept for safe indexing.
// Person B owns final visual polish; these are the agreed placeholder colors.
inline const std::array<ALLEGRO_COLOR, kPieceTypeCount>& PieceColors() {
    static const std::array<ALLEGRO_COLOR, kPieceTypeCount> colors = {
        al_map_rgb(0, 0, 0),       // Empty
        al_map_rgb(0, 240, 240),   // I - cyan
        al_map_rgb(240, 240, 0),   // O - yellow
        al_map_rgb(160, 0, 240),   // T - purple
        al_map_rgb(0, 240, 0),     // S - green
        al_map_rgb(240, 0, 0),     // Z - red
        al_map_rgb(0, 0, 240),     // J - blue
        al_map_rgb(240, 160, 0),   // L - orange
    };
    return colors;
}

} // namespace tetris

#endif // TETRIS_CONSTANTS_H
