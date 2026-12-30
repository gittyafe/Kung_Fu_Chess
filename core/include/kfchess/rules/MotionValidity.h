#pragma once

#include "kfchess/model/Board.h"
#include "kfchess/model/Piece.h"
#include "kfchess/model/Position.h"

#include <optional>

namespace kfchess {

// Can this piece move from its square to dest on this board?
// Checks the move's shape, the path for sliding pieces (rook, bishop, queen)
// and the skipped square of a pawn's double step.
// Doesn't check bounds, colors on dest or the piece's state: GameEngine does.
bool isValidMove(const Board& board, const Piece& piece, Position dest);

// Is every square strictly between src and dest empty? They must share a row,
// column or diagonal. A piece on `ignored` doesn't count.
bool isPathClear(const Board& board, Position src, Position dest,
                 std::optional<Position> ignored = std::nullopt);

}  // namespace kfchess
