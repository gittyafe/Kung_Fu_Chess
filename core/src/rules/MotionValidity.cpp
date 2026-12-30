#include "kfchess/rules/MotionValidity.h"

#include "kfchess/rules/MoveGeometry.h"

#include <cstdlib>

namespace kfchess {

namespace {

// -1, 0 or 1, like Java's Integer.compare.
int sign(int value) {
    return (value > 0) - (value < 0);
}

// A pawn's double step also needs the square it jumps over to be empty.
bool isPawnDoubleStepClear(const Board& board, const Piece& pawn, Position src, Position dest) {
    if (std::abs(dest.row - src.row) != 2) {
        return true;
    }
    return board.pieceAt(Position{src.row + forwardDirection(pawn.color()), src.column}) == nullptr;
}

}  // namespace

bool isPathClear(const Board& board, Position src, Position dest, std::optional<Position> ignored) {
    const int stepRow = sign(dest.row - src.row);
    const int stepCol = sign(dest.column - src.column);

    for (Position current{src.row + stepRow, src.column + stepCol}; current != dest;
         current.row += stepRow, current.column += stepCol) {
        if (current != ignored && board.pieceAt(current) != nullptr) {
            return false;
        }
    }
    return true;
}

bool isValidMove(const Board& board, const Piece& piece, Position dest) {
    if (!piece.isOnBoard()) {
        return false;
    }
    const Position src = *piece.square();
    const bool isCapture = board.pieceAt(dest) != nullptr;

    if (!isDirectionValid(piece.type(), piece.color(), src, dest, isCapture, board.height())) {
        return false;
    }
    if (slides(piece.type()) && !isPathClear(board, src, dest)) {
        return false;
    }
    if (piece.type() == PieceType::Pawn && !isPawnDoubleStepClear(board, piece, src, dest)) {
        return false;
    }
    return true;
}

}  // namespace kfchess
