#pragma once

#include <iosfwd>
#include <string_view>

namespace kfchess {

// "enum class" (scoped enum) instead of a plain enum: the values don't leak
// into the surrounding namespace, and they don't silently convert to int.
// You must write State::Idle, never just Idle.

// What a piece is doing right now. Same values as the Java State enum.
enum class State {
    Captured,
    Idle,
    Moving,
    Jumping,
    LongRest,
    ShortRest,
};

// Why a move request was accepted or refused. Same values as the Java MoveStatus enum.
enum class MoveStatus {
    Success,
    OutOfBounds,
    SameColorOccupied,
    InvalidMove,
    PieceAlreadyInMotion,
    GameOver,
    AnotherPieceMoving,
};

// The answer to a move request. In Java this was MoveRequest(reason, isValid),
// but isValid was always (reason == SUCCESS), so here it is computed instead of
// stored: two fields that must agree are a bug waiting to happen.
struct MoveResult {
    MoveStatus status = MoveStatus::InvalidMove;

    constexpr bool isValid() const { return status == MoveStatus::Success; }

    friend constexpr bool operator==(const MoveResult&, const MoveResult&) = default;
};

// Readable names, used in logs and in test failure messages.
std::string_view toString(State state);
std::string_view toString(MoveStatus status);

std::ostream& operator<<(std::ostream& os, State state);
std::ostream& operator<<(std::ostream& os, MoveStatus status);

}  // namespace kfchess
