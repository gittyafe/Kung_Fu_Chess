#include "kfchess/Types.h"

#include <ostream>

namespace kfchess {

// A switch with no "default:" over an enum class lets the compiler warn
// (-Wswitch) if a new value is added to the enum and not handled here.

std::string_view toString(State state) {
    switch (state) {
        case State::Captured:  return "Captured";
        case State::Idle:      return "Idle";
        case State::Moving:    return "Moving";
        case State::Jumping:   return "Jumping";
        case State::LongRest:  return "LongRest";
        case State::ShortRest: return "ShortRest";
    }
    return "Unknown";
}

std::string_view toString(MoveStatus status) {
    switch (status) {
        case MoveStatus::Success:              return "Success";
        case MoveStatus::OutOfBounds:          return "OutOfBounds";
        case MoveStatus::SameColorOccupied:    return "SameColorOccupied";
        case MoveStatus::InvalidMove:          return "InvalidMove";
        case MoveStatus::PieceAlreadyInMotion: return "PieceAlreadyInMotion";
        case MoveStatus::GameOver:             return "GameOver";
        case MoveStatus::AnotherPieceMoving:   return "AnotherPieceMoving";
    }
    return "Unknown";
}

std::ostream& operator<<(std::ostream& os, State state) {
    return os << toString(state);
}

std::ostream& operator<<(std::ostream& os, MoveStatus status) {
    return os << toString(status);
}

}  // namespace kfchess
