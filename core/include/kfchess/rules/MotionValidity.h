#pragma once

#include "kfchess/model/Board.h"
#include "kfchess/model/Piece.h"
#include "kfchess/model/Position.h"

namespace kfchess {

// Can this piece move from its square to dest on this board?
// Checks the move's shape, the path for sliding pieces (rook, bishop, queen)
// and the skipped square of a pawn's double step.
// Doesn't check bounds, colors on dest or the piece's state: GameEngine does.
bool isValidMove(const Board& board, const Piece& piece, Position dest);

}  // namespace kfchess
