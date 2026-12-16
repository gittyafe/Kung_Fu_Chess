#include "kfchess/model/Types.h"

#include <cctype>
#include <ostream>

namespace kfchess {

char toChar(Color color) {
    return color == Color::White ? 'w' : 'b';
}

char toChar(PieceType type) {
    switch (type) {
        case PieceType::King:   return 'K';
        case PieceType::Queen:  return 'Q';
        case PieceType::Rook:   return 'R';
        case PieceType::Bishop: return 'B';
        case PieceType::Knight: return 'N';
        case PieceType::Pawn:   return 'P';
    }
    return '?';
}

std::optional<Color> colorFromChar(char c) {
    // std::tolower is undefined for negative chars, hence the unsigned char cast.
    switch (std::tolower(static_cast<unsigned char>(c))) {
        case 'w': return Color::White;
        case 'b': return Color::Black;
        default:  return std::nullopt;
    }
}

std::optional<PieceType> pieceTypeFromChar(char c) {
    switch (std::toupper(static_cast<unsigned char>(c))) {
        case 'K': return PieceType::King;
        case 'Q': return PieceType::Queen;
        case 'R': return PieceType::Rook;
        case 'B': return PieceType::Bishop;
        case 'N': return PieceType::Knight;
        case 'P': return PieceType::Pawn;
        default:  return std::nullopt;
    }
}

std::string_view toString(Color color) {
    return color == Color::White ? "White" : "Black";
}

std::string_view toString(PieceType type) {
    switch (type) {
        case PieceType::King:   return "King";
        case PieceType::Queen:  return "Queen";
        case PieceType::Rook:   return "Rook";
        case PieceType::Bishop: return "Bishop";
        case PieceType::Knight: return "Knight";
        case PieceType::Pawn:   return "Pawn";
    }
    return "Unknown";
}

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
        case MoveStatus::AnotherPieceJumping:  return "AnotherPieceJumping";
    }
    return "Unknown";
}

std::ostream& operator<<(std::ostream& os, Color color) {
    return os << toString(color);
}

std::ostream& operator<<(std::ostream& os, PieceType type) {
    return os << toString(type);
}

std::ostream& operator<<(std::ostream& os, State state) {
    return os << toString(state);
}

std::ostream& operator<<(std::ostream& os, MoveStatus status) {
    return os << toString(status);
}

}  // namespace kfchess
