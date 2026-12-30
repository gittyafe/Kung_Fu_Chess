#pragma once

#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

namespace kfchess {

// White pawns move up (row decreases), black pawns move down.
constexpr int forwardDirection(Color color) { return color == Color::White ? -1 : 1; }

// The row of a player's back rank, and the far row where their pawns promote.
constexpr int homeRow(Color color, int boardHeight) { return color == Color::White ? boardHeight - 1 : 0; }
constexpr int promotionRow(Color color, int boardHeight) { return homeRow(opposite(color), boardHeight); }

// Rooks, bishops and queens: they need every square on the way to be empty.
constexpr bool slides(PieceType type) {
    return type == PieceType::Rook || type == PieceType::Bishop || type == PieceType::Queen;
}

// Is src -> dest a legal direction and distance for this kind of piece?
// Looks only at the shape of the move, not at pieces standing in the way.
// isCapture: whether a piece stands on dest (pawns move differently then).
bool isDirectionValid(PieceType type, Color color, Position src, Position dest, bool isCapture,
                      int boardHeight);

}  // namespace kfchess
