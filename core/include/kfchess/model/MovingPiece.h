#pragma once

#include "kfchess/model/Position.h"

#include <optional>

namespace kfchess {

// A timed action of one piece: a move, a jump or a rest.
// Holds the piece's id, not a pointer: if the piece is captured meanwhile,
// the id simply stops matching, instead of leaving a dangling pointer.
struct MovingPiece {
    int pieceId = -1;
    std::optional<Position> destination;  // empty for a rest
    int timeLeftMs = 0;
    bool isJump = false;

    void decrementTimeLeft(int deltaMs) { timeLeftMs -= deltaMs; }
    bool isTimeUp() const { return timeLeftMs <= 0; }
};

}  // namespace kfchess
