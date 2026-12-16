#include "kfchess/rules/MoveGeometry.h"

#include <cstdlib>

namespace kfchess {

namespace {  // helpers visible only in this file (Java: private static)

bool isRookGeometry(Position src, Position dest) {
    return src.row == dest.row || src.column == dest.column;
}

bool isBishopGeometry(int dr, int dc) {
    return dr == dc;
}

// White pawns move up (row decreases), black pawns move down.
int forwardDirection(Color color) {
    return color == Color::White ? -1 : 1;
}

bool isPawnGeometry(Color color, Position src, Position dest, int dc, bool isCapture,
                    int boardHeight) {
    const int requiredDir = forwardDirection(color);
    const int actualDir = dest.row - src.row;
    const int startRow = color == Color::White ? boardHeight - 2 : 1;

    if (src.column == dest.column) {
        if (isCapture) {
            return false;  // pawns can't capture straight ahead
        }
        return actualDir == requiredDir || (actualDir == 2 * requiredDir && src.row == startRow);
    }
    return dc == 1 && actualDir == requiredDir && isCapture;
}

}  // namespace

bool isDirectionValid(PieceType type, Color color, Position src, Position dest, bool isCapture,
                      int boardHeight) {
    const int dr = std::abs(dest.row - src.row);
    const int dc = std::abs(dest.column - src.column);

    switch (type) {
        case PieceType::Rook:   return isRookGeometry(src, dest);
        case PieceType::Bishop: return isBishopGeometry(dr, dc);
        case PieceType::Queen:  return isRookGeometry(src, dest) || isBishopGeometry(dr, dc);
        case PieceType::King:   return dr <= 1 && dc <= 1;
        case PieceType::Knight: return (dr == 1 && dc == 2) || (dr == 2 && dc == 1);
        case PieceType::Pawn:   return isPawnGeometry(color, src, dest, dc, isCapture, boardHeight);
    }
    return false;
}

}  // namespace kfchess
