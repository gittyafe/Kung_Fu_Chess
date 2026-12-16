#include "kfchess/realtime/RealTimeArbiter.h"

#include <algorithm>

namespace kfchess {

namespace {

// Advances one list of timers, moves the finished ones into `finished`.
void advanceList(std::vector<MovingPiece>& timers, int deltaMs,
                 std::vector<MovingPiece>& finished) {
    for (MovingPiece& timer : timers) {
        timer.decrementTimeLeft(deltaMs);
        if (timer.isTimeUp()) {
            finished.push_back(timer);
        }
    }
    std::erase_if(timers, [](const MovingPiece& timer) { return timer.isTimeUp(); });
}

const MovingPiece* findByPiece(const std::vector<MovingPiece>& timers, int pieceId) {
    const auto it = std::ranges::find(timers, pieceId, &MovingPiece::pieceId);
    return it != timers.end() ? &*it : nullptr;
}

}  // namespace

void RealTimeArbiter::startMotion(Piece& piece, Position destination, int distanceCells) {
    piece.setState(State::Moving);
    motions_.push_back({.pieceId = piece.id(),
                        .destination = destination,
                        .timeLeftMs = distanceCells * kMsPerCell,
                        .isJump = false,
                        .durationMs = distanceCells * kMsPerCell});
}

void RealTimeArbiter::startJump(Piece& piece) {
    piece.setState(State::Jumping);
    jumps_.push_back({.pieceId = piece.id(),
                      .destination = piece.square(),  // a jump lands where it started
                      .timeLeftMs = kJumpMs,
                      .isJump = true,
                      .durationMs = kJumpMs});
}

void RealTimeArbiter::startShortRest(Piece& piece) {
    piece.setState(State::ShortRest);
    rests_.push_back(
        {.pieceId = piece.id(),
         .destination = std::nullopt,
         .timeLeftMs = kShortRestMs,
         .isJump = false,
         .durationMs = kShortRestMs});
}

void RealTimeArbiter::startLongRest(Piece& piece) {
    piece.setState(State::LongRest);
    rests_.push_back(
        {.pieceId = piece.id(),
         .destination = std::nullopt,
         .timeLeftMs = kLongRestMs,
         .isJump = false,
         .durationMs = kLongRestMs});
}

const MovingPiece* RealTimeArbiter::activeMotionOf(int pieceId) const {
    if (const MovingPiece* motion = findByPiece(motions_, pieceId)) {
        return motion;
    }
    return findByPiece(jumps_, pieceId);
}

const MovingPiece* RealTimeArbiter::timerOf(int pieceId) const {
    if (const MovingPiece* motion = activeMotionOf(pieceId)) {
        return motion;
    }
    return findByPiece(rests_, pieceId);
}

std::vector<MovingPiece> RealTimeArbiter::advance(int deltaMs) {
    std::vector<MovingPiece> finished;
    advanceList(motions_, deltaMs, finished);
    advanceList(jumps_, deltaMs, finished);
    advanceList(rests_, deltaMs, finished);
    return finished;
}

std::optional<int> RealTimeArbiter::msUntilNextTimer() const {
    std::optional<int> soonest;
    for (const auto* timers : {&motions_, &jumps_, &rests_}) {
        for (const MovingPiece& timer : *timers) {
            if (!soonest || timer.timeLeftMs < *soonest) {
                soonest = timer.timeLeftMs;
            }
        }
    }
    return soonest;
}

}  // namespace kfchess
