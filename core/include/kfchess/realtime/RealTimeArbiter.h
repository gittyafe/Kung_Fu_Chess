#pragma once

#include "kfchess/model/MovingPiece.h"
#include "kfchess/model/Piece.h"
#include "kfchess/model/Position.h"

#include <optional>
#include <vector>

namespace kfchess {

// Timings of the real-time rules, in milliseconds. Public so the renderer
// can animate with the same numbers.
inline constexpr int kMsPerCell = 1000;
inline constexpr int kJumpMs = 1000;
inline constexpr int kShortRestMs = 1000;  // after a jump
inline constexpr int kLongRestMs = 4000;   // after a move

// Keeps the timers of every piece that is moving, jumping or resting,
// and reports which ones ran out when time advances.
class RealTimeArbiter {
public:
    // Each of these sets the piece's state and starts its timer.
    void startMotion(Piece& piece, Position destination, int distanceCells);
    void startJump(Piece& piece);
    void startShortRest(Piece& piece);
    void startLongRest(Piece& piece);

    bool hasActiveMotion() const { return !motions_.empty(); }
    bool hasActiveJump() const { return !jumps_.empty(); }

    // The move or jump the piece is doing right now, or nullptr (rests don't count).
    const MovingPiece* activeMotionOf(int pieceId) const;

    // Any timer of the piece: move, jump or rest. nullptr when it is idle.
    const MovingPiece* timerOf(int pieceId) const;

    // Advances all timers. Returns the timers that ran out: moves first,
    // then jumps, then rests (the same order as the Java version).
    std::vector<MovingPiece> advance(int deltaMs);

    // The shortest time left on any timer; nullopt if there are none.
    std::optional<int> msUntilNextTimer() const;

private:
    void startRest(Piece& piece, State state, int restMs);

    std::vector<MovingPiece> motions_;
    std::vector<MovingPiece> jumps_;
    std::vector<MovingPiece> rests_;
};

}  // namespace kfchess
