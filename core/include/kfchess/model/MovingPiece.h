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
    int durationMs = 0;  // the full length, for progress bars and animation

    void decrementTimeLeft(int deltaMs) { timeLeftMs -= deltaMs; }
    bool isTimeUp() const { return timeLeftMs <= 0; }

    // 0 at the start, 1 when the time is up.
    float progress() const {
        if (durationMs <= 0) return 1.0f;
        const float done = static_cast<float>(durationMs - timeLeftMs) / static_cast<float>(durationMs);
        return done < 0.0f ? 0.0f : (done > 1.0f ? 1.0f : done);
    }
};

}  // namespace kfchess
