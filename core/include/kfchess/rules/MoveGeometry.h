#pragma once

#include "kfchess/model/Position.h"
#include "kfchess/model/Types.h"

namespace kfchess {

// Is src -> dest a legal direction and distance for this kind of piece?
// Looks only at the shape of the move, not at pieces standing in the way.
// isCapture: whether a piece stands on dest (pawns move differently then).
bool isDirectionValid(PieceType type, Color color, Position src, Position dest, bool isCapture,
                      int boardHeight);

}  // namespace kfchess
