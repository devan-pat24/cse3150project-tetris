#include "Tetromino.h"
#include <stdexcept>

namespace tetris {

// Each row contains the four cells for one rotation: 0, R, 2, L.
// Coordinates are relative to the top-left of the piece's rotation box.
const RotationShape& getShape(PieceType type, int rotationState) {
    static const RotationTable i = {{
        {{{0,1}, {1,1}, {2,1}, {3,1}}},
        {{{2,0}, {2,1}, {2,2}, {2,3}}},
        {{{0,2}, {1,2}, {2,2}, {3,2}}},
        {{{1,0}, {1,1}, {1,2}, {1,3}}}
    }};
    static const RotationTable o = {{
        {{{1,0}, {2,0}, {1,1}, {2,1}}},
        {{{1,0}, {2,0}, {1,1}, {2,1}}},
        {{{1,0}, {2,0}, {1,1}, {2,1}}},
        {{{1,0}, {2,0}, {1,1}, {2,1}}}
    }};
    static const RotationTable t = {{
        {{{1,0}, {0,1}, {1,1}, {2,1}}},
        {{{1,0}, {1,1}, {2,1}, {1,2}}},
        {{{0,1}, {1,1}, {2,1}, {1,2}}},
        {{{1,0}, {0,1}, {1,1}, {1,2}}}
    }};
    static const RotationTable s = {{
        {{{1,0}, {2,0}, {0,1}, {1,1}}},
        {{{1,0}, {1,1}, {2,1}, {2,2}}},
        {{{1,1}, {2,1}, {0,2}, {1,2}}},
        {{{0,0}, {0,1}, {1,1}, {1,2}}}
    }};
    static const RotationTable z = {{
        {{{0,0}, {1,0}, {1,1}, {2,1}}},
        {{{2,0}, {1,1}, {2,1}, {1,2}}},
        {{{0,1}, {1,1}, {1,2}, {2,2}}},
        {{{1,0}, {0,1}, {1,1}, {0,2}}}
    }};
    static const RotationTable j = {{
        {{{0,0}, {0,1}, {1,1}, {2,1}}},
        {{{1,0}, {2,0}, {1,1}, {1,2}}},
        {{{0,1}, {1,1}, {2,1}, {2,2}}},
        {{{1,0}, {1,1}, {0,2}, {1,2}}}
    }};
    static const RotationTable l = {{
        {{{2,0}, {0,1}, {1,1}, {2,1}}},
        {{{1,0}, {1,1}, {1,2}, {2,2}}},
        {{{0,1}, {1,1}, {2,1}, {0,2}}},
        {{{0,0}, {1,0}, {1,1}, {1,2}}}
    }};

    if (rotationState < 0 || rotationState >= kRotationStates) {
        throw std::out_of_range("Invalid rotation state");
    }
    switch (type) {
        case PieceType::I: return i[rotationState];
        case PieceType::O: return o[rotationState];
        case PieceType::T: return t[rotationState];
        case PieceType::S: return s[rotationState];
        case PieceType::Z: return z[rotationState];
        case PieceType::J: return j[rotationState];
        case PieceType::L: return l[rotationState];
        default: throw std::invalid_argument("Not a tetromino");
    }
}

// SRS reference: https://tetris.wiki/Super_Rotation_System
// The reference uses positive y upwards, so its y offsets are reversed here.
KickTable getWallKicks(PieceType type, int from, int to) {
    if (type == PieceType::I) {
        if ((from == 0 && to == 1) || (from == 3 && to == 2))
            return {{{0,0}, {-2,0}, {1,0}, {-2,1}, {1,-2}}};
        if ((from == 1 && to == 0) || (from == 2 && to == 3))
            return {{{0,0}, {2,0}, {-1,0}, {2,-1}, {-1,2}}};
        if ((from == 1 && to == 2) || (from == 0 && to == 3))
            return {{{0,0}, {-1,0}, {2,0}, {-1,-2}, {2,1}}};
        if ((from == 2 && to == 1) || (from == 3 && to == 0))
            return {{{0,0}, {1,0}, {-2,0}, {1,2}, {-2,-1}}};
    } else if (type != PieceType::O) {
        if ((from == 0 && to == 1) || (from == 2 && to == 1))
            return {{{0,0}, {-1,0}, {-1,-1}, {0,2}, {-1,2}}};
        if ((from == 1 && to == 0) || (from == 1 && to == 2))
            return {{{0,0}, {1,0}, {1,1}, {0,-2}, {1,-2}}};
        if ((from == 2 && to == 3) || (from == 0 && to == 3))
            return {{{0,0}, {1,0}, {1,-1}, {0,2}, {1,2}}};
        if ((from == 3 && to == 2) || (from == 3 && to == 0))
            return {{{0,0}, {-1,0}, {-1,1}, {0,-2}, {-1,-2}}};
    }
    // O does not change its occupied cells when rotated.
    return {{{0,0}, {0,0}, {0,0}, {0,0}, {0,0}}};
}

} // namespace tetris
